#pragma once
#include "daisy_seed.h"
#include "daisysp.h"
#include "..\simple-daisy-touch.h"

class LEDCtrl {
public:

    void Init(DaisySeed* seed)
    {
        hw = seed;
        hw->SetLed(false);
        blinkPulsesRemaining = 0;
        blinkState = false;
        blinkFast = false;
        lastBlinkTime = 0;
        ResetLayerBlink(0);
    }

    void ResetLayerBlink(int mode) {
        unsigned long now = System::GetNow();

        blinkPulsesRemaining = layer_ + 1;
        blinkFast            = true;
        blinkState           = false;
        lastBlinkTime        = now;
        nextLayerBlink       = now;
        if (mode == 1) {
            // keep the LED off for commandPauseMs before blinking layer
            nextLayerBlink += commandPauseMs;
            blinkPulsesRemaining = 0;
        }
        else if (mode == 2) {
            // continue blink at layerBlinkCycleMs periods
            nextLayerBlink += layerBlinkCycleMs;
        }
        // if mode is 0, start blinking now
    }

    void SetSeeking(bool v) {
        if (seeking_ && !v) {
            hw->SetLed(false);
            ResetLayerBlink(1);
        }
        seeking_ = v;
    }

    void SetLayer(int l)    {
        layer_ = l;
        ResetLayerBlink(0);
    }


    // Call every audio block
    void Process()
    {
        // --------------------------------------------------------
        // Priority 1: Soft Takeover Seeking -> solid ON
        // --------------------------------------------------------
        if(seeking_)
        {
            hw->SetLed(true);
            return;
        }

        // --------------------------------------------------------
        // Priority 3: Blinking Current Control Layer
        // --------------------------------------------------------
        unsigned long now = System::GetNow();

        if (now > nextLayerBlink) ResetLayerBlink(2);

        // Nothing to blink
        if(blinkPulsesRemaining <= 0) {
            hw->SetLed(false);
            return;
        }

        // Active blinking
        unsigned long blinkDuration = blinkFast ? fastBlinkMs : slowBlinkMs;

        if((now - lastBlinkTime) >= blinkDuration)
        {
            lastBlinkTime = now;
            blinkState = !blinkState;
            hw->SetLed(blinkState);

            // Count pulses on LED-off transitions
            if(!blinkState) blinkPulsesRemaining--;
        }
    }

private:
    DaisySeed* hw = nullptr;

    // High priority flags
    bool seeking_   = false;

    // Current control layer blinking
    int layer_                            = 0;
    unsigned long nextLayerBlink          = 0;
    const unsigned long layerBlinkCycleMs = 2000;

    // LED state
    bool blinkState              = false;
    bool blinkFast               = false;
    int  blinkPulsesRemaining    = 0;
    unsigned long lastBlinkTime  = 0;

    // Timing
    const unsigned long fastBlinkMs    = 100;
    const unsigned long slowBlinkMs    = 200;
    const unsigned long commandPauseMs = 550;
};
