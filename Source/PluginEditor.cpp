#include "PluginEditor.h"
#include "Presets.h"
#include <cmath>

void MathGraphComponent::rebuildCurve() {
    auto prog = processor.getCompiledProgramSnapshot();
    const int bars = (*processor.apvts.getRawParameterValue("loopBars") >= 0.5f) ? 8 : 4;
    cachedBars = bars;

    const int numPts = std::max(512, getWidth() * 2);
    curveY.assign(static_cast<size_t>(numPts), 0.0);

    const double halfBeats = (bars == 8) ? 16.0 : 8.0;
    double lo = -3.0, hi = 4.0;

    if (prog && prog->valid) {
        for (int i = 0; i < numPts; ++i) {
            double t = static_cast<double>(i) / static_cast<double>(numPts - 1);
            double x = -halfBeats + t * (2.0 * halfBeats);
            double y = prog->evaluate(x);
            if (!std::isfinite(y)) y = 0.0;
            y = std::clamp(y, -12.0, 12.0);
            curveY[static_cast<size_t>(i)] = y;
            if (std::abs(y) > 1e-6) {
                lo = std::min(lo, y);
                hi = std::max(hi, y);
            }
        }
    }

    const double pad = std::max(0.75, (hi - lo) * 0.14);
    yMin = lo - pad;
    yMax = hi + pad;
    repaint();
}

void MathGraphComponent::paint(juce::Graphics& g) {
    auto bounds = getLocalBounds().toFloat();
    auto bgCol     = darkMode ? juce::Colour(0xff14171c) : juce::Colour(0xfffafafa);
    auto gridCol   = darkMode ? juce::Colour(0xff232832) : juce::Colour(0xffe5e7eb);
    auto axisCol   = darkMode ? juce::Colour(0xff4b5563) : juce::Colour(0xff9ca3af);
    auto curveCol  = darkMode ? juce::Colour(0xffe2e8f0) : juce::Colour(0xff111827);
    auto dotCol    = darkMode ? juce::Colour(0xff38bdf8) : juce::Colour(0xff111827);
    auto haloCol   = darkMode ? juce::Colour(0x4438bdf8) : juce::Colour(0x33111827);
    auto borderCol = darkMode ? juce::Colour(0xff2a303c) : juce::Colour(0xffd1d5db);

    g.setColour(bgCol);
    g.fillRoundedRectangle(bounds, 4.0f);
    g.setColour(borderCol);
    g.drawRoundedRectangle(bounds.reduced(0.5f), 4.0f, 1.0f);

    auto plot = bounds.reduced(12.0f, 10.0f);
    const double halfBeats = (cachedBars == 8) ? 16.0 : 8.0;
    const double xRange = 2.0 * halfBeats;
    const double yRange = std::max(1.0, yMax - yMin);

    auto mapX = [&](double x) -> float {
        return plot.getX() + static_cast<float>((x + halfBeats) / xRange) * plot.getWidth();
    };
    auto mapY = [&](double y) -> float {
        return plot.getBottom() - static_cast<float>((y - yMin) / yRange) * plot.getHeight();
    };

    // Bar grid lines (every 4 beats = 1 bar)
    g.setColour(gridCol);
    for (int b = -static_cast<int>(halfBeats); b <= static_cast<int>(halfBeats); b += 4) {
        float gx = mapX(static_cast<double>(b));
        g.drawVerticalLine(static_cast<int>(gx), plot.getY(), plot.getBottom());
    }

    // X and Y axes
    g.setColour(axisCol);
    float zeroX = mapX(0.0);
    float zeroY = juce::jlimit(plot.getY(), plot.getBottom(), mapY(0.0));
    g.drawHorizontalLine(static_cast<int>(zeroY), plot.getX(), plot.getRight());
    g.drawVerticalLine(static_cast<int>(zeroX), plot.getY(), plot.getBottom());

    // Axis labels
    g.setFont(juce::FontOptions(11.0f));
    g.drawText("x", static_cast<int>(plot.getRight() - 14), static_cast<int>(zeroY - 14), 14, 14, juce::Justification::centred);
    g.drawText("y", static_cast<int>(zeroX + 4), static_cast<int>(plot.getY()), 14, 14, juce::Justification::centredLeft);

    // Plot curve segments (breaking across large discontinuities or rests at y==0)
    if (!curveY.empty()) {
        const size_t n = curveY.size();
        const bool muteZero = (*processor.apvts.getRawParameterValue("muteZero") >= 0.5f);

        juce::Path path;
        bool inStroke = false;
        double prevY = 0.0;

        for (size_t i = 0; i < n; ++i) {
            double y = curveY[i];
            if (muteZero && std::abs(y) < 1e-6) {
                inStroke = false;
                continue;
            }
            double t = static_cast<double>(i) / static_cast<double>(n - 1);
            double x = -halfBeats + t * xRange;
            float px = mapX(x);
            float py = juce::jlimit(plot.getY(), plot.getBottom(), mapY(y));

            if (!inStroke || std::abs(y - prevY) > 1.8) {
                path.startNewSubPath(px, py);
                inStroke = true;
            } else {
                path.lineTo(px, py);
            }
            prevY = y;
        }

        g.setColour(curveCol);
        g.strokePath(path, juce::PathStrokeType(1.5f));
    }

    // Live playhead dot
    double curX = processor.getPlayheadX();
    double curY = std::clamp(processor.getPlayheadY(), yMin, yMax);
    float dotX = juce::jlimit(plot.getX(), plot.getRight(), mapX(curX));
    float dotY = juce::jlimit(plot.getY(), plot.getBottom(), mapY(curY));

    // Subtle vertical playhead guide
    g.setColour(haloCol);
    g.drawVerticalLine(static_cast<int>(dotX), plot.getY(), plot.getBottom());

    // Glowing playhead marker (matching the Sound Factory video)
    g.setColour(haloCol);
    g.fillEllipse(dotX - 10.0f, dotY - 10.0f, 20.0f, 20.0f);
    g.setColour(dotCol);
    g.fillEllipse(dotX - 4.5f, dotY - 4.5f, 9.0f, 9.0f);
}

