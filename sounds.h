#pragma once
#include "daisy_seed.h"
#include "daisysp.h"
#include "simple-daisy-touch.h"
#include "Filters\moogladder.h"

using namespace daisy;
using namespace daisysp;
using namespace synthux;
using namespace simpletouch;

// --- Scale: Dorial degrees ---
const int ionian[]     = {0, 2, 4, 5, 7, 9, 11};   // Major
const int dorian[]     = {0, 2, 3, 5, 7, 9, 10};
const int phrygian[]   = {0, 1, 3, 5, 7, 8, 10};
const int lydian[]     = {0, 2, 4, 6, 7, 9, 11};
const int mixolydian[] = {0, 2, 4, 5, 7, 9, 10};
const int aeolian[]    = {0, 2, 3, 5, 7, 8, 10};   // Natural minor
const int locrian[]    = {0, 1, 3, 5, 6, 8, 10};

const int* modes[] = {
    ionian,
    dorian,
    phrygian,
    lydian,
    mixolydian,
    aeolian,
    locrian
};

const int modeLengths[] = {
    sizeof(ionian)/sizeof(int),
    sizeof(dorian)/sizeof(int),
    sizeof(phrygian)/sizeof(int),
    sizeof(lydian)/sizeof(int),
    sizeof(mixolydian)/sizeof(int),
    sizeof(aeolian)/sizeof(int),
    sizeof(locrian)/sizeof(int)
};

const int NUM_MODES = sizeof(modes)/sizeof(modes[0]);

int modeIndex = 1;
int drone2Index = 4;

float midiToHz(float m) {
    return 440.0f * powf(2.0f, (m - 69.0f) / 12.0f);
}

float DegreeToKey(float degreeIndex, int rootMidi, int modeIndex)
{
    const int* scale = modes[modeIndex];
    int scaleLen = modeLengths[modeIndex];

    int deg = (int)degreeIndex % scaleLen;
    int oct = (int)degreeIndex / scaleLen;

    float midi = rootMidi + (float)scale[deg] + 12 * oct;
    return midi;
}

struct Lead {
public:
    float glide = 0.002f;
    float detune = 0.04f;

    void Init(float sampleRate) {
        // Voice Oscillators
        oscL.Init(sampleRate);
        oscR.Init(sampleRate);
        oscL.SetWaveform(Oscillator::WAVE_SIN);
        oscR.SetWaveform(Oscillator::WAVE_SIN);
        squareL.Init(sampleRate);
        squareR.Init(sampleRate);
        squareL.SetWaveform(Oscillator::WAVE_POLYBLEP_SQUARE);
        squareR.SetWaveform(Oscillator::WAVE_POLYBLEP_SQUARE);

        // Detune LFOs
        lfoDetuneL.Init(sampleRate);
        lfoDetuneR.Init(sampleRate);
        lfoDetuneL.SetFreq(3.0f);
        lfoDetuneR.SetFreq(3.0f);
        lfoDetuneL.SetWaveform(Oscillator::WAVE_POLYBLEP_TRI);
        lfoDetuneR.SetWaveform(Oscillator::WAVE_POLYBLEP_TRI);
    }

    void SetPitch(float targetL, float targetR) {
        // Glide/Portamento
        currentL += (targetL - currentL) * glide;
        currentR += (targetR - currentR) * glide;

        // Stereo Detune
        float detuneL = lfoDetuneL.Process() * detune;
        float detuneR = lfoDetuneR.Process() * detune;

        oscL.SetFreq(midiToHz(currentL + detuneL));
        oscR.SetFreq(midiToHz(currentR + detuneR));
        squareL.SetFreq(midiToHz(currentL + detuneL));
        squareR.SetFreq(midiToHz(currentR + detuneR));
    }

    void Process(float& outL, float& outR, float amp, float shape) {
        float sineL = oscL.Process();
        float sineR = oscR.Process();
        float squareOutL = squareL.Process();
        float squareOutR = squareR.Process();

        outL = (sineL + (squareOutL - sineL) * shape) * amp;
        outR = (sineR + (squareOutR - sineR) * shape) * amp;
    }

private:
    Oscillator oscL, oscR, squareL, squareR;
    Oscillator lfoDetuneL, lfoDetuneR;

    float currentL = 0.0f;
    float currentR = 0.0f;
};


class Drone {
public:
    void Init(float sampleRate) {
        root.Init(sampleRate);
        interval.Init(sampleRate);
        root.SetWaveform(Oscillator::WAVE_POLYBLEP_SAW);
        interval.SetWaveform(Oscillator::WAVE_POLYBLEP_SAW);

        // Filter LFO
        lfoFilter.Init(sampleRate);
        lfoFilter.SetFreq(0.1f);
        lfoFilter.SetWaveform(Oscillator::WAVE_SIN);

        // Resonant LPFs
        lpfL.Init(sampleRate);
        lpfR.Init(sampleRate);

        lpfL.SetRes(0.3f);
        lpfR.SetRes(0.3f);
    }

