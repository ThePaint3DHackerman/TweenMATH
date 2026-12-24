#include "PluginProcessor.h"
#include "PluginEditor.h"

MathSynthAudioProcessor::MathSynthAudioProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMETERS", createParameterLayout())
{
    loadFactoryPreset(5); // 6/6 Final Form - Rawstyle Boss Drop
}

juce::AudioProcessorValueTreeState::ParameterLayout MathSynthAudioProcessor::createParameterLayout() {
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("loopBars", 1), "Loop Length",
        juce::StringArray { "4 Bars", "8 Bars" }, 0));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("waveform", 1), "Waveform",
        juce::StringArray { "Saw", "Square", "RawFold", "Sine", "SubSaw" }, 2));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("pitchScale", 1), "Pitch Scale",
        juce::NormalisableRange<float>(1.0f, 16.0f, 0.01f), 7.79f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("transpose", 1), "Transpose",
        juce::NormalisableRange<float>(-24.0f, 24.0f, 1.0f), 0.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("drive", 1), "Hardstyle Drive",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.85f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("gain", 1), "Output Gain",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.75f));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("muteZero", 1), "Mute At y=0", true));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID("freeRun", 1), "Internal Play", false));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("internalBpm", 1), "Internal BPM",
        juce::NormalisableRange<float>(60.0f, 220.0f, 0.5f), 150.0f));

    // Mouth Formant ("Wahh-Oughhh") parameters
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("mouthMix", 1), "Mouth Mix",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.45f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("mouthOpen", 1), "Mouth Open (Ough-Wah)",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.60f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("mouthVowel", 1), "Mouth Vowel Shape",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.25f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("mouthReso", 1), "Mouth Resonance",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.60f));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID("mouthLfoSync", 1), "Mouth LFO Sync",
        juce::StringArray { "Off", "1/8", "1/4", "1/2", "1 Bar", "2 Bars", "4 Bars" }, 4));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("mouthLfoDepth", 1), "Mouth LFO Depth",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.35f));

    return { params.begin(), params.end() };
}

void MathSynthAudioProcessor::prepareToPlay(double sampleRate, int /*samplesPerBlock*/) {
    hostSampleRate = (sampleRate > 8000.0) ? sampleRate : 44100.0;
    engine.prepare(hostSampleRate);
}

void MathSynthAudioProcessor::releaseResources() {
    engine.reset();
}