// ============================================================================

MathSynthAudioProcessorEditor::MathSynthAudioProcessorEditor(MathSynthAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p), graphCanvas(p)
{
    setLookAndFeel(&slimLaf);
    setSize(820, 560);
    setResizable(true, true);
    setResizeLimits(700, 460, 1280, 900);

    // Populate factory presets
    const auto& presets = mathsynth::getFactoryPresets();
    for (int i = 0; i < static_cast<int>(presets.size()); ++i) {
        presetBox.addItem(presets[static_cast<size_t>(i)].name, i + 1);
    }
    presetBox.setSelectedId(processor.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this] {
        int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0) {
            processor.loadFactoryPreset(idx);
            syncUiFromProcessor();
        }
    };
    addAndMakeVisible(presetBox);

    loopBarsBox.addItemList({ "4 Bars", "8 Bars" }, 1);
    addAndMakeVisible(loopBarsBox);
    loopBarsAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        processor.apvts, "loopBars", loopBarsBox);

    addAndMakeVisible(freeRunBtn);
    freeRunAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.apvts, "freeRun", freeRunBtn);

    bpmLabel.setJustificationType(juce::Justification::centred);
    bpmLabel.setFont(juce::FontOptions(12.0f));
    addAndMakeVisible(bpmLabel);

    toggleEqBtn.onClick = [this] {
        showEquations = !showEquations;
        eqEditor.setVisible(showEquations);
        applyEqBtn.setVisible(showEquations);
        statusLabel.setVisible(showEquations);
        resized();
    };
    addAndMakeVisible(toggleEqBtn);

    themeBtn.onClick = [this] {
        darkMode = !darkMode;
        themeBtn.setButtonText(darkMode ? "Light" : "Dark");
        applyTheme();
    };
    addAndMakeVisible(themeBtn);

    addAndMakeVisible(graphCanvas);

    // Equation editor
    eqEditor.setMultiLine(true);
    eqEditor.setReturnKeyStartsNewLine(true);
    eqEditor.setScrollbarsShown(true);
    eqEditor.setFont(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), 12.5f, juce::Font::plain));
    eqEditor.setText(processor.getEquationText(), false);
    addAndMakeVisible(eqEditor);

    applyEqBtn.onClick = [this] { applyEquationFromEditor(); };
    addAndMakeVisible(applyEqBtn);

    statusLabel.setText("Equation ready", juce::dontSendNotification);
    statusLabel.setFont(juce::FontOptions(11.5f));
    addAndMakeVisible(statusLabel);

    // Synth section
    synthSectionLabel.setFont(juce::FontOptions(11.0f, juce::Font::bold));
    addAndMakeVisible(synthSectionLabel);

    waveformBox.addItemList({ "Saw", "Square", "RawFold", "Sine", "SubSaw" }, 1);
    addAndMakeVisible(waveformBox);
    waveformAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        processor.apvts, "waveform", waveformBox);

    addAndMakeVisible(muteZeroBtn);
    muteZeroAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.apvts, "muteZero", muteZeroBtn);

    initSlimSlider(driveSlider,      "Drive",       "drive");
    initSlimSlider(pitchScaleSlider, "Pitch Scale", "pitchScale");
    initSlimSlider(transposeSlider,  "Transpose",   "transpose");
    initSlimSlider(gainSlider,       "Gain",        "gain");

    // Mouth Formant section
    mouthSectionLabel.setFont(juce::FontOptions(11.0f, juce::Font::bold));
    addAndMakeVisible(mouthSectionLabel);

    initSlimSlider(mouthMixSlider,      "Mix",        "mouthMix");
    initSlimSlider(mouthOpenSlider,     "Mouth Open", "mouthOpen");
    initSlimSlider(mouthVowelSlider,    "Vowel",      "mouthVowel");
    initSlimSlider(mouthResoSlider,     "Resonance",  "mouthReso");
    initSlimSlider(mouthLfoDepthSlider, "LFO Depth",  "mouthLfoDepth");

    mouthLfoSyncBox.addItemList({ "LFO: Off", "LFO: 1/8", "LFO: 1/4", "LFO: 1/2", "LFO: 1 Bar", "LFO: 2 Bars", "LFO: 4 Bars" }, 1);
    addAndMakeVisible(mouthLfoSyncBox);
    mouthLfoSyncAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        processor.apvts, "mouthLfoSync", mouthLfoSyncBox);

    applyTheme();
    graphCanvas.rebuildCurve();
    startTimerHz(60);
}

