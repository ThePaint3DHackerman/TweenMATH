# MathSynth VST3

A JUCE 8.0.8 VST3 & Standalone synthesizer for FL Studio (and any VST3 host) that turns mathematical equations (`y = f(x)`) into 4-bar and 8-bar hardstyle/rawstyle synth loops, complete with a live graphing canvas and a built-in **Mouth Formant ("Ough–Wah")** vocal-tract resonator.

## Features

- **Real-Time Equation Compiler (`MathExpr.h`)**: Write `y = ...` plus helper variables (`t`, `u`, `v`, `b`, `p`, `d`, `r`, `m`, `n`, `z`, `h`, ...) and 1-argument functions (`L(k) = ...`) in Desmos/Sound Factory order. Compiles to lock-free, allocation-free bytecode.
- **4-Bar & 8-Bar DAW-Synced Loops**: Syncs directly to FL Studio's transport & BPM (`x ∈ [-8, 8]` for 4 bars, `x ∈ [-16, 16]` for 8 bars, where 1 unit of `x` = 1 beat), or audition standalone via the `Play` toggle.
- **8 Built-In Presets**: Includes faithful math recreations of all 6 stages from *"What if math was a boss fight?"* plus dedicated 4-Bar Euphoric Hardstyle and 8-Bar Rawstyle Zaag/Gated Kick patches.
- **Mouth Formant ("Ough–Wah") Effect (`FormantFilter.h`)**: 3 parallel resonant biquad bandpass formant filters (F1, F2, F3) modeling an oral cavity held near a speaker. Automate **Mouth Open** in FL Studio or enable the BPM-synced **Mouth LFO** (`1/8` to `4 Bars`) to sweep continuously from closed *"Ough"* (`/u/`) to wide *"Wah"* (`/ɑ/` / `/æ/` / `/i/`).
- **Minimalist UI**: Dark/Light ("Desmos Paper") theme toggle, live `y = f(x)` graph with glowing playhead dot, collapsible monospace equation editor, and slim technical sliders.

## Quick Build via GitHub Actions (No Local Visual Studio Needed)

1. Push this folder to a new GitHub repository.
2. Open the **Actions** tab and run **Build MathSynth VST3 (Windows)** (it also runs automatically on push).
3. Download the `MathSynth-Windows-x64` artifact containing `MathSynth.vst3` and `MathSynth.exe`.
4. Copy `MathSynth.vst3` into `C:\Program Files\Common Files\VST3\` and rescan plugins in FL Studio.

## Local Build (Windows / Visual Studio 2022)

```powershell
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target MathSynth_VST3 MathSynth_Standalone --parallel
```

Built outputs are placed in `build/MathSynth_artefacts/Release/VST3/MathSynth.vst3` and `build/MathSynth_artefacts/Release/Standalone/MathSynth.exe`.

## Equation Syntax Reference

- **Output**: `y = <expression>` (mapped to pitch as `C4 + Transpose + y * PitchScale` semitones; `y = 0` mutes the gate when `Mute y=0` is enabled).
- **Time Variable**: `x` (1 unit = 1 quarter-note beat; `[-8, 8]` for 4 bars, `[-16, 16]` for 8 bars).
- **Operators**: `+`, `-`, `*`, `/`, `^`, `<`, `<=`, `>`, `>=`, `==`, `!=`
- **Functions**: `piecewise(c1, v1, c2, v2, ..., default)`, `mod(a, b)`, `sin`, `cos`, `tan`, `tanh`, `exp`, `log`, `sqrt`, `abs`, `floor`, `ceil`, `round`, `sign`, `min`, `max`, `clamp`, `pow`
- **Constants**: `pi`, `tau`, `e`
- **Comments**: Lines or trailing text starting with `#` or `//` are ignored.
