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

    g.setColour(palette.graphBg);
    g.fillRoundedRectangle(bounds, 6.0f);
    g.setColour(palette.border);
    g.drawRoundedRectangle(bounds.reduced(0.5f), 6.0f, 1.0f);

    auto plot = bounds.reduced(14.0f, 12.0f);
    const double halfBeats = (cachedBars == 8) ? 16.0 : 8.0;
    const double xRange = 2.0 * halfBeats;
    const double yRange = std::max(1.0, yMax - yMin);

    auto mapX = [&](double x) -> float {
        return plot.getX() + static_cast<float>((x + halfBeats) / xRange) * plot.getWidth();
    };
    auto mapY = [&](double y) -> float {
        return plot.getBottom() - static_cast<float>((y - yMin) / yRange) * plot.getHeight();
    };

    // Bar grid lines and subtle bar numbers
    g.setFont(juce::FontOptions(10.0f));
    int barNum = 1;
    for (int b = -static_cast<int>(halfBeats); b <= static_cast<int>(halfBeats); b += 4) {
        float gx = mapX(static_cast<double>(b));
        g.setColour(palette.graphGrid);
        g.drawVerticalLine(static_cast<int>(gx), plot.getY(), plot.getBottom());
        if (b < static_cast<int>(halfBeats)) {
            g.setColour(palette.graphAxis);
            g.drawText("B" + juce::String(barNum++),
                       static_cast<int>(gx) + 4, static_cast<int>(plot.getBottom()) - 13, 26, 12,
                       juce::Justification::centredLeft);
        }
    }

    // X and Y axes
    g.setColour(palette.graphAxis);
    float zeroX = mapX(0.0);
    float zeroY = juce::jlimit(plot.getY(), plot.getBottom(), mapY(0.0));
    g.drawHorizontalLine(static_cast<int>(zeroY), plot.getX(), plot.getRight());
    g.drawVerticalLine(static_cast<int>(zeroX), plot.getY(), plot.getBottom());

    g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
    g.drawText("x", static_cast<int>(plot.getRight() - 14), static_cast<int>(zeroY - 15), 14, 14, juce::Justification::centred);
    g.drawText("y", static_cast<int>(zeroX + 5), static_cast<int>(plot.getY()), 14, 14, juce::Justification::centredLeft);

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

        g.setColour(palette.graphCurve);
        g.strokePath(path, juce::PathStrokeType(1.7f));
    }

    // Live playhead dot
    const bool active = processor.isVoiceActive();
    double curX = processor.getPlayheadX();
    double curY = std::clamp(processor.getPlayheadY(), yMin, yMax);
    float dotX = juce::jlimit(plot.getX(), plot.getRight(), mapX(curX));
    float dotY = juce::jlimit(plot.getY(), plot.getBottom(), mapY(curY));

    auto dotColor = active ? palette.accentSynth : palette.graphAxis;
    g.setColour(dotColor.withAlpha(0.22f));
    g.drawVerticalLine(static_cast<int>(dotX), plot.getY(), plot.getBottom());

    if (active) {
        g.setColour(dotColor.withAlpha(0.28f));
        g.fillEllipse(dotX - 11.0f, dotY - 11.0f, 22.0f, 22.0f);
    }
    g.setColour(dotColor);
    g.fillEllipse(dotX - 4.5f, dotY - 4.5f, 9.0f, 9.0f);

    // Live status badge in top-right of graph
    auto badge = juce::Rectangle<float>(plot.getRight() - 156.0f, plot.getY(), 154.0f, 20.0f);
    g.setColour(palette.cardBg.withAlpha(0.90f));
    g.fillRoundedRectangle(badge, 4.0f);
    g.setColour(palette.border);
    g.drawRoundedRectangle(badge, 4.0f, 1.0f);

    g.setColour(active ? palette.activeLed : palette.graphAxis);
    g.fillEllipse(badge.getX() + 7.0f, badge.getCentreY() - 3.5f, 7.0f, 7.0f);

    int midiNote = processor.getActiveMidiNote();
    juce::String statusTxt;
    if (midiNote >= 0) {
        // Octave 5 = MIDI 60 matches FL Studio's Piano Roll labels (C4 = 48, C5 = 60)
        statusTxt = "MIDI " + juce::MidiMessage::getMidiNoteName(midiNote, true, true, 5);
    } else if (active) {
        statusTxt = "ACTIVE  x=" + juce::String(curX, 1);
    } else {
        statusTxt = "IDLE  (Press MIDI)";
    }

    g.setColour(palette.textPrimary);
    g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
    g.drawFittedText(statusTxt, badge.withTrimmedLeft(18.0f).toNearestInt(), juce::Justification::centredLeft, 1);
}

