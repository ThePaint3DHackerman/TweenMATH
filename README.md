# TweenMATH (MathSynth VST3)

A JUCE 8.0.8 VST3 & Standalone synthesizer for FL Studio (and any VST3 host) that turns Desmos-style mathematical equations (`y = f(x)`) into 4-bar and 8-bar hardstyle/rawstyle synth loops, complete with a live graphing canvas and a built-in **Mouth Formant ("Ough–Wah")** vocal-tract resonator.

## Features

- **Piano Roll MIDI Activation & Trigger Modes**:
  - **MIDI Gate** *(default)*: Plays immediately whenever you press or hold a key on FL Studio's Piano Roll (even with transport stopped) or play notes in a pattern, transposing pitch relative to `C5` (MIDI 60).
  - **MIDI Restart**: Restarts the 4-bar/8-bar equation loop cleanly from Bar 1 on every new MIDI note-on.
  - **Host Sync**: Runs continuously with FL Studio's transport (and still responds to Piano Roll keys when stopped).
- **Native FL Studio Right-Click Automation**: Right-click any slider, label, dropdown, or toggle to open FL Studio's native VST3 context menu (**Create automation clip**, **Link to controller**, etc.).
- **Real-Time Equation Compiler (`MathExpr.h`)**: Write `y = ...` plus helper variables (`t`, `u`, `v`, `b`, `p`, `d`, `r`, `m`, `n`, `z`, `h`, ...) and 1-argument functions (`L(k) = ...`) in Desmos/Sound Factory order.
- **8 Built-In Presets**: Recreates all 6 stages from *"What if math was a boss fight?"* plus 4-Bar Euphoric Hardstyle and 8-Bar Rawstyle Zaag/Gated Kick patches.
- **Mouth Formant ("Ough–Wah") Filter (`FormantFilter.h`)**: 3 parallel resonant biquad bandpass formant filters (F1, F2, F3) with a live Mouth Aperture visualizer and BPM-synced LFO (`1/8` to `4 Bars`).
- **High-Contrast Dark & Light Themes**: Toggle between FL Studio Dark Slate and crisp jet-black-on-white Desmos Paper mode.

## Quick Build via GitHub Actions

1. Make sure `.github/workflows/build.yml` is committed to your repository (GitHub's web uploader skips hidden `.github` folders unless created directly or pushed via Git).
2. Open the **Actions** tab and run **Build MathSynth VST3 (Windows)** (also runs automatically on push).
3. Download the `MathSynth-Windows-x64` artifact containing `MathSynth.vst3` and `MathSynth.exe`.
4. Copy `MathSynth.vst3` into `C:\Program Files\Common Files\VST3\` and rescan plugins in FL Studio.
