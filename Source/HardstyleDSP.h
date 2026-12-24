#pragma once

#include "FormantFilter.h"
#include "MathExpr.h"
#include <algorithm>
#include <cmath>

namespace mathsynth {

struct SynthParams {
    int waveform = 0;         // 0=Saw, 1=Square, 2=RawFold, 3=Sine, 4=SubSaw
    int loopBars = 4;         // 4 or 8
    float pitchScale = 7.79f; // semitones per y-unit
    float transpose = 0.0f;   // semitones (-24 .. +24)
    float drive = 0.5f;       // hardstyle distortion 0..1
    float gain = 0.75f;       // output gain 0..1
    bool muteZero = true;     // gate off when y == 0

    // Mouth Formant ("Wahh-Oughhh") parameters
    float mouthMix = 0.0f;
    float mouthOpen = 0.35f;
    float mouthVowel = 0.25f;
    float mouthReso = 0.55f;
    int mouthLfoSync = 0;     // 0=Off, 1=1/8, 2=1/4, 3=1/2, 4=1Bar, 5=2Bar, 6=4Bar
    float mouthLfoDepth = 0.0f;
};

class HardstyleEngine {
public:
    void prepare(double newSampleRate) noexcept {
        sampleRate = (newSampleRate > 8000.0) ? newSampleRate : 44100.0;
        formant.prepare(sampleRate);
        reset();
    }

    void reset() noexcept {
        phase = 0.0;
        subPhase = 0.0;
        gateEnv = 0.0;
        voiceEnv = 0.0;
        dcX1 = 0.0;
        dcY1 = 0.0;
        lastEffectiveMouthOpen = 0.35;
        formant.reset();
    }

    double getLastEffectiveMouthOpen() const noexcept {
        return lastEffectiveMouthOpen;
    }

    // beatPosition is continuous quarter-note beats (0..16 for 4 bars, 0..32 for 8 bars)
    // x is mapped to [-halfBeats, +halfBeats] matching the YouTube Short's centered graph.
    double processSample(const CompiledProgram* prog,
                         double beatPosition,
                         const SynthParams& p,
                         float midiTransposeSemitones,
                         bool voiceActive,
                         double& outX,
                         double& outY) noexcept {
        const double totalBeats = (p.loopBars == 8) ? 32.0 : 16.0;
        const double halfBeats = totalBeats * 0.5;
        double wrappedBeat = beatPosition - totalBeats * std::floor(beatPosition / totalBeats);
        double x = wrappedBeat - halfBeats; // [-8, 8] for 4 bars, [-16, 16] for 8 bars

        double y = (prog && prog->valid) ? prog->evaluate(x) : 0.0;
        outX = x;
        outY = y;

        // Smooth MIDI/transport voice envelope (eliminates clicks on Piano Roll note on/off)
        double targetVoice = voiceActive ? 1.0 : 0.0;
        double voiceCoeff = (targetVoice > voiceEnv)
                                ? (1.0 - std::exp(-1.0 / (0.002 * sampleRate)))
                                : (1.0 - std::exp(-1.0 / (0.006 * sampleRate)));
        voiceEnv += (targetVoice - voiceEnv) * voiceCoeff;

        // Compute effective mouth aperture even while idle so UI animates smoothly
        float effOpen = p.mouthOpen;
        if (p.mouthLfoSync > 0 && p.mouthLfoDepth > 0.001f) {
            static constexpr double kLfoPeriodsBeats[] = { 0.0, 0.5, 1.0, 2.0, 4.0, 8.0, 16.0 };
            int idx = std::clamp(p.mouthLfoSync, 0, 6);
            double period = kLfoPeriodsBeats[idx];
            if (period > 0.0) {
                double lfoPhase = beatPosition / period;
                double lfoVal = 0.5 - 0.5 * std::cos(kTau * lfoPhase);
                effOpen = std::clamp(p.mouthOpen + static_cast<float>((lfoVal - 0.5) * 2.0 * p.mouthLfoDepth), 0.0f, 1.0f);
            }
        }
        lastEffectiveMouthOpen = static_cast<double>(effOpen);

        if (voiceEnv < 1e-6 && !voiceActive) {
            return 0.0;
        }

        // Clickless gate when y == 0
        bool active = (!p.muteZero) || (std::abs(y) > 1e-7);
        double targetGate = active ? 1.0 : 0.0;
        double gateCoeff = (targetGate > gateEnv)
                               ? (1.0 - std::exp(-1.0 / (0.0015 * sampleRate)))
                               : (1.0 - std::exp(-1.0 / (0.0035 * sampleRate)));
        gateEnv += (targetGate - gateEnv) * gateCoeff;

        // Pitch calculation: base C4 (MIDI 60) + transpose + MIDI offset + y * pitchScale
        double semitones = 60.0 + static_cast<double>(p.transpose)
                         + static_cast<double>(midiTransposeSemitones)
                         + y * static_cast<double>(p.pitchScale);
        semitones = std::clamp(semitones, 12.0, 128.0);
        double freqHz = 440.0 * std::pow(2.0, (semitones - 69.0) / 12.0);
        freqHz = std::clamp(freqHz, 18.0, sampleRate * 0.45);

        double inc = freqHz / sampleRate;
        phase += inc;
        if (phase >= 1.0) phase -= std::floor(phase);

        subPhase += inc * 0.5;
        if (subPhase >= 1.0) subPhase -= std::floor(subPhase);

        double osc = 0.0;
        switch (p.waveform) {
            case 0: // Crisp Saw
                osc = 2.0 * phase - 1.0;
                break;
            case 1: // Square / Pulse
                osc = (phase < 0.5) ? 0.85 : -0.85;
                break;
            case 2: // RawFold
            {
                double s = std::sin(kTau * phase) * 1.8 + (2.0 * phase - 1.0) * 0.65;
                osc = std::sin(s * 1.75);
                break;
            }
            case 3: // Pure Sine
                osc = std::sin(kTau * phase);
                break;
            case 4: // SubSaw
            default:
                osc = (2.0 * phase - 1.0) * 0.65 + std::sin(kTau * subPhase) * 0.55;
                break;
        }

        double sig = osc * gateEnv * voiceEnv;

        // Hardstyle asymmetric clip + saturation drive
        if (p.drive > 0.001f) {
            double d = 1.0 + static_cast<double>(p.drive) * 14.0;
            double asym = sig * d + 0.12 * static_cast<double>(p.drive) * voiceEnv;
            double clipped = std::tanh(asym) * 0.72 + std::clamp(asym * 0.55, -1.0, 1.0) * 0.28;
            sig = clipped;
        }

        // DC blocker
        double dcOut = sig - dcX1 + 0.995 * dcY1;
        dcX1 = sig;
        dcY1 = dcOut;
        sig = dcOut;

        // Mouth Formant ("Wahh-Oughhh") stage
        formant.setParameters(effOpen, p.mouthVowel, p.mouthReso, p.mouthMix);
        sig = formant.processSample(sig);

        // Output gain + soft safety limiter
        sig = std::tanh(sig * static_cast<double>(p.gain) * 1.15);
        return std::isfinite(sig) ? sig : 0.0;
    }

private:
    double sampleRate = 44100.0;
    double phase = 0.0;
    double subPhase = 0.0;
    double gateEnv = 0.0;
    double voiceEnv = 0.0;
    double dcX1 = 0.0;
    double dcY1 = 0.0;
    double lastEffectiveMouthOpen = 0.35;
    FormantFilter formant;
};

} // namespace mathsynth