// ============================================================================

void MouthApertureWidget::paint(juce::Graphics& g) {
    auto b = getLocalBounds().toFloat().reduced(1.0f);
    g.setColour(palette.inputBg);
    g.fillRoundedRectangle(b, 4.0f);
    g.setColour(palette.border);
    g.drawRoundedRectangle(b, 4.0f, 1.0f);

    const float cx = b.getCentreX();
    const float cy = b.getCentreY();
    const float maxRx = std::min(16.0f, b.getWidth() * 0.28f);
    const float maxRy = std::min(7.5f, b.getHeight() * 0.38f);

    // Morph ellipse from narrow "Ough" circle to wide "Wah" oval
    const float rx = maxRx * (0.45f + 0.55f * static_cast<float>(mouthOpen));
    const float ry = maxRy * (0.25f + 0.75f * static_cast<float>(mouthOpen));

    auto col = palette.accentMouth.withAlpha(0.25f + 0.75f * static_cast<float>(wetMix));
    g.setColour(col.withAlpha(0.25f));
    g.fillEllipse(cx - rx, cy - ry, rx * 2.0f, ry * 2.0f);
    g.setColour(col);
    g.drawEllipse(cx - rx, cy - ry, rx * 2.0f, ry * 2.0f, 1.6f);

    g.setColour(palette.textPrimary);
    g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
    g.drawText("OUGH", static_cast<int>(b.getX() + 5), static_cast<int>(b.getY()), 34, static_cast<int>(b.getHeight()),
               juce::Justification::centredLeft);
    g.drawText("WAH", static_cast<int>(b.getRight() - 35), static_cast<int>(b.getY()), 30, static_cast<int>(b.getHeight()),
               juce::Justification::centredRight);
}

// ============================================================================

