#pragma once

#include <string>
#include <vector>

namespace mathsynth {

struct SynthPreset {
    std::string name;
    int bars = 4;             // 4 or 8
    int waveform = 0;         // 0=Saw, 1=Square, 2=RawFold, 3=Sine, 4=SubSaw
    float pitchScale = 7.79f; // semitones per y-unit (7.79 matches Sound Factory)
    float drive = 0.45f;      // hardstyle distortion 0..1
    bool muteZero = true;     // gate off when y == 0
    float mouthMix = 0.0f;    // default mouth formant wet mix 0..1
    float mouthOpen = 0.35f;  // 0=Ough, 1=Wah
    std::string equations;
};

inline const std::vector<SynthPreset>& getFactoryPresets() {
    static const std::vector<SynthPreset> presets = {
        {
            "1/6 Boss Intro - Wing Growl (4 Bar)",
            4, 2, 7.79f, 0.55f, false, 0.35f, 0.40f,
            "y = 6/5 - 1 + h * (cos(u^6 * 9 * pi * exp(-30 * u^2)) - 1)\n"
            "t = abs(x) - 4\n"
            "u = t - 0.75\n"
            "h = (16 - t^2) / 20"
        },
        {
            "2/6 First Attack - 16-Step Acid Arp (4 Bar)",
            4, 0, 7.79f, 0.35f, true, 0.0f, 0.50f,
            "y = piecewise(a < 0.76 + s, r + L(p) + s * max(2 * a - 1, 0) * (L(p + 1) - L(p)), 0) / 7.79\n"
            "r = piecewise(x < -4, -3, x < 0, -7, x < 4, -5, -8)\n"
            "a = mod(4 * x, 1)\n"
            "p = mod(floor(4 * x), 16)\n"
            "q = piecewise(x < -4, 1, x < 4, 2, 3)\n"
            "u = piecewise(x < -4, 3, 4)\n"
            "s = mod(floor(1000010010010000 / 10^(15 - p)), 10)\n"
            "L(k) = piecewise(k < 1, 0, k < 2, 12, k < 3, 12 + q, k < 4, 12, k < 6, 0, k < 7, 7, k < 8, 10, k < 9, 8, k < 10, 10, k < 11, 7, k < 12, 0, k < 13, 10, k < 14, 12, k < 15, 7, 10)"
        },
        {
            "3/6 Dodge! - Hardstyle Kick & Screech (4 Bar)",
            4, 2, 7.79f, 0.72f, true, 0.25f, 0.65f,
            "y = piecewise(d < 1, 0, d < 2, -15 + 39 * exp(-10 * v) + 1.4 * sin(20 * pi * v), d < 3, piecewise(u < 0.66, 19 - 9 * u + 2 * sin(80 * pi * u), 0), d < 4, piecewise(v < 0.83, 9 + 7 * (1 - v) * sin(14 * pi * v), 0), piecewise(u < 0.5, 8 + 8 * (1 - v) * sin(72 * pi * v), 0)) / 7.79\n"
            "u = mod(4 * x, 1)\n"
            "v = mod(2 * x, 1)\n"
            "d = mod(floor(piecewise(x < -6, 11203320, x < -4, 11223302, x < -2, 11023122, x < 0, 11113302, x < 2, 11203320, x < 4, 11223322, x < 6, 11023302, 11224444) / 10^(7 - floor(4 * mod(x, 2)))), 10)"
        },
        {
            "4/6 One Life Left - Reverse Bass & Tok (4 Bar)",
            4, 4, 7.79f, 0.78f, true, 0.30f, 0.45f,
            "y = piecewise(d < 2, r - 12 + 37 * exp(-9 * v), d < 4, r + 12 + 12 * (d - 2) + 9 * v^3 + 1.6 * sin(30 * pi * v), piecewise(v < 0.7, 14 - 33 * v + 5 * sin(96 * pi * v), 0)) / 7.79\n"
            "r = piecewise(x < -4, -3, x < 0, -7, x < 4, -5, -8)\n"
            "v = mod(2 * x, 1)\n"
            "d = mod(floor(piecewise(x < -4, 12213212, x < 0, 12312213, x < 4, 12213212, 13212314) / 10^(7 - floor(2 * mod(x, 4)))), 10)"
        },
        {
            "5/6 Wait For It - Pluck Arpeggio (4 Bar)",
            4, 0, 7.79f, 0.30f, true, 0.0f, 0.50f,
            "y = piecewise(z < 1.55, m + 12 * exp(-9 * z), 0) / 7.79\n"
            "p = mod(4 * x, 16)\n"
            "j = piecewise(p < 6, floor(p / 3), floor(p / 2) - 1)\n"
            "z = piecewise(p < 6, mod(p, 3), mod(p, 2))\n"
            "n = mod(floor(piecewise(x < -4, 4767542, x < 0, 2545321, x < 4, 3656431, 4246740) / 10^(6 - j)), 10)\n"
            "m = 9 + floor((12 * n + 2) / 7) + (1 - (x < 4)) * (abs(n - 6) < 1)"
        },
        {
            "6/6 Final Form - Rawstyle Boss Drop (4 Bar)",
            4, 2, 7.79f, 0.85f, true, 0.45f, 0.60f,
            "y = piecewise(b < 0.18, -15 + 40 * exp(-23 * b) + 1.5 * sin(24 * pi * b), m + 3 * exp(-14 * z) + 0.32 * sin(14 * pi * x)) / 7.79\n"
            "b = mod(x, 1)\n"
            "p = mod(4 * x, 16)\n"
            "j = piecewise(p < 6, floor(p / 3), floor(p / 2) - 1)\n"
            "z = piecewise(p < 6, mod(p, 3), mod(p, 2))\n"
            "n = mod(floor(piecewise(x < -4, 4767542, x < 0, 2545321, x < 4, 3656431, 4246740) / 10^(6 - j)), 10)\n"
            "m = 9 + floor((12 * n + 2) / 7) + (1 - (x < 4)) * (abs(n - 6) < 1)"
        },
        {
            "Hardstyle 4-Bar - Euphoric Kick & Lead",
            4, 0, 7.79f, 0.70f, true, 0.20f, 0.55f,
            "y = piecewise(b < 0.22, root - 14 + 44 * exp(-20 * b) + 1.2 * sin(30 * pi * b), b < 0.42, root - 14 + 2.5 * sin(8 * pi * b), lead + 0.35 * sin(12 * pi * x)) / 7.79\n"
            "b = mod(x, 1)\n"
            "step = mod(floor(2 * x), 8)\n"
            "root = piecewise(x < -4, -3, x < 0, -7, x < 4, -5, -8)\n"
            "mel = mod(floor(piecewise(x < -4, 77975542, x < 0, 55754420, x < 4, 77997542, 99775420) / 10^(7 - step)), 10)\n"
            "lead = 12 + floor((12 * mel + 2) / 7)"
        },
        {
            "Rawstyle 8-Bar - Zaag & Gated Kick",
            8, 2, 7.79f, 0.90f, true, 0.55f, 0.70f,
            "y = piecewise(sec < 1, kick, sec < 2, zaag, sec < 3, kickRoll, dropLead) / 7.79\n"
            "b = mod(x, 1)\n"
            "u = mod(2 * x, 1)\n"
            "q = mod(4 * x, 1)\n"
            "sec = piecewise(x < -8, 0, x < 0, 1, x < 8, 2, 3)\n"
            "r = piecewise(x < -12, -5, x < -8, -7, x < -4, -5, x < 0, -8, x < 4, -5, x < 8, -3, x < 12, -5, -7)\n"
            "kick = r - 12 + 42 * exp(-18 * b) + 2.2 * sin(26 * pi * b) * exp(-4 * b)\n"
            "zaag = piecewise(b < 0.16, r - 12 + 46 * exp(-25 * b), r + 7 + 5 * sin(44 * pi * b) + 3 * (1 - b))\n"
            "kickRoll = piecewise(u < 0.65, r - 10 + 38 * exp(-16 * q) + 1.8 * sin(36 * pi * q), 0)\n"
            "step = mod(floor(4 * x), 8)\n"
            "deg = mod(floor(piecewise(x < 12, 75797542, 97975420) / 10^(7 - step)), 10)\n"
            "dropLead = piecewise(b < 0.18, r - 14 + 45 * exp(-24 * b), 14 + floor((12 * deg + 2) / 7) + 4 * exp(-12 * u) + 0.5 * sin(16 * pi * x))"
        }
    };
    return presets;
}

} // namespace mathsynth
