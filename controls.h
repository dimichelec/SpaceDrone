#pragma once
#include "daisy_seed.h"
#include "daisysp.h"
#include "simple-daisy-touch.h"

#include "sounds.h"

using namespace daisy;
using namespace daisysp;
using namespace synthux;
using namespace simpletouch;


struct Controls {
public:
    static inline Controls* instance = nullptr;

    // ------------------------------------------------------------
    // Public State
    // ------------------------------------------------------------
    bool  play = true;

    float leadAmp, droneAmp;
    float leadShape = 0.0f;
    float droneFilterMidi = 66.0f;
    float volume, fadeGain;
    float leadIndex;
    float leadGlide;
    int   rootMidi, droneRoot;
    float dryLevel, wetLevel;
    float reverbFB;

    // ------------------------------------------------------------
    // Initialization
    // ------------------------------------------------------------
    void Init(Touch* t, float sr)
    {
        instance   = this;
        touch      = t;
        dT         = 1.0f / sr;

        switchA.Init(seed::D9, seed::D8);
        switchB.Init(seed::D7, seed::D6);
        ampTarget = 1.0f;
        droneFilterMidi = 48.0f + touch->GetAdcValue(drone_filter_knob) * 36.0f;

        // Initialize the combined reverb control
        reverbAmount = touch->GetAdcValue(reverb_knob);

        Process();
    }

    // ------------------------------------------------------------
    // Pad Handling
    // ------------------------------------------------------------
    static void OnPadTouch(uint16_t pad)
    {
        if(!instance) return;

        if (pad == lead_kill_pad) {
            instance->leadKilled = true;
            return;
        }

        if (pad == play_stop_pad) {
            instance->PlayToggle();
            return;
        }

        if (pad == mode_down_pad) {
            instance->HandleModeDown();
            return;
        }

        if (pad == mode_up_pad) {
            instance->HandleModeUp();
            return;
        }

        instance->HandleNotePadTouch(pad);
    }

    static void OnPadRelease(uint16_t pad)
    {
        if(!instance) return;
        if (pad == lead_kill_pad) {
            instance->leadKilled = false;
            return;
        }
        instance->HandleNotePadRelease(pad);
    }

    // ------------------------------------------------------------
    // Mode Handling
    // ------------------------------------------------------------
    void HandleModeDown()
    {
        if (modeIndex > 0)
            modeIndex--;
    }

    void HandleModeUp()
    {
        if (modeIndex < NUM_MODES - 1)
            modeIndex++;
    }

    // ------------------------------------------------------------
    // Note Pad Handling
    // ------------------------------------------------------------
    void HandleNotePadTouch(uint16_t pad)
    {
        for (int d = 0; d < NumNotePads; d++) {
            if (pad == notePads[d]) {
                notePadsDown[d] = true;
                activeNotePad = d;
                return;
            }
        }
    }

    void HandleNotePadRelease(uint16_t pad)
    {
        for (int d = 0; d < NumNotePads; d++) {
            if (pad == notePads[d]) {
                notePadsDown[d] = false;
                if (activeNotePad == d) {
                    activeNotePad = -1;
                    for (int held = 0; held < NumNotePads; held++) {
                        if (notePadsDown[held])
                            activeNotePad = held;
                    }
                }
                return;
            }
        }
    }

    // ------------------------------------------------------------
    // Play Toggle
    // ------------------------------------------------------------
    void PlayToggle()
    {
        play = !play;
        ampTarget = play ? 1.0f : 0.0f;
    }

    // ------------------------------------------------------------
    // Control Helpers
    // ------------------------------------------------------------
    inline float GetGlideSwitch(Switch3 sw)
    {
        return (float []){0.2f, 0.01f, 1.0f}[sw.Read()];  // 1.0 = no glide
    }

    inline float GetPadsSwitch(Switch3 sw)
    {
        return (float []){1.0f, 2.0f, 0.0f}[sw.Read()];
    }

