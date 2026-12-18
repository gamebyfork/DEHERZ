#include "PluginEditor.h"
#include <BinaryData.h>

#include <cmath>

namespace
{
const juce::Colour background{ 0xff4b635d };
const juce::Colour controlFace{ 0xff809992 };
const juce::Colour controlLight{ 0xffb3c5bf };
const juce::Colour controlDark{ 0xff344f49 };
const juce::Colour trackColour{ 0xffb2c5bd };
const juce::Colour textMain{ 0xfff4f4f4 };
const juce::Colour textMuted{ 0xffe1e9e5 };
const juce::Colour accent{ 0xffd3e9b5 };
}

DeherzLookAndFeel::DeherzLookAndFeel()
{
    notoRegular = juce::Typeface::createSystemTypefaceFor(
        BinaryData::NotoSansVF_ttf, static_cast<size_t>(BinaryData::NotoSansVF_ttfSize));

    if (notoRegular != nullptr)
    {
        const std::array<juce::FontVariableSetting, 1> boldWeight{
            juce::FontVariableSetting{ juce::FontFeatureTag("wght"), 700.0f }
        };
        notoBold = notoRegular->cloneWithVariableSettings(boldWeight);
    }

    setColour(juce::Slider::rotarySliderFillColourId, accent);
    setColour(juce::Slider::rotarySliderOutlineColourId, trackColour);
    setColour(juce::TextButton::textColourOffId, textMain);
    setColour(juce::TextButton::textColourOnId, textMain);
}

juce::Font DeherzLookAndFeel::font(float height, bool bold) const
{
    const auto face = (bold && notoBold != nullptr) ? notoBold : notoRegular;
    return face != nullptr
        ? juce::Font(juce::FontOptions(face).withHeight(height))
        : juce::Font(juce::FontOptions(height, bold ? juce::Font::bold : juce::Font::plain));
}

double DeherzSourceSlider::snapValue(double attemptedValue, DragMode dragMode)
{
    if (dragMode == notDragging)
        return attemptedValue;

    const auto modifiers = juce::ModifierKeys::getCurrentModifiers();
    const double step = modifiers.isCtrlDown() ? 0.1 : (modifiers.isShiftDown() ? 1.0 : 5.0);
    return std::round(attemptedValue / step) * step;
}

void DeherzLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                          float sliderPos, float startAngle, float endAngle,
                                          juce::Slider&)
{
    const float size = static_cast<float>(juce::jmin(width, height));
    const float cx = x + width * 0.5f;
    const float cy = y + height * 0.5f;
    const float tickOuterRadius = size * 0.5f - 18.0f;
    const float dialRadius = tickOuterRadius - 12.0f;
    const float trackRadius = dialRadius - 9.0f;
    const float angle = startAngle + sliderPos * (endAngle - startAngle);

    for (int tick = 0; tick <= 16; ++tick)
    {
        const float proportion = static_cast<float>(tick) / 16.0f;
        const float tickAngle = startAngle + proportion * (endAngle - startAngle);
        const bool major = (tick % 2) == 0;
        const float innerRadius = tickOuterRadius - (major ? 12.0f : 7.0f);
        // JUCE's rotary angle is measured clockwise from 12 o'clock.
        // Match that convention so marks sit under the rotary pointer.
        const float sx = cx + std::sin(tickAngle) * innerRadius;
        const float sy = cy - std::cos(tickAngle) * innerRadius;
        const float ex = cx + std::sin(tickAngle) * tickOuterRadius;
        const float ey = cy - std::cos(tickAngle) * tickOuterRadius;
        g.setColour(major ? textMain.withAlpha(0.94f) : textMuted.withAlpha(0.78f));
        g.drawLine(sx, sy, ex, ey, major ? 2.2f : 1.4f);

        if (major)
        {
            const auto labelRadius = tickOuterRadius + 5.0f;
            const float labelX = cx + std::sin(tickAngle) * labelRadius;
            const float labelY = cy - std::cos(tickAngle) * labelRadius;
            const int value = 400 + tick * 5;
            g.setFont(font(9.5f));
            g.setColour(textMuted);
            g.drawText(juce::String(value), juce::Rectangle<int>(
                juce::roundToInt(labelX - 13.0f), juce::roundToInt(labelY - 7.0f), 26, 14),
                juce::Justification::centred, false);
        }
    }

    g.setColour(juce::Colour(0x350f2520));
    g.fillEllipse(cx - dialRadius, cy - dialRadius + 5.0f,
                  dialRadius * 2.0f, dialRadius * 2.0f);
    g.setColour(controlLight);
    g.drawEllipse(cx - dialRadius, cy - dialRadius,
                  dialRadius * 2.0f, dialRadius * 2.0f, 1.4f);
    g.setColour(controlFace);
    g.fillEllipse(cx - dialRadius + 1.5f, cy - dialRadius + 1.5f,
                  dialRadius * 2.0f - 3.0f, dialRadius * 2.0f - 3.0f);
    g.setColour(controlDark.withAlpha(0.45f));
    g.drawEllipse(cx - dialRadius + 5.0f, cy - dialRadius + 5.0f,
                  dialRadius * 2.0f - 10.0f, dialRadius * 2.0f - 10.0f, 1.0f);

    juce::Path track;
    track.addCentredArc(cx, cy, trackRadius, trackRadius, 0.0f, startAngle, endAngle, true);
    g.setColour(controlDark.withAlpha(0.38f));
    g.strokePath(track, juce::PathStrokeType(4.0f, juce::PathStrokeType::curved,
                                             juce::PathStrokeType::rounded));

    juce::Path valueArc;
    valueArc.addCentredArc(cx, cy, trackRadius, trackRadius, 0.0f, startAngle, angle, true);
    g.setColour(accent);
    g.strokePath(valueArc, juce::PathStrokeType(4.0f, juce::PathStrokeType::curved,
                                                juce::PathStrokeType::rounded));

    juce::Path pointer;
    pointer.addRoundedRectangle(-1.8f, -dialRadius + 17.0f, 3.6f, dialRadius * 0.58f,
                                1.8f, 1.8f);
    g.setColour(textMain);
    g.fillPath(pointer, juce::AffineTransform::rotation(angle).translated(cx, cy));
    g.setColour(accent);
    g.fillEllipse(cx - 3.5f, cy - 3.5f, 7.0f, 7.0f);
}

void DeherzLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button,
                                              const juce::Colour&, bool highlighted, bool down)
{
    auto bounds = button.getLocalBounds().toFloat().reduced(9.0f);
    const float diameter = juce::jmin(bounds.getWidth(), bounds.getHeight());
    bounds = bounds.withSizeKeepingCentre(diameter, diameter);
    const bool pressed = down || button.getToggleState();

    g.setColour(juce::Colour(0x470f2823));
    g.fillEllipse(bounds.translated(0.0f, pressed ? 3.0f : 6.0f));

    const auto top = pressed ? controlFace.darker(0.06f) : controlLight;
    const auto bottom = pressed ? controlDark.brighter(0.30f) : controlFace.darker(0.03f);
    g.setGradientFill(juce::ColourGradient(top, bounds.getCentreX(), bounds.getY(),
                                           bottom, bounds.getCentreX(), bounds.getBottom(), false));
    g.fillEllipse(bounds);
    g.setColour(controlLight.withAlpha(highlighted ? 0.9f : 0.66f));
    g.drawEllipse(bounds.reduced(1.0f), 1.5f);
    g.setColour(controlDark.withAlpha(0.45f));
    g.drawEllipse(bounds.reduced(4.0f), 1.0f);
}

void DeherzLookAndFeel::drawButtonText(juce::Graphics& g, juce::TextButton& button,
                                        bool, bool)
{
    g.setColour(textMain);
    g.setFont(font(13.0f, true));
    g.drawFittedText(button.getButtonText(), button.getLocalBounds().reduced(19, 20),
                     juce::Justification::centred, 2);
}

