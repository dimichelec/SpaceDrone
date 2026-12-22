#pragma once
#include "daisy_seed.h"
#include "daisysp.h"
#include "..\simple-daisy-touch.h"

#include "sounds.h"
#include "arp.h"
#include "ledctrl.h"

using namespace daisy;
using namespace daisysp;
using namespace synthux;
using namespace simpletouch;


struct Controls {
public:
    static inline Controls* instance = nullptr;

    // ------------------------------------------------------------
    // Control Structs
    // ------------------------------------------------------------
    struct Ctrl {
        int   adc;
        int   layer;
        float tau;
        float value;
        float target;
        bool  armed;

        Ctrl(int adc_, int layer_, float tau_)
        : adc(adc_), layer(layer_), tau(tau_)
        , value(0.0f), target(0.0f), armed(false)
        {}
    };

    struct AdcMotion {
        float last_raw;
        bool  moved;
        bool  initialized;
    };


    // ------------------------------------------------------------
    // Public State
    // ------------------------------------------------------------
    bool  play = true;

    float leadAmp, arpAmp, droneAmp;
    float volume;
    float leadIndex;
    float leadGlide;
    int   rootMidi, droneRoot;
    float dryLevel, wetLevel;
    float arpRate;
    float arpGlide;

    float reverbFB, reverbLPF;

    // ------------------------------------------------------------
    // Initialization
    // ------------------------------------------------------------
    void Init(DaisySeed* h, Touch* t, Arp* a, float sr)
    {
        instance   = this;
        hw         = h;
        touch      = t;
        arp        = a;
        sampleRate = sr;
        dT         = 1.0f / sr;

        ledctrl.Init(hw);

        switchA.Init(seed::D9, seed::D8);
        switchB.Init(seed::D7, seed::D6);

        leadGlide = GetGlideSwitch(switchA);
        arpGlide = 1.0f;  // 1.0f = no glide

        amp.target = 1.0f;

        // Init dryWet control
        dryWet.value = dryWet.target = GetKnob(dryWet, 1);
        SetCrossfade(dryWet.value, dryLevel, wetLevel);

        arpRateC.value = arpRateC.target = GetKnob(arpRateC, 0);
        arpRate = arpRateC.value;

        // Init multi-layer controls ------------------
        
        // Init track sliders
        leadAmpC.value = leadAmpC.target = touch->GetAdcValue(leadAmpC.adc);
        leadAmpC.armed = true;
        arpAmpC.value = arpAmpC.target = 0.33f;
        droneAmpC.value = droneAmpC.target = 0.33f;

        // Init verb controls
        verbFB.value = verbFB.target = touch->GetAdcValue(verbFB.adc);
        verbFB.armed = true;
        verbLP.value = verbLP.target = 0.7f;

        // Init control motion detection for multi-layered controls
        auto init_adc_motion = [this](int adc) {
            float v = touch->GetAdcValue(adc);
            adc_motion[adc].last_raw    = v;
            adc_motion[adc].moved       = false;
            adc_motion[adc].initialized = true;
        };

        init_adc_motion(leadAmpC.adc);
        init_adc_motion(verbFB.adc);
        // --------------------------------------------

        Process();
    }