bool MathSynthAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
    const auto& out = layouts.getMainOutputChannelSet();
    return (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

bool MathSynthAudioProcessor::compileAndSetEquation(const juce::String& equationText, juce::String& outError) {
    auto compiled = mathsynth::MathCompiler::compile(equationText.toStdString());
    if (!compiled || !compiled->valid) {
        outError = compiled ? juce::String(compiled->errorMessage) : "Unknown compilation error";
        return false;
    }
    {
        std::lock_guard<std::mutex> lock(programMutex);
        activeProgram = std::move(compiled);
        currentEquationText = equationText;
    }
    outError.clear();
    return true;
}

juce::String MathSynthAudioProcessor::getEquationText() const {
    std::lock_guard<std::mutex> lock(programMutex);
    return currentEquationText;
}

std::shared_ptr<mathsynth::CompiledProgram> MathSynthAudioProcessor::getCompiledProgramSnapshot() const {
    std::lock_guard<std::mutex> lock(programMutex);
    return activeProgram;
}

void MathSynthAudioProcessor::loadFactoryPreset(int index) {
    const auto& presets = mathsynth::getFactoryPresets();
    if (index < 0 || index >= static_cast<int>(presets.size()))
        return;

    currentPresetIndex = index;
    const auto& p = presets[static_cast<size_t>(index)];

    juce::String err;
    compileAndSetEquation(juce::String(p.equations), err);

    auto setParam = [&](const juce::String& id, float value) {
        if (auto* param = apvts.getParameter(id)) {
            param->setValueNotifyingHost(param->convertTo0to1(value));
        }
    };

    setParam("loopBars", p.bars == 8 ? 1.0f : 0.0f);
    setParam("waveform", static_cast<float>(p.waveform));
    setParam("pitchScale", p.pitchScale);
    setParam("drive", p.drive);
    setParam("muteZero", p.muteZero ? 1.0f : 0.0f);
    setParam("mouthMix", p.mouthMix);
    setParam("mouthOpen", p.mouthOpen);
}

void MathSynthAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) {
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();

    // Optional MIDI transposition (C4 = MIDI 60 is 0 semitones)
    for (const auto metadata : midiMessages) {
        const auto msg = metadata.getMessage();
        if (msg.isNoteOn()) {
            midiTranspose = static_cast<float>(msg.getNoteNumber() - 60);
        }
    }

    // Grab compiled program snapshot without blocking audio thread if UI is compiling
    std::shared_ptr<mathsynth::CompiledProgram> prog;
    {
        std::unique_lock<std::mutex> lock(programMutex, std::try_to_lock);
        if (lock.owns_lock())
            prog = activeProgram;
    }

    mathsynth::SynthParams p;
    p.loopBars      = (*apvts.getRawParameterValue("loopBars") >= 0.5f) ? 8 : 4;
    p.waveform      = static_cast<int>(std::round(*apvts.getRawParameterValue("waveform")));
    p.pitchScale    = *apvts.getRawParameterValue("pitchScale");
    p.transpose     = *apvts.getRawParameterValue("transpose");
    p.drive         = *apvts.getRawParameterValue("drive");
    p.gain          = *apvts.getRawParameterValue("gain");
    p.muteZero      = (*apvts.getRawParameterValue("muteZero") >= 0.5f);
    p.mouthMix      = *apvts.getRawParameterValue("mouthMix");
    p.mouthOpen     = *apvts.getRawParameterValue("mouthOpen");
    p.mouthVowel    = *apvts.getRawParameterValue("mouthVowel");
    p.mouthReso     = *apvts.getRawParameterValue("mouthReso");
    p.mouthLfoSync  = static_cast<int>(std::round(*apvts.getRawParameterValue("mouthLfoSync")));
    p.mouthLfoDepth = *apvts.getRawParameterValue("mouthLfoDepth");

    const bool freeRun = (*apvts.getRawParameterValue("freeRun") >= 0.5f);
    double bpm = static_cast<double>(*apvts.getRawParameterValue("internalBpm"));
    bool hostPlaying = false;
    double beatPos = internalBeatPos.load(std::memory_order_relaxed);

    if (auto* ph = getPlayHead()) {
        if (auto posInfo = ph->getPosition()) {
            if (auto hostBpm = posInfo->getBpm()) {
                if (*hostBpm > 20.0 && *hostBpm < 400.0)
                    bpm = *hostBpm;
            }
            hostPlaying = posInfo->getIsPlaying();
            if (hostPlaying) {
                if (auto ppq = posInfo->getPpqPosition()) {
                    beatPos = *ppq;
                }
            }
        }
    }

    currentBpm.store(bpm, std::memory_order_relaxed);
    const bool playing = hostPlaying || freeRun;
    transportActive.store(playing, std::memory_order_relaxed);

    if (!playing || !prog || !prog->valid) {
        buffer.clear();
        return;
    }

    const double beatsPerSample = (bpm / 60.0) / hostSampleRate;
    double lastX = playheadX.load(std::memory_order_relaxed);
    double lastY = playheadY.load(std::memory_order_relaxed);

    for (int i = 0; i < numSamples; ++i) {
        double sample = engine.processSample(prog.get(), beatPos, p, midiTranspose, lastX, lastY);
        float outF = static_cast<float>(sample);
        for (int ch = 0; ch < numChannels; ++ch)
            buffer.setSample(ch, i, outF);
        beatPos += beatsPerSample;
    }

    if (!hostPlaying) {
        const double totalBeats = (p.loopBars == 8) ? 32.0 : 16.0;
        beatPos = beatPos - totalBeats * std::floor(beatPos / totalBeats);
        internalBeatPos.store(beatPos, std::memory_order_relaxed);
    }

    playheadX.store(lastX, std::memory_order_relaxed);
    playheadY.store(lastY, std::memory_order_relaxed);
}

int MathSynthAudioProcessor::getNumPrograms() {
    return static_cast<int>(mathsynth::getFactoryPresets().size());
}

int MathSynthAudioProcessor::getCurrentProgram() {
    return currentPresetIndex;
}

void MathSynthAudioProcessor::setCurrentProgram(int index) {
    loadFactoryPreset(index);
}

const juce::String MathSynthAudioProcessor::getProgramName(int index) {
    const auto& presets = mathsynth::getFactoryPresets();
    if (index >= 0 && index < static_cast<int>(presets.size()))
        return presets[static_cast<size_t>(index)].name;
    return {};
}

void MathSynthAudioProcessor::changeProgramName(int, const juce::String&) {}

void MathSynthAudioProcessor::getStateInformation(juce::MemoryBlock& destData) {
    auto state = apvts.copyState();
    state.setProperty("equationText", getEquationText(), nullptr);
    state.setProperty("presetIndex", currentPresetIndex, nullptr);
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void MathSynthAudioProcessor::setStateInformation(const void* data, int sizeInBytes) {
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml && xml->hasTagName(apvts.state.getType())) {
        auto tree = juce::ValueTree::fromXml(*xml);
        apvts.replaceState(tree);
        if (tree.hasProperty("presetIndex"))
            currentPresetIndex = static_cast<int>(tree.getProperty("presetIndex"));
        if (tree.hasProperty("equationText")) {
            juce::String err;
            compileAndSetEquation(tree.getProperty("equationText").toString(), err);
        }
    }
}

juce::AudioProcessorEditor* MathSynthAudioProcessor::createEditor() {
    return new MathSynthAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new MathSynthAudioProcessor();
}