MathSynthAudioProcessorEditor::MathSynthAudioProcessorEditor(MathSynthAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p), paramMenu(*this, p), graphCanvas(p)
{
    setLookAndFeel(&studioLaf);
    setSize(880, 600);
    setResizable(true, true);
    setResizeLimits(760, 500, 1320, 920);

    // Top bar
    titleLabel.setFont(juce::FontOptions(13.5f, juce::Font::bold));
    titleLabel.setJustificationType(juce::Justification::bottomLeft);
    addAndMakeVisible(titleLabel);

    authorLabel.setFont(juce::FontOptions(9.5f));
    authorLabel.setJustificationType(juce::Justification::topLeft);
    addAndMakeVisible(authorLabel);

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
    paramMenu.registerControl(loopBarsBox, "loopBars");

    triggerModeBox.addItemList({ "MIDI Gate", "MIDI Restart", "Host Sync" }, 1);
    addAndMakeVisible(triggerModeBox);
    triggerModeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        processor.apvts, "triggerMode", triggerModeBox);
    paramMenu.registerControl(triggerModeBox, "triggerMode");

    addAndMakeVisible(freeRunBtn);
    freeRunAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.apvts, "freeRun", freeRunBtn);
    paramMenu.registerControl(freeRunBtn, "freeRun");

    bpmMidiLabel.setJustificationType(juce::Justification::centred);
    bpmMidiLabel.setFont(juce::FontOptions(11.5f, juce::Font::bold));
    addAndMakeVisible(bpmMidiLabel);

    toggleEqBtn.onClick = [this] {
        showEquations = !showEquations;
        eqHintLabel.setVisible(showEquations);
        eqEditor.setVisible(showEquations);
        applyEqBtn.setVisible(showEquations);
        statusLabel.setVisible(showEquations);
        resized();
        repaint();
    };
    addAndMakeVisible(toggleEqBtn);

    themeBtn.onClick = [this] {
        darkMode = !darkMode;
        themeBtn.setButtonText(darkMode ? "Light" : "Dark");
        applyTheme();
    };
    addAndMakeVisible(themeBtn);

    addAndMakeVisible(graphCanvas);

    // Collapsible equation editor
    eqHintLabel.setFont(juce::FontOptions(11.0f, juce::Font::bold));
    eqHintLabel.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(eqHintLabel);

    eqEditor.setMultiLine(true);
    eqEditor.setReturnKeyStartsNewLine(true);
    eqEditor.setScrollbarsShown(true);
    eqEditor.setFont(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), 12.5f, juce::Font::plain));
    eqEditor.setText(processor.getEquationText(), false);
    addAndMakeVisible(eqEditor);

    applyEqBtn.onClick = [this] { applyEquationFromEditor(); };
    addAndMakeVisible(applyEqBtn);

    statusLabel.setText("Equation ready", juce::dontSendNotification);
    statusLabel.setFont(juce::FontOptions(11.5f, juce::Font::bold));
    addAndMakeVisible(statusLabel);

    // Synthesis card controls
    synthSectionLabel.setFont(juce::FontOptions(11.5f, juce::Font::bold));
    addAndMakeVisible(synthSectionLabel);

    waveformBox.addItemList({ "Saw", "Square", "RawFold", "Sine", "SubSaw" }, 1);
    addAndMakeVisible(waveformBox);
    waveformAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        processor.apvts, "waveform", waveformBox);
    paramMenu.registerControl(waveformBox, "waveform");

    addAndMakeVisible(muteZeroBtn);
    muteZeroAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processor.apvts, "muteZero", muteZeroBtn);
    paramMenu.registerControl(muteZeroBtn, "muteZero");

    initSlimSlider(driveSlider,      "Drive",       "drive",      false);
    initSlimSlider(pitchScaleSlider, "Pitch Scale", "pitchScale", false);
    initSlimSlider(transposeSlider,  "Transpose",   "transpose",  false);
    initSlimSlider(gainSlider,       "Gain",        "gain",       false);

    // Mouth Formant card controls
    mouthSectionLabel.setFont(juce::FontOptions(11.5f, juce::Font::bold));
    addAndMakeVisible(mouthSectionLabel);
    addAndMakeVisible(mouthViz);

    initSlimSlider(mouthMixSlider,      "Mix",        "mouthMix",      true);
    initSlimSlider(mouthOpenSlider,     "Mouth Open", "mouthOpen",     true);
    initSlimSlider(mouthVowelSlider,    "Vowel",      "mouthVowel",    true);
    initSlimSlider(mouthResoSlider,     "Resonance",  "mouthReso",     true);
    initSlimSlider(mouthLfoDepthSlider, "LFO Depth",  "mouthLfoDepth", true);

    mouthLfoSyncBox.addItemList({ "LFO: Off", "LFO: 1/8", "LFO: 1/4", "LFO: 1/2", "LFO: 1 Bar", "LFO: 2 Bars", "LFO: 4 Bars" }, 1);
    addAndMakeVisible(mouthLfoSyncBox);
    mouthLfoSyncAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        processor.apvts, "mouthLfoSync", mouthLfoSyncBox);
    paramMenu.registerControl(mouthLfoSyncBox, "mouthLfoSync");

    applyTheme();
    graphCanvas.rebuildCurve();
    startTimerHz(60);
}

MathSynthAudioProcessorEditor::~MathSynthAudioProcessorEditor() {
    stopTimer();
    paramMenu.unregisterAll();
    setLookAndFeel(nullptr);
}

