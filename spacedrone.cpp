
#include "daisy_seed.h"
#include "daisysp.h"

#include "controls.h"
#include "sounds.h"

#include "daisysp-lgpl.h"

/*
    Use a Git Bash shell to build this stuff:
    
        $ make clean; make DEBUG=0; make program-dfu

    DEBUG=1 will turn on serial debugging (with floating-point printing suppport)

    **control_graph.py** is a good tool to see the shape of a non-linear control

ToDo:

** Sound 

** Controls

* Stereo Spread: Add controllable stereo panning/spread and dual-detune voices for a wider stereo drone.
* Drone Intervals: Make drone interval selectable (unison, 4th, 5th, octave, b7, 9th) with smooth crossfades.
* Lead Expressivity: Add ADSR envelope, filter (lowpass) with cutoff/resonance, and portamento/glide options.
* Mod Matrix: Simple modulation routing UI: knobs assignable to LFO depth, filter cutoff, reverb, detune, etc.
* Delay + Tempo Sync: Add stereo delay with tempo-sync, feedback, and ping-pong modes.
* Phaser / Flanger: Add modulation effects for thicker leads/drones.
* Looper / Phrase Recorder: Short phrase looper for the lead to layer over the drone.
* External CV/Gate (if hardware supports): Gate out for sync, CV out for pitch control.
* Visual Feedback: LED or screen indicators for mode, scale, BPM, and active effects (if hardware permits).
* Performance Macros: One-knob “chaos/calm” macro that maps to detune, reverb, filter, and comb feedback.
* Microtonal / Tunings: Optional microtonal offsets or cents detune per-degree for exotic scales.
* Randomize / Chaos Button: One-button randomize for scale, detune, reverb, and LFO settings for happy accidents.
* Preset Bank + Save: Simple preset system stored in flash (save/load) for quick snapshots.
* MIDI / USB Control: MIDI in/USB-MIDI to control notes, CCs, and program changes from external gear.
*/

DaisySeed hw;
static Touch touch;

// --- DSP objects ---

Controls controls;
Lead lead;
Drone drone;

ReverbSc DSY_SDRAM_BSS verb;

float sampleRate;

void UpdateModeLed()
{
    enum class Phase
    {
        Waiting,
        PulseOn,
        PulseGap
    };

    static Phase phase = Phase::Waiting;
    static unsigned long phaseStarted = 0;
    static int displayedMode = -1;
    static int modeValueRemaining = 0;
    static bool currentPulseIsLong = false;

    const unsigned long now = System::GetNow();
    if (displayedMode != modeIndex)
    {
        displayedMode = modeIndex;
        modeValueRemaining = modeIndex + 1;
        currentPulseIsLong = modeValueRemaining >= 4;
        phase = Phase::PulseOn;
        phaseStarted = now;
        hw.SetLed(true);
        return;
    }

    const unsigned long elapsed = now - phaseStarted;
    switch (phase)
    {
        case Phase::Waiting:
            if (elapsed >= 3000)
            {
                modeValueRemaining = modeIndex + 1;
                currentPulseIsLong = modeValueRemaining >= 4;
                phase = Phase::PulseOn;
                phaseStarted = now;
                hw.SetLed(true);
            }
            break;
        case Phase::PulseOn:
            if (elapsed >= (currentPulseIsLong ? 400 : 100))
            {
                hw.SetLed(false);
                modeValueRemaining -= currentPulseIsLong ? 4 : 1;
                phase = Phase::PulseGap;
                phaseStarted = now;
            }
            break;
        case Phase::PulseGap:
            if (elapsed >= 150)
            {
                if (modeValueRemaining > 0)
                {
                    currentPulseIsLong = modeValueRemaining >= 4;
                    hw.SetLed(true);
                    phase = Phase::PulseOn;
                }
                else
                {
                    phase = Phase::Waiting;
                }
                phaseStarted = now;
            }
            break;
    }
}

void AudioCallback(AudioHandle::InputBuffer in,
                   AudioHandle::OutputBuffer out,
                   size_t size)
{
    for(size_t i = 0; i < size; i++)
    {
        // --- Lead ---
        float leadL, leadR;
        lead.Process(leadL, leadR, controls.leadAmp, controls.leadShape);

        // --- Reverb ---
        float verbL, verbR;
        verb.Process(leadL, leadR, &verbL, &verbR);

        leadL = (leadL * controls.dryLevel) + (verbL * controls.wetLevel);
        leadR = (leadR * controls.dryLevel) + (verbR * controls.wetLevel);

        // --- Drone ---
        float droneL, droneR;
        drone.Process(droneL, droneR, controls.droneAmp * 1.1f);

        // // --- Mix ---
        float mixL = (leadL + droneL) / 2.0f;
        float mixR = (leadR + droneR) / 2.0f;

        out[0][i] = (in[0][i] * controls.fadeGain) + (mixL * controls.volume);
        out[1][i] = (in[1][i] * controls.fadeGain) + (mixR * controls.volume);
    }
}


int main(void)
{
    hw.Init();

    #ifdef DEBUG_MODE
        hw.StartLog(true);
        hw.PrintLine("Hello from Spacedrone!");
    #endif

    hw.SetAudioBlockSize(48);
    sampleRate = hw.AudioSampleRate();

    touch.Init(hw);
    touch.SetOnTouch(controls.OnPadTouch);
    touch.SetOnRelease(controls.OnPadRelease);

    controls.Init(&touch, sampleRate);

    verb.Init(sampleRate);
    verb.SetFeedback(0.95f);
    verb.SetLpFreq(4500.0f);

    lead.Init(sampleRate);

    drone.Init(sampleRate);
    drone.SetRoot(48);
    drone.SetInterval(55);
    drone.SetRes(0.95f);

    hw.StartAudio(AudioCallback);
    while(1) {
        touch.Process();
        controls.Process();
        UpdateModeLed();

        #ifdef DEBUG_MODE
            static unsigned long last_now = System::GetNow();
            unsigned long now = System::GetNow();
            if (now - last_now > 2000) {
                last_now = now;
                //hw.PrintLine("amps: %f, %f", controls.leadAmp, controls.droneAmp);
                hw.PrintLine("switchA: %d", switchA.Read());
            }
        #endif

        float leadNote = DegreeToKey(controls.leadIndex, controls.rootMidi, modeIndex);
        lead.SetPitch(leadNote, leadNote);
        lead.glide = controls.leadGlide;

        int droneInterval = controls.droneRoot + modes[modeIndex][drone2Index];
        drone.SetRoot(controls.droneRoot);
        drone.SetInterval(droneInterval);
        drone.SetFilterBaseMidi(controls.droneFilterMidi);

        verb.SetFeedback(controls.reverbFB);

        hw.DelayMs(4);
    }
}