    // ------------------------------------------------------------
    // Pad Handling
    // ------------------------------------------------------------
    static void OnPadTouch(uint16_t pad)
    {
        if(!instance) return;

        if (pad == next_layer_pad) {
            instance->SwitchLayer();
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
        instance->HandleNotePadRelease(pad);
    }

    // ------------------------------------------------------------
    // Mode Handling
    // ------------------------------------------------------------
    void HandleModeDown()
    {
        // If any note pad is held, enter arp lock
        if (AnyNotePadDown()) {
            arpLock = true;
            ledctrl.SetArpLock(true);
            return;
        }

        // Otherwise normal mode decrement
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

                switch(layer) {
                    case 2:
                        arp->SetPattern(d);
                        break;

                    default:
                        arp->NoteOn(DegreeToKey(d, rootMidi, modeIndex));
                        notePadsDown[d] = true;
                        break;
                }
                return;
            }
        }
    }

    void HandleNotePadRelease(uint16_t pad)
    {
        for (int d = 0; d < NumNotePads; d++) {
            if (pad == notePads[d]) {
                notePadsDown[d] = false;
                switch(layer) {
                    case 2: // set arp pattern
                        break;

                    default:
                        if (!arpLock)
                            arp->NoteOff(DegreeToKey(d, rootMidi, modeIndex));
                        break;
                }
            }
        }

        // Handle arp lock release
        if (arpLock && !AnyNotePadDown()) {
            arpLock = false;
            ledctrl.SetArpLock(false);
        }
    }

    bool AnyNotePadDown() const
    {
        for (bool b : notePadsDown)
            if (b) return true;
        return false;
    }

    // ------------------------------------------------------------
    // Play Toggle
    // ------------------------------------------------------------
    void PlayToggle()
    {
        play = !play;
        amp.target = play ? 1.0f : 0.0f;
    }

    // ------------------------------------------------------------
    // Control Helpers
    // ------------------------------------------------------------
    inline float GetGlideSwitch(Switch3 sw)
    {
        return (float []){0.2f, 0.01f, 1.0f}[sw.Read()];  // 1.0 = no glide
    }

    inline float GetAdcPow(int adc, float e)
    {
        return powf(touch->GetAdcValue(adc), e);
    }

    inline float GetKnob(Ctrl& c, int mode)
    {
        return (mode == 1)
            ? GetAdcPow(c.adc, 2.0f)
            : touch->GetAdcValue(c.adc);
    }

    inline float GlideChange(float current, float target, float tau)
    {
        float a = 1.0f - expf(-dT / tau);
        return current + (target - current) * a;
    }

    inline void GlideControl(Ctrl& ctrl, int mode)
    {
        ctrl.target = GetKnob(ctrl, mode);
        ctrl.value  = GlideChange(ctrl.value, ctrl.target, ctrl.tau);
    }

    // ------------------------------------------------------------
    // Layer Switching
    // ------------------------------------------------------------
    void SwitchLayer()
    {
        layer = (layer + 1) % num_layers;

        // clear soft takeover state
        leadAmpC.armed = arpAmpC.armed = droneAmpC.armed = false;
        verbFB.armed   = verbLP.armed  = false;

        // reset motion detection for multi-layer controls
        auto reset_adc_motion = [this](int adc) {
            float v = touch->GetAdcValue(adc);
            adc_motion[adc].last_raw = v;
            adc_motion[adc].moved = false;
        };

        reset_adc_motion(leadAmpC.adc);
        reset_adc_motion(verbFB.adc);

        seekingLock = false;
        ledctrl.SetLayer(layer);
    }

    // ------------------------------------------------------------
    // Soft Takeover + Layered Controls
    // ------------------------------------------------------------
    inline float SoftTakeover(Ctrl& c)
    {
        float v = touch->GetAdcValue(c.adc);

        AdcMotion& m = adc_motion[c.adc];
        if (!m.initialized) {
            m.last_raw    = v;
            m.moved       = false;
            m.initialized = true;
        }

        if (fabsf(v - m.last_raw) > motionDetectThresh)
            m.moved = true;
        m.last_raw = v;

        if (!m.moved)
            return c.value;

        if (!c.armed && fabsf(v - c.value) > takeoverThresh)
            return c.value;

        c.armed = true;
        c.value = v;
        return c.value;
    }

    inline bool LayerControl(Ctrl& c, int glideMode, bool& isSeeking, bool& becameLocked)
    {
        isSeeking = false;
        becameLocked = false;

        if (layer != c.layer)
            return false;

        bool wasArmed = c.armed;
        float v = SoftTakeover(c);

        AdcMotion& m = adc_motion[c.adc];
        if (m.moved && !c.armed)
            isSeeking = true;

        if (c.armed && !wasArmed)
            becameLocked = true;

        if (c.armed) {
            c.value = (glideMode == 1)
                ? GlideChange(c.value, v, c.tau)
                : v;
            return true;
        }
        return false;
    }

    void LayeredControls()
    {
        // Layered switches
        if (layer == 0) {
            leadGlide = GetGlideSwitch(switchA);
        } else if (layer == 1) {
            arpGlide = GetGlideSwitch(switchA);
        }

        // Layered ADC controls
        bool anySeeking = false;
        bool anyNewLock = false;

        auto handle_ctrl = [&](Ctrl& c, int glideMode)
        {
            bool seeking = false;
            bool becameLocked = false;
            bool used = LayerControl(c, glideMode, seeking, becameLocked);

            if (seeking)
                anySeeking = true;
            if (becameLocked)
                anyNewLock = true;

            return used;
        };

        handle_ctrl(verbFB, 1);
        handle_ctrl(verbLP, 0);

        handle_ctrl(leadAmpC,  0);
        handle_ctrl(arpAmpC,   0);
        handle_ctrl(droneAmpC, 0);

        seekingLock = anySeeking;
        ledctrl.SetSeeking(seekingLock);        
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
        amp.value = GlideChange(amp.value, amp.target, amp.tau);

        // Overall volume slider
        volume = GetAdcPow(volume_fader, 2.0f) * amp.value;

        // Lead tone
        leadIndex = touch->GetAdcValue(degree_knob) * 15.0f;

        // Drone tones
        rootMidi  = int(touch->GetAdcValue(root_knob) * 12.0f) + 72;
        droneRoot = rootMidi - 24;

        GlideControl(dryWet, 1);
        SetCrossfade(dryWet.value, dryLevel, wetLevel);

        GlideControl(arpRateC, 0);
        arpRate = arpRateC.value;

        LayeredControls();

        reverbFB  = 0.8f + verbFB.value * 0.199f;
        reverbLPF = powf(verbLP.value, verbLP.tau) * 20000.0f;

        leadAmp = leadAmpC.value;
        arpAmp = arpAmpC.value;
        droneAmp = droneAmpC.value;

        ledctrl.Process();
    }

