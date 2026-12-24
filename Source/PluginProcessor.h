#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "HardstyleDSP.h"
#include "MathExpr.h"
#include "Presets.h"
#include <array>
#include <atomic>
#include <memory>
#include <mutex>

class MathSynthAudioProcessor : public juce::AudioProcessor {
public:
    MathSynthAudioProcessor();
    ~MathSynthAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "TweenSynth"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.1; }

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // Equation management (called from UI thread)
    bool compileAndSetEquation(const juce::String& equationText, juce::String& outError);
    juce::String getEquationText() const;
    std::shared_ptr<mathsynth::CompiledProgram> getCompiledProgramSnapshot() const;
    void loadFactoryPreset(int index);

    // Live telemetry for the UI
    double getPlayheadX() const noexcept { return playheadX.load(std::memory_order_relaxed); }
    double getPlayheadY() const noexcept { return playheadY.load(std::memory_order_relaxed); }
    double getCurrentBpm() const noexcept { return currentBpm.load(std::memory_order_relaxed); }
    bool isVoiceActive() const noexcept { return voiceActiveFlag.load(std::memory_order_relaxed); }
    int getActiveMidiNote() const noexcept { return activeMidiNote.load(std::memory_order_relaxed); }
    double getLiveMouthOpen() const noexcept { return liveMouthOpen.load(std::memory_order_relaxed); }
    void resetPlayhead() noexcept { internalBeatPos.store(0.0, std::memory_order_relaxed); }

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    mathsynth::HardstyleEngine engine;

    mutable std::mutex programMutex;
    std::shared_ptr<mathsynth::CompiledProgram> activeProgram;
    juce::String currentEquationText;
    int currentPresetIndex = 5; // Default: 6/6 Final Form - Rawstyle Boss Drop

    double hostSampleRate = 44100.0;
    std::atomic<double> internalBeatPos { 0.0 };
    std::atomic<double> playheadX { -8.0 };
    std::atomic<double> playheadY { 0.0 };
    std::atomic<double> currentBpm { 150.0 };
    std::atomic<double> liveMouthOpen { 0.60 };
    std::atomic<bool> voiceActiveFlag { false };
    std::atomic<int> activeMidiNote { -1 };

    // Audio-thread MIDI state
    std::array<bool, 128> heldNotes {};
    int heldNoteCount = 0;
    int lastMidiNote = 60;
    float midiTranspose = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MathSynthAudioProcessor)
};
