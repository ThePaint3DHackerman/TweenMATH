#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include <cmath>
#include <unordered_map>
#include <vector>

struct ThemePalette {
    bool isDark = true;
    juce::Colour windowBg;
    juce::Colour cardBg;
    juce::Colour inputBg;
    juce::Colour border;
    juce::Colour textPrimary;
    juce::Colour textSecondary;
    juce::Colour trackBg;
    juce::Colour accentSynth;
    juce::Colour accentMouth;
    juce::Colour graphBg;
    juce::Colour graphGrid;
    juce::Colour graphAxis;
    juce::Colour graphCurve;
    juce::Colour statusOk;
    juce::Colour statusErr;
    juce::Colour activeLed;

    static ThemePalette makeDark() {
        ThemePalette p;
        p.isDark        = true;
        p.windowBg      = juce::Colour(0xff11141a);
        p.cardBg        = juce::Colour(0xff191e27);
        p.inputBg       = juce::Colour(0xff12161e);
        p.border        = juce::Colour(0xff2c3444);
        p.textPrimary   = juce::Colour(0xfff1f5f9);
        p.textSecondary = juce::Colour(0xffcbd5e1);
        p.trackBg       = juce::Colour(0xff2a3241);
        p.accentSynth   = juce::Colour(0xff38bdf8);
        p.accentMouth   = juce::Colour(0xfff59e0b);
        p.graphBg       = juce::Colour(0xff101319);
        p.graphGrid     = juce::Colour(0xff222936);
        p.graphAxis     = juce::Colour(0xff526075);
        p.graphCurve    = juce::Colour(0xff38bdf8);
        p.statusOk      = juce::Colour(0xff4ade80);
        p.statusErr     = juce::Colour(0xfff87171);
        p.activeLed     = juce::Colour(0xff22c55e);
        return p;
    }

    static ThemePalette makeLight() {
        ThemePalette p;
        p.isDark        = false;
        p.windowBg      = juce::Colour(0xffeef2f7);
        p.cardBg        = juce::Colour(0xffffffff);
        p.inputBg       = juce::Colour(0xfff8fafc);
        p.border        = juce::Colour(0xffcbd5e1);
        p.textPrimary   = juce::Colour(0xff0b0f19); // Jet black for crisp contrast
        p.textSecondary = juce::Colour(0xff1e293b); // Deep slate, never washed-out gray
        p.trackBg       = juce::Colour(0xffcbd5e1);
        p.accentSynth   = juce::Colour(0xff1d4ed8);
        p.accentMouth   = juce::Colour(0xffd97706);
        p.graphBg       = juce::Colour(0xffffffff);
        p.graphGrid     = juce::Colour(0xffe2e8f0);
        p.graphAxis     = juce::Colour(0xff64748b);
        p.graphCurve    = juce::Colour(0xff0b0f19);
        p.statusOk      = juce::Colour(0xff15803d);
        p.statusErr     = juce::Colour(0xffb91c1c);
        p.activeLed     = juce::Colour(0xff16a34a);
        return p;
    }
};

class StudioLookAndFeel : public juce::LookAndFeel_V4 {
public:
    ThemePalette palette = ThemePalette::makeDark();

