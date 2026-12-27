# SpaceDrone Control Summary

This control surface combines lead-note selection, drone controls, reverb, and stereo input pass-through.

## Control Layout

![Line drawing of the Synthux Academy Simple Touch controls, with SpaceDrone symbols](./control-layout.svg)

### <img src="./control-icons/unused-pads.svg" alt="Unused pads icon" width="32" style="vertical-align: middle;"> Unused pads (P10, P11, P01)

- These pads are currently unassigned

## Lead controls

### <img src="./control-icons/s36-lead-volume.svg" alt="Lead volume icon" width="32" style="vertical-align: middle;"> Lead volume (S36)

- Controls the lead oscillator volume independently of the drone

### <img src="./control-icons/s31-degree.svg" alt="Lead pitch icon" width="32" style="vertical-align: middle;"> Lead pitch (S31)

- Selects the lead degree from 0 through 15 (when no note pad is held)

### <img src="./control-icons/s32-wave-shape.svg" alt="Lead wave shape icon" width="32" style="vertical-align: middle;"> Lead wave shape (S32)

- Blends the lead oscillator smoothly from a sine to a band-limited square wave

### <img src="./control-icons/s33-reverb.svg" alt="Lead reverb icon" width="32" style="vertical-align: middle;"> Lead reverb (S33)

- Controls the amount of reverb added to the lead output

### <img src="./control-icons/p00-lead-mute.svg" alt="Lead mute icon" width="32" style="vertical-align: middle;"> Lead mute (P00)

- Mutes the lead while pressed and unmutes it when released

### <img src="./control-icons/switch-a-glide.svg" alt="Lead glide icon" width="32" style="vertical-align: middle;"> Lead glide (Switch A, S09/S10)

- Select one of 3 lead note transition glide settings

### <img src="./control-icons/switch-b-bank.svg" alt="Note bank icon" width="32" style="vertical-align: middle;"> Lead pad bank (Switch B, S07/S08)

- Selects the scale degree bank for the note pads below. Degrees (0–4, 5–9, or 10–14)

### <img src="./control-icons/note-pads.svg" alt="Lead note pads icon" width="32" style="vertical-align: middle;"> Lead note pads (P03-P07)

- Pressing a pad plays one of five lead degrees while held.
- Releasing the last held note pad returns pitch selection to the Lead pitch knob.

## Drone controls

### <img src="./control-icons/s34-drone-filter.svg" alt="Filter icon" width="32" style="vertical-align: middle;"> Drone filter brightness (S34)

- Moves the drone filter's base cutoff from MIDI note 48 (dark) to 84 (bright)
- A slow drone LFO continues to modulate the cutoff around that base

### <img src="./control-icons/s35-drone-volume.svg" alt="Drone volume icon" width="32" style="vertical-align: middle;"> Drone volume (S35)

- Controls the drone oscillator volume independently of the lead

## Overall controls

### <img src="./control-icons/s30-music-key.svg" alt="Musical key icon" width="32" style="vertical-align: middle;"> Root (S30)

- Sets the harmonic base note for the synth; the root of the current scale and drone pitch reference

### <img src="./control-icons/s37-synth-volume.svg" alt="Synth volume icon" width="32" style="vertical-align: middle;"> Synth volume (S37)

- Sets the level of the synthesized lead and drone mix
- Mix volume is also affected by the Fade-out/in
- Does not affect the direct stereo input in the output mix

### <img src="./control-icons/p02-fade.svg" alt="Fade icon" width="32" style="vertical-align: middle;"> Fade-Out/In (P02)

- Smoothly fades the synthesized output and the mixed-in direct stereo input in or out

### <img src="./control-icons/mode-up.svg" alt="Mode up icon" width="32" style="vertical-align: middle;"> <img src="./control-icons/mode-down.svg" alt="Mode down icon" width="32" style="vertical-align: middle;"> Mode Up/Down (P08, P09)

- Selects the modal scale for note generation
- The onboard LED encodes the selected mode number, replaying immediately after a mode change and every three seconds thereafter. A long pulse (400 ms) represents four; short pulses (100 ms) represent one each, so mode six (vi) is long-short-short for example:
  - I. Ionian (Major)
  - ii. Dorian (default)
  - iii. Phrygian
  - IV. Lydian
  - V. Mixolydian
  - vi. Aeolian (Natural minor)
  - vii. Locrian

---