    inline float GetAdcPow(int adc, float e)
    {
        return powf(touch->GetAdcValue(adc), e);
    }

    inline float GlideChange(float current, float target, float tau)
    {
        float a = 1.0f - expf(-dT / tau);
        return current + (target - current) * a;
    }

    // ------------------------------------------------------------
    // Crossfade
    // ------------------------------------------------------------
    inline void SetCrossfade(float blend, float& amp0, float& amp1)
    {
        amp0 = cosf(blend * M_PI * 0.5f);
        amp1 = sinf(blend * M_PI * 0.5f);
    }

    // ------------------------------------------------------------
    // Main Process Loop
    // ------------------------------------------------------------
    void Process()
    {
        // Fade-in/out automation
        amp = GlideChange(amp, ampTarget, 0.010f);
        fadeGain = amp;

        // Overall volume slider
        volume = GetAdcPow(volume_fader, 2.0f) * fadeGain;

        // Lead tone
        leadIndex = activeNotePad >= 0
            ? static_cast<float>(activeNotePad + GetPadsSwitch(switchB) * NumNotePads)
            : touch->GetAdcValue(degree_knob) * 15.0f;

        // Drone tones
        rootMidi  = int(touch->GetAdcValue(root_knob) * 12.0f) + 72;
        droneRoot = rootMidi - 24;

        reverbAmount = GlideChange(
            reverbAmount,
            touch->GetAdcValue(reverb_knob),
            0.001f);
        SetCrossfade(reverbAmount, dryLevel, wetLevel);

        leadGlide = GetGlideSwitch(switchA);
        leadAmp = touch->GetAdcValue(lead_volume) * (leadKilled ? 0.0f : 1.0f);
        const float targetLeadShape = touch->GetAdcValue(lead_shape);
        leadShape += (targetLeadShape - leadShape) * 0.15f;
        const float targetDroneFilterMidi =
            48.0f + touch->GetAdcValue(drone_filter_knob) * 36.0f;
        droneFilterMidi += (targetDroneFilterMidi - droneFilterMidi) * 0.15f;
        droneAmp = touch->GetAdcValue(drone_volume);
        reverbFB = 0.75f + reverbAmount * 0.20f;
    }

private:
    // ------------------------------------------------------------
    // Hardware
    // ------------------------------------------------------------
    Touch*     touch;

    // ------------------------------------------------------------
    // Internal State
    // ------------------------------------------------------------
    static constexpr int NumNotePads = 5;
    bool notePadsDown[NumNotePads] = {false};
    int activeNotePad = -1;
    bool leadKilled = false;

    float dT;
    float amp = 1.0f;
    float ampTarget = 1.0f;
    float reverbAmount = 0.0f;

    // Pads
    static constexpr int lead_kill_pad = 0;
    static constexpr int play_stop_pad  = 2;
    static constexpr int notePads[NumNotePads] = {3, 4, 5, 6, 7};
    static constexpr int mode_down_pad = 8;
    static constexpr int mode_up_pad   = 9;

    // Knobs & sliders
    static const int root_knob     = AdcChannel::S30;
    static const int degree_knob   = AdcChannel::S31;
    static const int lead_shape    = AdcChannel::S32;
    static const int reverb_knob   = AdcChannel::S33;
    static const int drone_filter_knob = AdcChannel::S34;
    static const int drone_volume  = AdcChannel::S35;
    static const int lead_volume   = AdcChannel::S36;
    static const int volume_fader  = AdcChannel::S37;

    // Switches
    Switch3 switchA;    // S09/S10
    Switch3 switchB;    // S07/S08

    // Control Layout (Pads & Sliders/knobs)
    // ------------------------------------------
    //              P10  P11
    //
    //         S31  S32  S33  S34
    //    S36                      S37
    //         S30            S35
    //
    //          P00   P01   P02
    //              S09
    //              S10     S07
    //                      S08
    //
    //          P04   P05   P06
    //   P03                       P07
    //         P08           P09
    // ------------------------------------------

};