MathSynthAudioProcessorEditor::~MathSynthAudioProcessorEditor() {
    stopTimer();
    setLookAndFeel(nullptr);
}

void MathSynthAudioProcessorEditor::initSlimSlider(LabeledSlider& ls, const juce::String& name, const juce::String& paramId) {
    ls.label.setText(name, juce::dontSendNotification);
    ls.label.setFont(juce::FontOptions(11.0f));
    ls.label.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(ls.label);

    ls.slider.setSliderStyle(juce::Slider::LinearHorizontal);
    ls.slider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 44, 18);
    addAndMakeVisible(ls.slider);

    ls.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor.apvts, paramId, ls.slider);
}

void MathSynthAudioProcessorEditor::applyTheme() {
    slimLaf.darkMode = darkMode;
    graphCanvas.setDarkMode(darkMode);

    auto bg     = darkMode ? juce::Colour(0xff1b1f26) : juce::Colour(0xfff1f5f9);
    auto panel  = darkMode ? juce::Colour(0xff14171c) : juce::Colour(0xffffffff);
    auto fg     = darkMode ? juce::Colour(0xffe2e8f0) : juce::Colour(0xff0f172a);
    auto muted  = darkMode ? juce::Colour(0xff94a3b8) : juce::Colour(0xff475569);
    auto border = darkMode ? juce::Colour(0xff2e3440) : juce::Colour(0xffcbd5e1);

    slimLaf.setColour(juce::ComboBox::backgroundColourId, panel);
    slimLaf.setColour(juce::ComboBox::textColourId, fg);
    slimLaf.setColour(juce::ComboBox::outlineColourId, border);
    slimLaf.setColour(juce::PopupMenu::backgroundColourId, panel);
    slimLaf.setColour(juce::PopupMenu::textColourId, fg);
    slimLaf.setColour(juce::TextButton::buttonColourId, panel);
    slimLaf.setColour(juce::TextButton::textColourOffId, fg);
    slimLaf.setColour(juce::ToggleButton::textColourId, fg);
    slimLaf.setColour(juce::ToggleButton::tickColourId, darkMode ? juce::Colour(0xff38bdf8) : juce::Colour(0xff1d4ed8));
    slimLaf.setColour(juce::Slider::textBoxTextColourId, muted);
    slimLaf.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    slimLaf.setColour(juce::Label::textColourId, fg);

    eqEditor.setColour(juce::TextEditor::backgroundColourId, panel);
    eqEditor.setColour(juce::TextEditor::textColourId, fg);
    eqEditor.setColour(juce::TextEditor::outlineColourId, border);
    eqEditor.applyColourToAllText(fg);

    synthSectionLabel.setColour(juce::Label::textColourId, muted);
    mouthSectionLabel.setColour(juce::Label::textColourId, muted);
    bpmLabel.setColour(juce::Label::textColourId, muted);
    statusLabel.setColour(juce::Label::textColourId, muted);

    juce::ignoreUnused(bg);
    repaint();
}

void MathSynthAudioProcessorEditor::applyEquationFromEditor() {
    juce::String err;
    if (processor.compileAndSetEquation(eqEditor.getText(), err)) {
        statusLabel.setColour(juce::Label::textColourId, darkMode ? juce::Colour(0xff4ade80) : juce::Colour(0xff15803d));
        statusLabel.setText("Compiled OK", juce::dontSendNotification);
        graphCanvas.rebuildCurve();
    } else {
        statusLabel.setColour(juce::Label::textColourId, juce::Colour(0xfff87171));
        statusLabel.setText(err, juce::dontSendNotification);
    }
}

