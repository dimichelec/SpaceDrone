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