void MathSynthAudioProcessorEditor::initSlimSlider(LabeledSlider& ls, const juce::String& name,
                                                   const juce::String& paramId, bool isMouthSection) {
    ls.paramId = paramId;
    ls.isMouthSection = isMouthSection;

    ls.label.setText(name, juce::dontSendNotification);
    ls.label.setFont(juce::FontOptions(11.5f));
    ls.label.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(ls.label);

    ls.slider.setSliderStyle(juce::Slider::LinearHorizontal);
    ls.slider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 46, 18);
    ls.slider.setPopupMenuEnabled(false); // Let FL Studio's VST3 right-click automation menu handle right-click
    addAndMakeVisible(ls.slider);

    ls.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor.apvts, paramId, ls.slider);

    // Register both label and slider for FL Studio right-click automation menu
    paramMenu.registerControl(ls.slider, paramId);
    paramMenu.registerControl(ls.label, paramId);
    allSliders.push_back(&ls);
}

void MathSynthAudioProcessorEditor::applyTheme() {
    palette = darkMode ? ThemePalette::makeDark() : ThemePalette::makeLight();
    studioLaf.palette = palette;
    graphCanvas.setPalette(palette);
    mouthViz.setPalette(palette);

    // Update LookAndFeel defaults for popups and dynamic child editors
    studioLaf.setColour(juce::ComboBox::backgroundColourId, palette.inputBg);
    studioLaf.setColour(juce::ComboBox::textColourId, palette.textPrimary);
    studioLaf.setColour(juce::ComboBox::outlineColourId, palette.border);
    studioLaf.setColour(juce::ComboBox::arrowColourId, palette.textPrimary);
    studioLaf.setColour(juce::PopupMenu::backgroundColourId, palette.cardBg);
    studioLaf.setColour(juce::PopupMenu::textColourId, palette.textPrimary);
    studioLaf.setColour(juce::PopupMenu::highlightedBackgroundColourId, palette.accentSynth);
    studioLaf.setColour(juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    studioLaf.setColour(juce::TextButton::buttonColourId, palette.inputBg);
    studioLaf.setColour(juce::TextButton::textColourOffId, palette.textPrimary);
    studioLaf.setColour(juce::TextButton::textColourOnId, palette.textPrimary);
    studioLaf.setColour(juce::ToggleButton::textColourId, palette.textPrimary);
    studioLaf.setColour(juce::Slider::textBoxTextColourId, palette.textPrimary);
    studioLaf.setColour(juce::Slider::textBoxBackgroundColourId, palette.inputBg);
    studioLaf.setColour(juce::Slider::textBoxOutlineColourId, palette.border);
    studioLaf.setColour(juce::Label::textColourId, palette.textPrimary);
    studioLaf.setColour(juce::TextEditor::backgroundColourId, palette.inputBg);
    studioLaf.setColour(juce::TextEditor::textColourId, palette.textPrimary);
    studioLaf.setColour(juce::TextEditor::outlineColourId, palette.border);
    studioLaf.setColour(juce::TextEditor::focusedOutlineColourId, palette.accentSynth);
    studioLaf.setColour(juce::CaretComponent::caretColourId, palette.textPrimary);

    // Explicitly apply crisp high-contrast colours to EVERY existing component
    // so switching Dark <-> Light never leaves stale gray text anywhere.
    auto styleCombo = [&](juce::ComboBox& cb) {
        cb.setColour(juce::ComboBox::backgroundColourId, palette.inputBg);
        cb.setColour(juce::ComboBox::textColourId, palette.textPrimary);
        cb.setColour(juce::ComboBox::outlineColourId, palette.border);
        cb.setColour(juce::ComboBox::arrowColourId, palette.textPrimary);
    };

    styleCombo(presetBox);
    styleCombo(loopBarsBox);
    styleCombo(triggerModeBox);
    styleCombo(waveformBox);
    styleCombo(mouthLfoSyncBox);

    titleLabel.setColour(juce::Label::textColourId, palette.textPrimary);
    authorLabel.setColour(juce::Label::textColourId, palette.textSecondary);
    bpmMidiLabel.setColour(juce::Label::textColourId, palette.textPrimary);
    eqHintLabel.setColour(juce::Label::textColourId, palette.textSecondary);
    synthSectionLabel.setColour(juce::Label::textColourId, palette.accentSynth);
    mouthSectionLabel.setColour(juce::Label::textColourId, palette.accentMouth);
    statusLabel.setColour(juce::Label::textColourId, palette.statusOk);

    freeRunBtn.setColour(juce::ToggleButton::textColourId, palette.textPrimary);
    muteZeroBtn.setColour(juce::ToggleButton::textColourId, palette.textPrimary);

    toggleEqBtn.setColour(juce::TextButton::textColourOffId, palette.textPrimary);
    themeBtn.setColour(juce::TextButton::textColourOffId, palette.textPrimary);
    applyEqBtn.setColour(juce::TextButton::textColourOffId, palette.textPrimary);

    eqEditor.setColour(juce::TextEditor::backgroundColourId, palette.inputBg);
    eqEditor.setColour(juce::TextEditor::textColourId, palette.textPrimary);
    eqEditor.setColour(juce::TextEditor::outlineColourId, palette.border);
    eqEditor.setColour(juce::TextEditor::focusedOutlineColourId, palette.accentSynth);
    eqEditor.setColour(juce::CaretComponent::caretColourId, palette.textPrimary);
    eqEditor.applyColourToAllText(palette.textPrimary, true);

    for (auto* ls : allSliders) {
        ls->label.setColour(juce::Label::textColourId, palette.textPrimary);
        ls->slider.setColour(juce::Slider::textBoxTextColourId, palette.textPrimary);
        ls->slider.setColour(juce::Slider::textBoxBackgroundColourId, palette.inputBg);
        ls->slider.setColour(juce::Slider::textBoxOutlineColourId, palette.border);
        ls->slider.setColour(juce::Slider::trackColourId,
                             ls->isMouthSection ? palette.accentMouth : palette.accentSynth);
    }

    sendLookAndFeelChange();
    repaint();
}

void MathSynthAudioProcessorEditor::applyEquationFromEditor() {
    juce::String err;
    if (processor.compileAndSetEquation(eqEditor.getText(), err)) {
        statusLabel.setColour(juce::Label::textColourId, palette.statusOk);
        statusLabel.setText("Compiled OK", juce::dontSendNotification);
        graphCanvas.rebuildCurve();
    } else {
        statusLabel.setColour(juce::Label::textColourId, palette.statusErr);
        statusLabel.setText(err, juce::dontSendNotification);
    }
}

void MathSynthAudioProcessorEditor::syncUiFromProcessor() {
    eqEditor.setText(processor.getEquationText(), false);
    eqEditor.applyColourToAllText(palette.textPrimary, true);
    statusLabel.setColour(juce::Label::textColourId, palette.statusOk);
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
    bpmMidiLabel.setText(juce::String(bpm, 1) + " BPM", juce::dontSendNotification);

    double liveOpen = processor.getLiveMouthOpen();
    double wetMix = static_cast<double>(*processor.apvts.getRawParameterValue("mouthMix"));
    mouthViz.setState(liveOpen, wetMix);

    graphCanvas.repaint();
}

void MathSynthAudioProcessorEditor::paint(juce::Graphics& g) {
    g.fillAll(palette.windowBg);

    auto drawCard = [&](const juce::Rectangle<int>& r) {
        if (r.isEmpty()) return;
        auto rf = r.toFloat();
        g.setColour(palette.cardBg);
        g.fillRoundedRectangle(rf, 6.0f);
        g.setColour(palette.border);
        g.drawRoundedRectangle(rf.reduced(0.5f), 6.0f, 1.0f);
    };

    drawCard(synthCardBounds);
    drawCard(mouthCardBounds);
    if (showEquations)
        drawCard(eqCardBounds);
}

void MathSynthAudioProcessorEditor::resized() {
    auto area = getLocalBounds().reduced(10);

    // Top toolbar (30px)
    auto topBar = area.removeFromTop(30);
    auto brandBlock = topBar.removeFromLeft(96);
    titleLabel.setBounds(brandBlock.removeFromTop(17));
    authorLabel.setBounds(brandBlock);
    topBar.removeFromLeft(4);
    presetBox.setBounds(topBar.removeFromLeft(250));
    topBar.removeFromLeft(6);
    loopBarsBox.setBounds(topBar.removeFromLeft(74));
    topBar.removeFromLeft(6);
    triggerModeBox.setBounds(topBar.removeFromLeft(102));
    topBar.removeFromLeft(6);
    freeRunBtn.setBounds(topBar.removeFromLeft(54));
    topBar.removeFromLeft(4);
    bpmMidiLabel.setBounds(topBar.removeFromLeft(70));

    themeBtn.setBounds(topBar.removeFromRight(58));
    topBar.removeFromRight(6);
    toggleEqBtn.setBounds(topBar.removeFromRight(84));

    area.removeFromTop(8);

    // Bottom cards (184px)
    auto controls = area.removeFromBottom(184);
    area.removeFromBottom(8);

    // Collapsible equation card (136px)
    if (showEquations) {
        eqCardBounds = area.removeFromBottom(136);
        auto innerEq = eqCardBounds.reduced(8);
        eqHintLabel.setBounds(innerEq.removeFromTop(18));
        innerEq.removeFromTop(4);
        auto eqFooter = innerEq.removeFromBottom(24);
        applyEqBtn.setBounds(eqFooter.removeFromRight(76));
        eqFooter.removeFromRight(8);
        statusLabel.setBounds(eqFooter);
        innerEq.removeFromBottom(4);
        eqEditor.setBounds(innerEq);
        area.removeFromBottom(8);
    } else {
        eqCardBounds = {};
    }

    // Center hero math graph
    graphCanvas.setBounds(area);

    // Split bottom controls into Synthesis Card (left) & Mouth Formant Card (right)
    synthCardBounds = controls.removeFromLeft(controls.getWidth() / 2 - 5);
    controls.removeFromLeft(10);
    mouthCardBounds = controls;

    auto leftInner = synthCardBounds.reduced(10, 8);
    auto rightInner = mouthCardBounds.reduced(10, 8);

    auto layoutSliderRow = [](juce::Rectangle<int>& col, LabeledSlider& ls) {
        auto row = col.removeFromTop(24);
        ls.label.setBounds(row.removeFromLeft(84));
        ls.slider.setBounds(row);
        col.removeFromTop(4);
    };

    // Left: Synthesis
    synthSectionLabel.setBounds(leftInner.removeFromTop(18));
    leftInner.removeFromTop(6);
    {
        auto row = leftInner.removeFromTop(24);
        waveformBox.setBounds(row.removeFromLeft(140));
        row.removeFromLeft(12);
        muteZeroBtn.setBounds(row.removeFromLeft(96));
        leftInner.removeFromTop(6);
    }
    layoutSliderRow(leftInner, driveSlider);
    layoutSliderRow(leftInner, pitchScaleSlider);
    layoutSliderRow(leftInner, transposeSlider);
    layoutSliderRow(leftInner, gainSlider);

    // Right: Mouth Formant ("Wahh-Oughhh")
    {
        auto headerRow = rightInner.removeFromTop(22);
        mouthViz.setBounds(headerRow.removeFromRight(120));
        headerRow.removeFromRight(8);
        mouthSectionLabel.setBounds(headerRow);
        rightInner.removeFromTop(4);
    }
    {
        auto row = rightInner.removeFromTop(24);
        mouthLfoSyncBox.setBounds(row.removeFromLeft(118));
        row.removeFromLeft(8);
        mouthLfoDepthSlider.label.setBounds(row.removeFromLeft(68));
        mouthLfoDepthSlider.slider.setBounds(row);
        rightInner.removeFromTop(6);
    }
    layoutSliderRow(rightInner, mouthMixSlider);
    layoutSliderRow(rightInner, mouthOpenSlider);
    layoutSliderRow(rightInner, mouthVowelSlider);
    layoutSliderRow(rightInner, mouthResoSlider);
}