    void drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float /*minSliderPos*/, float /*maxSliderPos*/,
                          juce::Slider::SliderStyle /*style*/, juce::Slider& slider) override {
        const float trackH = 4.0f;
        const float cy = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
        const float trackX = static_cast<float>(x) + 5.0f;
        const float trackW = std::max(4.0f, static_cast<float>(width) - 10.0f);

        auto accent = slider.findColour(juce::Slider::trackColourId);
        if (accent.isTransparent())
            accent = palette.accentSynth;

        g.setColour(palette.trackBg);
        g.fillRoundedRectangle(trackX, cy - trackH * 0.5f, trackW, trackH, 2.0f);

        float clampedPos = juce::jlimit(trackX, trackX + trackW, sliderPos);
        g.setColour(accent);
        g.fillRoundedRectangle(trackX, cy - trackH * 0.5f, clampedPos - trackX, trackH, 2.0f);

        // High-contrast thumb with subtle ring
        g.setColour(palette.cardBg);
        g.fillEllipse(clampedPos - 6.0f, cy - 6.0f, 12.0f, 12.0f);
        g.setColour(accent);
        g.drawEllipse(clampedPos - 5.2f, cy - 5.2f, 10.4f, 10.4f, 2.0f);
    }

    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& btn,
                          bool shouldDrawButtonAsHighlighted, bool /*shouldDrawButtonAsDown*/) override {
        auto bounds = btn.getLocalBounds().toFloat();
        const float boxSize = 14.0f;
        auto box = juce::Rectangle<float>(bounds.getX() + 2.0f, bounds.getCentreY() - boxSize * 0.5f, boxSize, boxSize);

        g.setColour(btn.getToggleState() ? palette.accentSynth : palette.inputBg);
        g.fillRoundedRectangle(box, 3.0f);
        g.setColour(shouldDrawButtonAsHighlighted ? palette.accentSynth : palette.border);
        g.drawRoundedRectangle(box, 3.0f, 1.2f);

        if (btn.getToggleState()) {
            juce::Path tick;
            tick.startNewSubPath(box.getX() + 3.0f, box.getCentreY());
            tick.lineTo(box.getX() + 6.0f, box.getBottom() - 3.5f);
            tick.lineTo(box.getRight() - 3.0f, box.getY() + 3.5f);
            g.setColour(juce::Colours::white);
            g.strokePath(tick, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        g.setColour(palette.textPrimary);
        g.setFont(juce::FontOptions(12.0f));
        auto textBounds = bounds.withTrimmedLeft(boxSize + 8.0f);
        g.drawFittedText(btn.getButtonText(), textBounds.toNearestInt(), juce::Justification::centredLeft, 1);
    }

    void drawButtonBackground(juce::Graphics& g, juce::Button& button,
                              const juce::Colour& /*backgroundColour*/,
                              bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override {
        auto bounds = button.getLocalBounds().toFloat().reduced(0.5f);
        auto fill = palette.inputBg;
        if (shouldDrawButtonAsDown)
            fill = palette.accentSynth.withAlpha(0.25f);
        else if (shouldDrawButtonAsHighlighted)
            fill = palette.border.withAlpha(0.45f);

        g.setColour(fill);
        g.fillRoundedRectangle(bounds, 4.0f);
        g.setColour(shouldDrawButtonAsHighlighted ? palette.accentSynth : palette.border);
        g.drawRoundedRectangle(bounds, 4.0f, 1.0f);
    }

    void drawButtonText(juce::Graphics& g, juce::TextButton& button,
                        bool /*shouldDrawButtonAsHighlighted*/, bool /*shouldDrawButtonAsDown*/) override {
        g.setColour(palette.textPrimary);
        g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
        g.drawFittedText(button.getButtonText(), button.getLocalBounds().reduced(6, 2),
                         juce::Justification::centred, 1);
    }

    void drawComboBox(juce::Graphics& g, int width, int height, bool /*isButtonDown*/,
                      int /*buttonX*/, int /*buttonY*/, int /*buttonW*/, int /*buttonH*/,
                      juce::ComboBox& box) override {
        auto bounds = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height)).reduced(0.5f);
        g.setColour(palette.inputBg);
        g.fillRoundedRectangle(bounds, 4.0f);
        g.setColour(box.isMouseOver() ? palette.accentSynth : palette.border);
        g.drawRoundedRectangle(bounds, 4.0f, 1.0f);

        // Chevron arrow
        juce::Path arrow;
        float cx = static_cast<float>(width) - 13.0f;
        float cy = static_cast<float>(height) * 0.5f;
        arrow.startNewSubPath(cx - 3.5f, cy - 2.0f);
        arrow.lineTo(cx, cy + 2.0f);
        arrow.lineTo(cx + 3.5f, cy - 2.0f);
        g.setColour(palette.textPrimary);
        g.strokePath(arrow, juce::PathStrokeType(1.5f));
    }

    void positionComboBoxText(juce::ComboBox& box, juce::Label& label) override {
        label.setBounds(6, 1, box.getWidth() - 24, box.getHeight() - 2);
        label.setFont(juce::FontOptions(12.0f));
        label.setColour(juce::Label::textColourId, palette.textPrimary);
    }
};

// Intercepts right-clicks on any registered parameter control and opens FL Studio's
// native VST3 parameter context menu ("Create automation clip", "Link to controller", etc.).
class ParamContextMenuListener : public juce::MouseListener {
public:
    ParamContextMenuListener(juce::AudioProcessorEditor& ed, MathSynthAudioProcessor& proc)
        : editor(ed), processor(proc) {}

    void registerControl(juce::Component& comp, const juce::String& paramId) {
        compToParam[&comp] = paramId;
        comp.addMouseListener(this, true);
    }

    void unregisterAll() {
        for (const auto& kv : compToParam)
            kv.first->removeMouseListener(this);
        compToParam.clear();
    }

