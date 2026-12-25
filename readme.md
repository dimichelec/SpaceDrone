# SpaceDrone Control Summary

This control surface combines lead-note selection, drone controls, reverb, and stereo input pass-through. The main logic is in `Controls::Process()`, with pad events handled by `OnPadTouch()` and `OnPadRelease()`.

## Control Layout

![Line drawing of the Synthux Academy Simple Touch controls, with SpaceDrone symbols](./control-layout.svg)

`Pxx` labels are touch pads. S30-S35 are knobs, S36/S37 are sliders, and S07/S08 plus S09/S10 are three-position switches.

## 1) Main performance controls

### Lead sound kill (P00)

![Lead mute icon](./control-icons/p00-lead-mute.svg) Mutes the lead while pressed and unmutes it when released.

### Unused pads (P01, P10, P11)

![Unused pad icon](./control-icons/unused-pads.svg) These pads are currently unassigned.

### Fade-Out/In pad (P02)

![Fade icon](./control-icons/p02-fade.svg) Smoothly fades the direct stereo input and the synthesized output in or out.
- The S37 fader affects only the synthesized output, not the direct input.


### Mode Up / Mode Down pads

![Mode selection icon](./control-icons/mode-select.svg) `mode_up_pad`, `mode_down_pad`
- `HandleModeUp()` / `HandleModeDown()`
- Change `modeIndex` (musical mode/scale selection)
- Functional effect: selects the scale or harmonic context for note generation
- The onboard LED encodes the selected mode number, replaying immediately after a mode change and every three seconds thereafter. A long pulse (400 ms) represents four; short pulses (100 ms) represent one each, so six is long-short-short and eight is long-long.
- Modes, in Mode Down-to-Up order:
  1. Ionian (Major)
  2. Dorian (default)
  3. Phrygian
  4. Lydian
  5. Mixolydian
  6. Aeolian (Natural minor)
  7. Locrian

## 2) Note pads

![Note pads icon](./control-icons/note-pads.svg)
- `notePads[5] = {3,4,5,6,7}`
- Pressing a pad selects one of five lead degrees while held; Switch B selects which five-degree bank (0–4, 5–9, or 10–14).
- Releasing the last held note pad returns pitch selection to the Degree knob.

### Functional meaning

- The note pads select lead notes in the current mode and root.

## 3) Switches

### Switch A

![Glide icon](./control-icons/switch-a-glide.svg) `switchA` on S09/S10
- Read via `GetGlideSwitch()`
- Returns one of:
  - `0.2f`
  - `0.01f`
  - `1.0f`
- These are used as glide settings:
  - `leadGlide = GetGlideSwitch(switchA);`
- Functional effect:
  - lower values = more glide / smoother note transitions
  - `1.0f` = no glide

### Switch B

![Note bank icon](./control-icons/switch-b-bank.svg) `switchB` on S07/S08 selects the note-pad bank:
  - S07 side: 0–4
  - Center: 5–9
  - S08 side: 10–14

## 4) Knobs and sliders

### Root knob (S30)

![Musical key icon](./control-icons/s30-music-key.svg)
- `rootMidi = int(touch->GetAdcValue(root_knob) * 12.0f) + 72;`
- `droneRoot = rootMidi - 24;`
- Functional effect:
  - sets the harmonic base note for the synth
  - determines the root of the current scale and drone pitch reference

### Degree knob (S31)

![Scale degree icon](./control-icons/s31-degree.svg)
- `leadIndex = touch->GetAdcValue(degree_knob) * 15.0f;`
- Functional effect:
  - selects a lead degree from 0 through 15 when no note pad is held

### Lead wave shape (S32)

![Wave shape icon](./control-icons/s32-wave-shape.svg) Blends the lead oscillator smoothly from sine (minimum) to band-limited square (maximum).

### Reverb amount (S33)

![Reverb icon](./control-icons/s33-reverb.svg)
- Combines the lead's dry/wet blend and reverb feedback.
- The control responds linearly: turning it up adds more reverb and lengthens the tail.
- Feedback ranges from approximately 0.75 to 0.95 to avoid near-infinite tails.
- Reverb low-pass frequency is fixed at 4.5 kHz for a darker, more distant tail.

### Drone filter brightness (S34)

![Filter icon](./control-icons/s34-drone-filter.svg)
- Moves the drone filter's base cutoff from MIDI note 48 (dark) to 84 (bright).
- The existing slow LFO continues to modulate the cutoff around that base.

### Drone volume (S35)

![Drone volume icon](./control-icons/s35-drone-volume.svg)
- Controls the drone oscillator level.

### Lead volume fader (S36)

![Lead volume icon](./control-icons/s36-lead-volume.svg)
- Controls the lead oscillator level.
- Functional effect:
  - adjusts the lead level independently of the drone

### Synth volume fader (S37)

![Synth volume icon](./control-icons/s37-synth-volume.svg)
- `volume = GetAdcPow(volume_fader, 2.0f) * fadeGain;`
- Functional effect:
  - sets the level of the synthesized lead and drone mix
  - shaped with a squared curve for more usable response
  - also affected by the P02 fade

## 5) Overall mental model

The control surface is basically:

- Pads = lead mute, fade, direct lead notes, and mode selection
- Switch = lead glide
- Knobs/sliders = musical tuning and processing
- S07/S08 switch = note-pad bank
- S37 = synth mix level; P02 fades both synth and direct input

So the real functional structure is:

- P02 = fade synthesized audio and direct input
- Mode = harmonic context
- Root + Degree = pitch generation
- Note pads + Switch B = lead degrees 0–14
- Lead wave shape = S32
- Reverb amount = S33
- Drone volume = S35
- Switch A = lead glide
- Lead volume = S36
- Synth volume = S37