    void SetRoot(int note) {
        root.SetFreq(midiToHz(note));
    }

    void SetInterval(int note) {
        interval.SetFreq(midiToHz(note));
    }

    void SetFilterBaseMidi(float note) {
        filterBaseMidi = note;
    }

    void SetRes(float r) {
        lpfL.SetRes(r);
        lpfR.SetRes(r);
    }

    void Process(float& outL, float& outR, float amp) {
        float d1 = root.Process();
        float d2 = interval.Process();

        float cutoffMidi = lfoFilter.Process() * 10.0f + filterBaseMidi;
        float cutoffHz = midiToHz(cutoffMidi);

        lpfL.SetFreq(cutoffHz);
        lpfR.SetFreq(cutoffHz);

        outL = lpfL.Process(d1) * amp * 1.3f;   // * empiracle adjustment
        outR = lpfR.Process(d2) * amp * 1.3f;
    }

private:
    Oscillator root, interval;
    Oscillator lfoFilter;
    MoogLadder lpfL, lpfR;
    float filterBaseMidi = 66.0f;
};


class Reverb {
public:
    float feedback = 0.5f;
    float damping = 0.5f;
    float width = 1.0f;

    void Init(float _sampleRate) {
        sampleRate = _sampleRate;
        
        // Initialize parallel combs with different times for stereo wideness
        combL[0].Init(sampleRate * 0.0297f);
        combL[1].Init(sampleRate * 0.0371f);
        combL[2].Init(sampleRate * 0.0411f);
        combL[3].Init(sampleRate * 0.0437f);
        
        combR[0].Init(sampleRate * 0.0277f);
        combR[1].Init(sampleRate * 0.0351f);
        combR[2].Init(sampleRate * 0.0391f);
        combR[3].Init(sampleRate * 0.0417f);
        
        // Initialize series allpasses with more stages for better diffusion
        allpassL[0].Init(sampleRate * 0.005f);
        allpassL[1].Init(sampleRate * 0.0017f);
        allpassL[2].Init(sampleRate * 0.0009f);
        
        allpassR[0].Init(sampleRate * 0.0048f);
        allpassR[1].Init(sampleRate * 0.0015f);
        allpassR[2].Init(sampleRate * 0.0008f);
    }

    void SetDelay(float seconds) {
        // Adjust overall reverb time
        float fb = 0.4f + (seconds * 0.15f); // 0.4 to 0.55
        feedback = fminf(fmaxf(fb, 0.4f), 0.8f);
    }

    void Process(float inL, float inR, float& outL, float& outR) {
        // Parallel comb filters - cross-mixed for wider stereo
        float combOutL = 0.0f, combOutR = 0.0f;
        
        for(int i = 0; i < 4; i++) {
            combOutL += combL[i].Process(inL, feedback, damping);
            combOutR += combR[i].Process(inR, feedback, damping);
        }
        
        // Cross-mix combs for stereo width
        float cL = combOutL * 0.6f + combOutR * 0.15f;
        float cR = combOutR * 0.6f + combOutL * 0.15f;
        
        // Series allpass filters for diffusion
        float apL = cL;
        for(int i = 0; i < 3; i++) {
            apL = allpassL[i].Process(apL);
        }
        
        float apR = cR;
        for(int i = 0; i < 3; i++) {
            apR = allpassR[i].Process(apR);
        }
        
        // Stereo width with cross-mixing
        outL = apL * 0.7f + apR * 0.3f;
        outR = apR * 0.7f + apL * 0.3f;
    }

private:
    struct CombFilter {
        DelayLine<float, 2048> buffer;
        float filterStore = 0.0f;
        
        void Init(float delayTime) {
            buffer.Reset();
        }
        
        float Process(float input, float feedback, float damping) {
            float bufferOut = buffer.Read();
            filterStore = (bufferOut * (1.0f - damping)) + (filterStore * damping);
            buffer.Write(input + (filterStore * feedback));
            return bufferOut;
        }
    };
    
    struct AllpassFilter {
        DelayLine<float, 512> buffer;
        
        void Init(float delayTime) {
            buffer.Reset();
        }
        
        float Process(float input) {
            float bufferOut = buffer.Read();
            buffer.Write(input + (bufferOut * 0.5f));
            return bufferOut - (input * 0.5f);
        }
    };
    
    CombFilter combL[4], combR[4];
    AllpassFilter allpassL[3], allpassR[3];
    float sampleRate;
};
