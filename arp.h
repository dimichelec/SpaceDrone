#pragma once
#include "daisy_seed.h"
#include "daisysp.h"
#include "..\simple-daisy-touch.h"

#include <vector>
#include <algorithm>
#include <stdlib.h>
#include <math.h>

using namespace daisy;
using namespace daisysp;
using namespace synthux;
using namespace simpletouch;


class Arp {
public:
    enum Pattern { UP = 0, DOWN, UP_DOWN, CONVERGE, RANDOM, NUM_PATTERNS };
    bool advanceFlag = true;

    bool advanced() { if (advanceFlag) { advanceFlag = false; return true; } return false; }

    Arp()
    : rateHz(4.0f), pattern(UP), octaves(1),
      stepMs(250), gateMs(125), lastStepMs(0),
      idx(0), dir(1), gateOn(false), noteActive(-1)
    {}

    void SetRateHz(float hz)       { rateHz = hz; stepMs = (uint32_t)(1000.0f / rateHz); UpdateGateMs(); }
    void SetPattern(int p)         { pattern = Pattern(p % NUM_PATTERNS); /*ResetSeq();*/ }
    void SetGateLength(float frac) { gateMs = (uint32_t)(stepMs * frac); }
    void SetOctaves(int o)         { octaves = std::max(1, o); BuildSequence(); }

    void NoteOn(int midiNote) {
        if(std::find(notes.begin(), notes.end(), midiNote) == notes.end()) {
            notes.push_back(midiNote);
            std::sort(notes.begin(), notes.end());
            BuildSequence();
        }
    }

    void NoteOff(int midiNote) {
        notes.erase(std::remove(notes.begin(), notes.end(), midiNote), notes.end());
        BuildSequence();
    }

    // Must be called regularly (e.g., in main loop or audio callback)
    void Update() {
        DWORD now = System::GetNow();
        if(seq.empty()) { noteActive = -1; gateOn = false; return; }
        if((now - lastStepMs) >= stepMs) {
            // advance by any missed steps
            DWORD steps = (now - lastStepMs) / stepMs;
            lastStepMs += steps * stepMs;
            AdvanceIndex(steps);
            noteActive = seq[idx];
            gateOn = true;
            gateOffAt = lastStepMs + gateMs;
        }
        if(gateOn && now >= gateOffAt) gateOn = false;
    }

    int CurrentNote() const { return noteActive; }    // -1 if none
    bool Gate()       const { return gateOn; }

private:
    float rateHz;
    Pattern pattern;
    int octaves;
    DWORD stepMs;
    DWORD gateMs;
    DWORD lastStepMs;
    DWORD gateOffAt;

    std::vector<int> notes;    // unique root notes (sorted)
    std::vector<int> seq;      // flattened sequence including octaves
    int idx;
    int dir;                   // for UP_DOWN bounce
    int converge_pos;          // for CONVERGE
    bool gateOn;
    int noteActive;
    DWORD noteOffAt;

    void UpdateGateMs() { gateMs = (DWORD)(stepMs * 0.5f); } // default 50% gate

    void BuildSequence() {
        seq.clear();
        for(int o = 0; o < octaves; ++o) {
            for(int n : notes) seq.push_back(n + 12 * o);
        }
        if(pattern == DOWN) std::reverse(seq.begin(), seq.end());
        if(seq.empty()) { idx = 0; dir = 1; noteActive = -1; }
        else idx = 0;
    }

    void ResetSeq() { BuildSequence(); idx = 0; dir = 1; converge_pos = 0; }

    void AdvanceIndex(unsigned int steps) {
        if(seq.empty()) return;
        advanceFlag = true;
        if(pattern == RANDOM) {
            idx = rand() % seq.size();
            return;
        }
        for(unsigned int s = 0; s < steps; ++s) {
            if(pattern == UP) {
                idx = (idx + 1) % seq.size();
            } else if(pattern == DOWN) {
                idx = (idx + seq.size() - 1) % seq.size();
            } else if(pattern == UP_DOWN) {
                if(dir > 0) {
                    if(idx + 1 >= (int)seq.size()) { dir = -1; idx = seq.size() - 2; if(idx < 0) idx = 0; }
                    else ++idx;
                } else {
                    if(idx <= 0) { dir = 1; idx = (seq.size() > 1 ? 1 : 0); }
                    else --idx;
                }
            } else if(pattern == CONVERGE) {
                int left  = converge_pos / 2;
                int right = (seq.size() - 1) - left;
                idx = (converge_pos % 2 == 0) ? left : right;
                converge_pos = (converge_pos + 1) % (seq.size() * 2);
            }

        }
    }
};
