#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include <vector>

class SlimLookAndFeel : public juce::LookAndFeel_V4 {
public:
    bool darkMode = true;

    void drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float /*minSliderPos*/, float /*maxSliderPos*/,
                          juce::Slider::SliderStyle /*style*/, juce::Slider& /*slider*/) override {
        const float trackH = 4.0f;
        const float cy = y + height * 0.5f;
        const float trackX = static_cast<float>(x) + 4.0f;
        const float trackW = static_cast<float>(width) - 8.0f;

        auto bgTrack = darkMode ? juce::Colour(0xff2c3038) : juce::Colour(0xffd6d9e0);
        auto fillCol = darkMode ? juce::Colour(0xff38bdf8) : juce::Colour(0xff1d4ed8);
        auto thumbCol = darkMode ? juce::Colour(0xffe2e8f0) : juce::Colour(0xff0f172a);

        g.setColour(bgTrack);
        g.fillRoundedRectangle(trackX, cy - trackH * 0.5f, trackW, trackH, 2.0f);

        float clampedPos = juce::jlimit(trackX, trackX + trackW, sliderPos);
        g.setColour(fillCol);
        g.fillRoundedRectangle(trackX, cy - trackH * 0.5f, clampedPos - trackX, trackH, 2.0f);

        g.setColour(thumbCol);
        g.fillEllipse(clampedPos - 5.0f, cy - 5.0f, 10.0f, 10.0f);
    }
};

class MathGraphComponent : public juce::Component {
public:
    MathGraphComponent(MathSynthAudioProcessor& p) : processor(p) {}

    void setDarkMode(bool dark) { darkMode = dark; repaint(); }
    void rebuildCurve();
    void paint(juce::Graphics& g) override;
    void resized() override { rebuildCurve(); }

private:
    MathSynthAudioProcessor& processor;
    bool darkMode = true;
    int cachedBars = 4;
    std::vector<double> curveY;
    double yMin = -4.0;
    double yMax = 5.0;
};

class MathSynthAudioProcessorEditor : public juce::AudioProcessorEditor,
                                      private juce::Timer {
public:
    explicit MathSynthAudioProcessorEditor(MathSynthAudioProcessor&);
    ~MathSynthAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void applyTheme();
    void applyEquationFromEditor();
    void syncUiFromProcessor();

    struct LabeledSlider {
        juce::Label label;
        juce::Slider slider;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    void initSlimSlider(LabeledSlider& ls, const juce::String& name, const juce::String& paramId);

    MathSynthAudioProcessor& processor;
    SlimLookAndFeel slimLaf;
    bool darkMode = true;
    bool showEquations = true;
    int lastBarsState = 4;

    // Top bar
    juce::ComboBox presetBox;
    juce::ComboBox loopBarsBox;
    juce::ToggleButton freeRunBtn { "Play" };
    juce::Label bpmLabel;
    juce::TextButton toggleEqBtn { "Equations" };
    juce::TextButton themeBtn { "Light" };

    // Graph canvas
    MathGraphComponent graphCanvas;

    // Collapsible equation editor
    juce::TextEditor eqEditor;
    juce::TextButton applyEqBtn { "Apply" };
    juce::Label statusLabel;

    // Synth controls
    juce::Label synthSectionLabel { {}, "SYNTH" };
    juce::ComboBox waveformBox;
    juce::ToggleButton muteZeroBtn { "Mute y=0" };
    LabeledSlider driveSlider;
    LabeledSlider pitchScaleSlider;
    LabeledSlider transposeSlider;
    LabeledSlider gainSlider;

    // Mouth Formant ("Wahh-Oughhh") controls
    juce::Label mouthSectionLabel { {}, "MOUTH FORMANT (OUGH - WAH)" };
    LabeledSlider mouthMixSlider;
    LabeledSlider mouthOpenSlider;
    LabeledSlider mouthVowelSlider;
    LabeledSlider mouthResoSlider;
    juce::ComboBox mouthLfoSyncBox;
    LabeledSlider mouthLfoDepthSlider;

    // Parameter attachments
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> loopBarsAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> freeRunAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> waveformAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> muteZeroAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> mouthLfoSyncAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MathSynthAudioProcessorEditor)
};