DeherzAudioProcessorEditor::DeherzAudioProcessorEditor(DeherzAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setLookAndFeel(&lookAndFeel);
    setSize(640, 370);
    setResizable(false, false);

    const auto configureLabel = [this](juce::Label& label, const juce::String& value,
                                       float size, bool bold, juce::Colour colour)
    {
        label.setText(value, juce::dontSendNotification);
        label.setFont(lookAndFeel.font(size, bold));
        label.setColour(juce::Label::textColourId, colour);
        label.setJustificationType(juce::Justification::centred);
        label.setInterceptsMouseClicks(false, false);
        addAndMakeVisible(label);
    };

    configureLabel(brandLabel, "DEHERZ", 22.0f, true, textMain);
    brandLabel.setJustificationType(juce::Justification::centredLeft);
    configureLabel(versionLabel, "v" + juce::String(JucePlugin_VersionString) + "  by fork",
                   12.0f, false, textMuted);
    versionLabel.setJustificationType(juce::Justification::centredRight);
    configureLabel(detectHeading, "AUTODETECT", 13.0f, false, textMain);
    configureLabel(tuningHeading, "SOURCE A REFERENCE", 13.0f, false, textMain);
    configureLabel(hzUnitLabel, "Hz", 14.0f, false, textMain);

    detectButton.setButtonText("DETECT");
    detectButton.setClickingTogglesState(false);
    detectButton.setLookAndFeel(&lookAndFeel);
    detectButton.onClick = [this]
    {
        if (processor.getDetectionState() == DeherzAudioProcessor::DetectionState::listening)
        {
            processor.cancelAutodetect();
            lastResultText.clear();
            detectButton.setButtonText("DETECT");
        }
        else
        {
            lastResultText.clear();
            autodetectStartedMillis = juce::Time::getMillisecondCounter();
            processor.startAutodetect();
            detectButton.setButtonText("LISTENING...\n0 s");
        }
    };
    addAndMakeVisible(detectButton);

    referenceSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    referenceSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    referenceSlider.setRotaryParameters(juce::MathConstants<float>::pi * 1.25f,
                                        juce::MathConstants<float>::pi * 2.75f, true);
    referenceSlider.setLookAndFeel(&lookAndFeel);
    referenceSlider.setDoubleClickReturnValue(true, 440.0);
    addAndMakeVisible(referenceSlider);
    referenceAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        processor.parameters, DeherzAudioProcessor::referenceParameterId, referenceSlider);
    referenceSlider.onValueChange = [this] { updateReferenceEntry(); };

    referenceEntry.setJustification(juce::Justification::centred);
    referenceEntry.setInputRestrictions(5, "0123456789.,");
    referenceEntry.setSelectAllWhenFocused(true);
    referenceEntry.setIndents(8, 3);
    referenceEntry.setFont(lookAndFeel.font(14.0f));
    referenceEntry.setColour(juce::TextEditor::textColourId, textMain);
    referenceEntry.setColour(juce::TextEditor::backgroundColourId, controlFace.darker(0.12f));
    referenceEntry.setColour(juce::TextEditor::outlineColourId, controlDark.withAlpha(0.45f));
    referenceEntry.setColour(juce::TextEditor::focusedOutlineColourId, accent);
    referenceEntry.onTextChange = [this] { referenceEntryDirty = true; };
    referenceEntry.onReturnKey = [this] { commitReferenceEntry(); };
    referenceEntry.onFocusLost = [this] { commitReferenceEntry(); };
    addAndMakeVisible(referenceEntry);
    updateReferenceEntry();
    startTimerHz(30);
}

DeherzAudioProcessorEditor::~DeherzAudioProcessorEditor()
{
    stopTimer();
    referenceSlider.setLookAndFeel(nullptr);
    detectButton.setLookAndFeel(nullptr);
    setLookAndFeel(nullptr);
}

void DeherzAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(background);
    g.setGradientFill(juce::ColourGradient(background.brighter(0.07f), 0.0f, 0.0f,
                                           background.darker(0.04f), 0.0f, static_cast<float>(getHeight()), false));
    g.fillAll();
}

void DeherzAudioProcessorEditor::resized()
{
    brandLabel.setBounds(24, 11, 210, 34);
    versionLabel.setBounds(getWidth() - 195, 13, 171, 30);
    detectHeading.setBounds(62, 57, 218, 24);
    tuningHeading.setBounds(355, 57, 230, 24);
    detectButton.setBounds(98, 97, 150, 150);
    // The rotary face is 132 px across, matching the Autodetect button's face.
    // The surrounding 192 px area leaves room for tick marks and their labels.
    referenceSlider.setBounds(374, 76, 192, 192);
    referenceEntry.setBounds(420, 266, 100, 30);
    hzUnitLabel.setBounds(522, 266, 36, 30);
}

void DeherzAudioProcessorEditor::timerCallback()
{
    const auto state = processor.getDetectionState();
    if (state == DeherzAudioProcessor::DetectionState::resultReady)
    {
        const float detected = processor.getDetectedReference();
        if (auto* parameter = processor.parameters.getParameter(DeherzAudioProcessor::referenceParameterId))
            parameter->setValueNotifyingHost(parameter->convertTo0to1(detected));
        lastResultText = "FOUND\n" + juce::String(detected, 1) + " Hz";
        detectButton.setButtonText(lastResultText);
        processor.consumeDetectionResult();
    }
    else if (state == DeherzAudioProcessor::DetectionState::noPitch)
    {
        lastResultText = "NO STABLE\nTUNING";
        detectButton.setButtonText(lastResultText);
        processor.cancelAutodetect();
    }
    else if (state == DeherzAudioProcessor::DetectionState::listening)
    {
        const auto wallElapsed = static_cast<uint32>(juce::Time::getMillisecondCounter() - autodetectStartedMillis);
        if (wallElapsed >= 30000)
        {
            processor.cancelAutodetect();
            lastResultText = "NO STABLE\nTUNING";
            detectButton.setButtonText(lastResultText);
        }
        else
        {
            const int seconds = static_cast<int>(std::ceil(processor.getDetectionElapsedSeconds()));
            detectButton.setButtonText("LISTENING...\n" + juce::String(seconds) + " s");
        }
    }
    else if (lastResultText.isNotEmpty())
    {
        detectButton.setButtonText(lastResultText);
    }

    updateReferenceEntry();
}

void DeherzAudioProcessorEditor::updateReferenceEntry()
{
    if (referenceEntryDirty)
        return;
    referenceEntry.setText(juce::String(referenceSlider.getValue(), 1), juce::dontSendNotification);
}

void DeherzAudioProcessorEditor::commitReferenceEntry()
{
    auto valueText = referenceEntry.getText().trim().replaceCharacter(',', '.');
    if (valueText.isEmpty() || !valueText.containsAnyOf("0123456789"))
    {
        referenceEntry.setText(juce::String(referenceSlider.getValue(), 1), juce::dontSendNotification);
        referenceEntryDirty = false;
        return;
    }

    const double value = valueText.getDoubleValue();
    if (value < 400.0 || value > 480.0)
    {
        referenceEntry.setText(juce::String(referenceSlider.getValue(), 1), juce::dontSendNotification);
        referenceEntryDirty = false;
        return;
    }

    if (auto* parameter = processor.parameters.getParameter(DeherzAudioProcessor::referenceParameterId))
        parameter->setValueNotifyingHost(parameter->convertTo0to1(static_cast<float>(value)));
    referenceSlider.setValue(value, juce::sendNotificationSync);
    referenceEntry.setText(juce::String(referenceSlider.getValue(), 1), juce::dontSendNotification);
    referenceEntryDirty = false;
}