private:
    // ------------------------------------------------------------
    // Hardware
    // ------------------------------------------------------------
    DaisySeed* hw;
    Touch*     touch;
    Arp*       arp;

    LEDCtrl    ledctrl;

    // ------------------------------------------------------------
    // Internal State
    // ------------------------------------------------------------
    bool arpLock = false;
    static constexpr int NumNotePads = 5;
    bool notePadsDown[NumNotePads] = {false};

    int layer = 0;

    float sampleRate, dT;

    // ------------------------------------------------------------
    // Constants
    // ------------------------------------------------------------
    const float takeoverThresh = 0.0015f;
    const float motionDetectThresh = 0.0035f;
    static constexpr int num_layers = 3;
    bool seekingLock = false;

    // Pads
    static constexpr int next_layer_pad = 0;
    static constexpr int play_stop_pad  = 2;
    static constexpr int notePads[NumNotePads] = {3, 4, 5, 6, 7};
    static constexpr int mode_down_pad = 8;
    static constexpr int mode_up_pad   = 9;

    // Controls { adc, layer, tau }
    Ctrl amp       { 0,            -1, 0.010f };
    Ctrl verbFB    { verb_knob,     0, 0.010f };
    Ctrl verbLP    { verb_knob,     1, 3.500f };
    Ctrl dryWet    { dryWet_knob,  -1, 0.001f };
    Ctrl arpRateC  { rate_knob,    -1, 0.001f };
    Ctrl leadAmpC  { track_fader,   0, 0.001f };
    Ctrl arpAmpC   { track_fader,   1, 0.001f };
    Ctrl droneAmpC { track_fader,   2, 0.001f };

    // Knobs & Sliders
    static constexpr int num_adc_channels = 8;
    AdcMotion adc_motion[num_adc_channels];    

    static const int root_knob     = AdcChannel::S30;
    static const int degree_knob   = AdcChannel::S31;
    static const int dryWet_knob   = AdcChannel::S32;
    static const int rate_knob     = AdcChannel::S33;
    static const int verb_knob     = AdcChannel::S34;
    static const int track_fader   = AdcChannel::S36;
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