    void mouseDown(const juce::MouseEvent& e) override {
        if (!e.mods.isPopupMenu())
            return;

        juce::String paramId;
        for (auto* c = e.eventComponent; c != nullptr; c = c->getParentComponent()) {
            auto it = compToParam.find(c);
            if (it != compToParam.end()) {
                paramId = it->second;
                break;
            }
        }
        if (paramId.isEmpty())
            return;

        auto* param = processor.apvts.getParameter(paramId);
        if (param == nullptr)
            return;

        // First try the host's native VST3 context menu (FL Studio "Create automation clip")
        if (auto* hostCtx = editor.getHostContext()) {
            if (auto menu = hostCtx->getContextMenuForParameter(param)) {
                menu->showNativeMenu(editor.getMouseXYRelative());
                return;
            }
        }

        // Standalone / fallback menu
        juce::PopupMenu fallback;
        fallback.addItem(1, "Reset " + param->getName(32) + " to Default");
        fallback.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea(
            juce::Rectangle<int>(e.getScreenPosition().x, e.getScreenPosition().y, 1, 1)),
            [param](int result) {
                if (result == 1) {
                    param->beginChangeGesture();
                    param->setValueNotifyingHost(param->getDefaultValue());
                    param->endChangeGesture();
                }
            });
    }

private:
    juce::AudioProcessorEditor& editor;
    MathSynthAudioProcessor& processor;
    std::unordered_map<juce::Component*, juce::String> compToParam;
};

class MathGraphComponent : public juce::Component {
public:
    MathGraphComponent(MathSynthAudioProcessor& p) : processor(p) {}

    void setPalette(const ThemePalette& pal) { palette = pal; repaint(); }
    void rebuildCurve();
    void paint(juce::Graphics& g) override;
    void resized() override { rebuildCurve(); }

private:
    MathSynthAudioProcessor& processor;
    ThemePalette palette = ThemePalette::makeDark();
    int cachedBars = 4;
    std::vector<double> curveY;
    double yMin = -4.0;
    double yMax = 5.0;
};

class MouthApertureWidget : public juce::Component {
public:
    void setPalette(const ThemePalette& pal) { palette = pal; repaint(); }
    void setState(double open01, double mix01) {
        if (std::abs(open01 - mouthOpen) > 0.002 || std::abs(mix01 - wetMix) > 0.002) {
            mouthOpen = open01;
            wetMix = mix01;
            repaint();
        }
    }
    void paint(juce::Graphics& g) override;

private:
    ThemePalette palette = ThemePalette::makeDark();
    double mouthOpen = 0.5;
    double wetMix = 0.45;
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
        juce::String paramId;
        bool isMouthSection = false;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    void initSlimSlider(LabeledSlider& ls, const juce::String& name,
                        const juce::String& paramId, bool isMouthSection);

    MathSynthAudioProcessor& processor;
    StudioLookAndFeel studioLaf;
    ThemePalette palette = ThemePalette::makeDark();
    ParamContextMenuListener paramMenu;

    bool darkMode = true;
    bool showEquations = true;
    int lastBarsState = 4;

    // Layout rects for painted section cards
    juce::Rectangle<int> synthCardBounds;
    juce::Rectangle<int> mouthCardBounds;
    juce::Rectangle<int> eqCardBounds;

    // Top bar
    juce::Label titleLabel { {}, "TweenSynth" };
    juce::Label authorLabel { {}, "by Lin.iF" };
    juce::ComboBox presetBox;
    juce::ComboBox loopBarsBox;
    juce::ComboBox triggerModeBox;
    juce::ToggleButton freeRunBtn { "Play" };
    juce::Label bpmMidiLabel;
    juce::TextButton toggleEqBtn { "Equations" };
    juce::TextButton themeBtn { "Light" };

    // Graph canvas
    MathGraphComponent graphCanvas;

    // Collapsible equation editor
    juce::Label eqHintLabel { {}, "EQUATIONS  (y = f(x)  |  Right-click any control for FL Automation Clip)" };
    juce::TextEditor eqEditor;
    juce::TextButton applyEqBtn { "Apply" };
    juce::Label statusLabel;

    // Synth controls
    juce::Label synthSectionLabel { {}, "SYNTHESIS" };
    juce::ComboBox waveformBox;
    juce::ToggleButton muteZeroBtn { "Mute y=0" };
    LabeledSlider driveSlider;
    LabeledSlider pitchScaleSlider;
    LabeledSlider transposeSlider;
    LabeledSlider gainSlider;

    // Mouth Formant ("Wahh-Oughhh") controls
    juce::Label mouthSectionLabel { {}, "MOUTH FORMANT  (OUGH - WAH)" };
    MouthApertureWidget mouthViz;
    LabeledSlider mouthMixSlider;
    LabeledSlider mouthOpenSlider;
    LabeledSlider mouthVowelSlider;
    LabeledSlider mouthResoSlider;
    juce::ComboBox mouthLfoSyncBox;
    LabeledSlider mouthLfoDepthSlider;

    // Parameter attachments
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> loopBarsAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> triggerModeAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> freeRunAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> waveformAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> muteZeroAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> mouthLfoSyncAtt;

    std::vector<LabeledSlider*> allSliders;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MathSynthAudioProcessorEditor)
};