void MathSynthAudioProcessorEditor::syncUiFromProcessor() {
    eqEditor.setText(processor.getEquationText(), false);
    statusLabel.setColour(juce::Label::textColourId, darkMode ? juce::Colour(0xff4ade80) : juce::Colour(0xff15803d));
    statusLabel.setText("Preset loaded", juce::dontSendNotification);
    graphCanvas.rebuildCurve();
}

void MathSynthAudioProcessorEditor::timerCallback() {
    const int bars = (*processor.apvts.getRawParameterValue("loopBars") >= 0.5f) ? 8 : 4;
    if (bars != lastBarsState) {
        lastBarsState = bars;
        graphCanvas.rebuildCurve();
    }

    double bpm = processor.getCurrentBpm();
    bpmLabel.setText(juce::String(bpm, 1) + " BPM", juce::dontSendNotification);
    graphCanvas.repaint();
}

void MathSynthAudioProcessorEditor::paint(juce::Graphics& g) {
    auto bg = darkMode ? juce::Colour(0xff1b1f26) : juce::Colour(0xfff1f5f9);
    g.fillAll(bg);
}

void MathSynthAudioProcessorEditor::resized() {
    auto area = getLocalBounds().reduced(10);

    // Top bar (30px)
    auto topBar = area.removeFromTop(28);
    presetBox.setBounds(topBar.removeFromLeft(290));
    topBar.removeFromLeft(6);
    loopBarsBox.setBounds(topBar.removeFromLeft(80));
    topBar.removeFromLeft(6);
    freeRunBtn.setBounds(topBar.removeFromLeft(58));
    topBar.removeFromLeft(4);
    bpmLabel.setBounds(topBar.removeFromLeft(74));

    themeBtn.setBounds(topBar.removeFromRight(58));
    topBar.removeFromRight(6);
    toggleEqBtn.setBounds(topBar.removeFromRight(84));

    area.removeFromTop(8);

    // Bottom control strip (168px)
    auto controls = area.removeFromBottom(164);
    area.removeFromBottom(8);

    // Optional collapsible equation panel (118px)
    if (showEquations) {
        auto eqArea = area.removeFromBottom(120);
        auto eqFooter = eqArea.removeFromBottom(24);
        applyEqBtn.setBounds(eqFooter.removeFromRight(72));
        eqFooter.removeFromRight(8);
        statusLabel.setBounds(eqFooter);
        eqArea.removeFromBottom(4);
        eqEditor.setBounds(eqArea);
        area.removeFromBottom(8);
    }

    // Remaining center space goes to the live math graph
    graphCanvas.setBounds(area);

    // Lay out Synth (left half) and Mouth Formant (right half)
    auto leftCol = controls.removeFromLeft(controls.getWidth() / 2 - 6);
    controls.removeFromLeft(12);
    auto rightCol = controls;

    auto layoutSliderRow = [](juce::Rectangle<int>& col, LabeledSlider& ls) {
        auto row = col.removeFromTop(24);
        ls.label.setBounds(row.removeFromLeft(82));
        ls.slider.setBounds(row);
        col.removeFromTop(3);
    };

    synthSectionLabel.setBounds(leftCol.removeFromTop(18));
    leftCol.removeFromTop(4);
    {
        auto row = leftCol.removeFromTop(24);
        waveformBox.setBounds(row.removeFromLeft(140));
        row.removeFromLeft(10);
        muteZeroBtn.setBounds(row.removeFromLeft(100));
        leftCol.removeFromTop(4);
    }
    layoutSliderRow(leftCol, driveSlider);
    layoutSliderRow(leftCol, pitchScaleSlider);
    layoutSliderRow(leftCol, transposeSlider);
    layoutSliderRow(leftCol, gainSlider);

    mouthSectionLabel.setBounds(rightCol.removeFromTop(18));
    rightCol.removeFromTop(4);
    {
        auto row = rightCol.removeFromTop(24);
        mouthLfoSyncBox.setBounds(row.removeFromLeft(130));
        row.removeFromLeft(8);
        mouthLfoDepthSlider.label.setBounds(row.removeFromLeft(68));
        mouthLfoDepthSlider.slider.setBounds(row);
        rightCol.removeFromTop(4);
    }
    layoutSliderRow(rightCol, mouthMixSlider);
    layoutSliderRow(rightCol, mouthOpenSlider);
    layoutSliderRow(rightCol, mouthVowelSlider);
    layoutSliderRow(rightCol, mouthResoSlider);
}
