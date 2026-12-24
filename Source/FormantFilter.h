#pragma once

#include <algorithm>
#include <array>
#include <cmath>

namespace mathsynth {

// 3-band parallel resonant biquad formant filter modeling a human mouth cavity
// held close to a speaker and opened/closed ("oughhhhh" <-> "wahh").
class FormantFilter {
public:
    void prepare(double newSampleRate) noexcept {
        sampleRate = (newSampleRate > 8000.0) ? newSampleRate : 44100.0;
        reset();
        smoothedOpen = targetOpen;
        smoothedChar = targetChar;
        smoothedQ = targetQ;
        updateCoefficients(smoothedOpen, smoothedChar, smoothedQ);
    }

    void reset() noexcept {
        for (auto& b : bands) {
            b.z1 = 0.0;
            b.z2 = 0.0;
        }
        coeffCountdown = 0;
    }

    void setParameters(float mouthOpen01, float vowelChar01, float resonance01, float wetMix01) noexcept {
        targetOpen = std::clamp(static_cast<double>(mouthOpen01), 0.0, 1.0);
        targetChar = std::clamp(static_cast<double>(vowelChar01), 0.0, 1.0);
        targetQ    = 3.5 + std::clamp(static_cast<double>(resonance01), 0.0, 1.0) * 12.5; // Q: 3.5 .. 16.0
        mix        = std::clamp(static_cast<double>(wetMix01), 0.0, 1.0);
    }

    double processSample(double input) noexcept {
        if (mix <= 1e-4)
            return input;

        // Smooth control parameters to prevent zipper noise on automation/LFO
        constexpr double smooth = 0.004;
        smoothedOpen += (targetOpen - smoothedOpen) * smooth;
        smoothedChar += (targetChar - smoothedChar) * smooth;
        smoothedQ    += (targetQ    - smoothedQ)    * smooth;

        // Recompute biquad coefficients every 16 samples (~0.36ms at 44.1kHz)
        if (--coeffCountdown <= 0) {
            updateCoefficients(smoothedOpen, smoothedChar, smoothedQ);
            coeffCountdown = 16;
        }

        double wet = 0.0;
        for (auto& b : bands) {
            double y = b.b0 * input + b.z1;
            b.z1 = b.b1 * input - b.a1 * y + b.z2;
            b.z2 = b.b2 * input - b.a2 * y;
            wet += y * b.gain;
        }

        // Subtle oral-cavity warmth + makeup gain
        wet = std::tanh(wet * 1.45) * 0.95;
        return input * (1.0 - mix) + wet * mix;
    }

private:
    struct BiquadBand {
        double b0 = 0.0, b1 = 0.0, b2 = 0.0;
        double a1 = 0.0, a2 = 0.0;
        double z1 = 0.0, z2 = 0.0;
        double gain = 1.0;
    };

    static double lerp(double a, double b, double t) noexcept {
        return a + (b - a) * t;
    }

    void setBandpass(BiquadBand& b, double freqHz, double q, double bandGain) noexcept {
        double maxFreq = sampleRate * 0.44;
        double f = std::clamp(freqHz, 80.0, maxFreq);
        double omega = 2.0 * 3.14159265358979323846 * f / sampleRate;
        double sn = std::sin(omega);
        double cs = std::cos(omega);
        double alpha = sn / (2.0 * std::max(q, 0.5));

        // Constant-0dB-peak-gain bandpass (RBJ Audio EQ Cookbook)
        double a0 = 1.0 + alpha;
        b.b0 = (alpha) / a0;
        b.b1 = 0.0;
        b.b2 = (-alpha) / a0;
        b.a1 = (-2.0 * cs) / a0;
        b.a2 = (1.0 - alpha) / a0;
        b.gain = bandGain;
    }

    void updateCoefficients(double open, double vowelChar, double q) noexcept {
        // Vowel targets:
        // Closed mouth ("Ough" /u/):  F1=300, F2=820,  F3=2240
        // Half open    ("Oh"   /o/):  F1=480, F2=940,  F3=2360
        // Open mouth   ("Wah"  /a/):  F1=760, F2=1180, F3=2520
        // Bright open  ("Ya/Ae"/ae/): F1=680, F2=1740, F3=2460
        // Bright wide  ("Ee"   /i/):  F1=310, F2=2280, F3=2950
        double openF1, openF2, openF3;
        if (vowelChar < 0.5) {
            double t = vowelChar * 2.0;
            openF1 = lerp(780.0, 680.0, t);
            openF2 = lerp(1180.0, 1740.0, t);
            openF3 = lerp(2520.0, 2460.0, t);
        } else {
            double t = (vowelChar - 0.5) * 2.0;
            openF1 = lerp(680.0, 320.0, t);
            openF2 = lerp(1740.0, 2280.0, t);
            openF3 = lerp(2460.0, 2950.0, t);
        }

        double f1, f2, f3;
        if (open < 0.45) {
            double t = open / 0.45;
            f1 = lerp(290.0, 480.0, t);
            f2 = lerp(800.0, 950.0, t);
            f3 = lerp(2200.0, 2360.0, t);
        } else {
            double t = (open - 0.45) / 0.55;
            f1 = lerp(480.0, openF1, t);
            f2 = lerp(950.0, openF2, t);
            f3 = lerp(2360.0, openF3, t);
        }

        // F1 carries primary chest/mouth body, F2 carries vowel wah articulation, F3 adds air/lip brightness
        setBandpass(bands[0], f1, q * 0.85, 1.00);
        setBandpass(bands[1], f2, q * 1.05, lerp(0.45, 0.90, open));
        setBandpass(bands[2], f3, q * 1.25, lerp(0.15, 0.42, open));
    }

    double sampleRate = 44100.0;
    double targetOpen = 0.35;
    double targetChar = 0.25;
    double targetQ = 8.0;
    double mix = 0.0;

    double smoothedOpen = 0.35;
    double smoothedChar = 0.25;
    double smoothedQ = 8.0;
    int coeffCountdown = 0;

    std::array<BiquadBand, 3> bands{};
};

} // namespace mathsynth
