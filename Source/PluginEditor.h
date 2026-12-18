#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class DeherzLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    DeherzLookAndFeel();
    juce::Font font(float height, bool bold = false) const;

    void drawRotarySlider(juce::Graphics&, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider&) override;
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&,
                              bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
    void drawButtonText(juce::Graphics&, juce::TextButton&, bool shouldDrawButtonAsHighlighted,
                        bool shouldDrawButtonAsDown) override;

private:
    juce::Typeface::Ptr notoRegular;
    juce::Typeface::Ptr notoBold;
};

class DeherzSourceSlider final : public juce::Slider
{
protected:
    double snapValue(double attemptedValue, DragMode dragMode) override;
};

class DeherzAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                          private juce::Timer
{
public:
    explicit DeherzAudioProcessorEditor(DeherzAudioProcessor&);
    ~DeherzAudioProcessorEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void updateReferenceEntry();
    void commitReferenceEntry();

    DeherzAudioProcessor& processor;
    DeherzLookAndFeel lookAndFeel;
    juce::Label brandLabel;
    juce::Label versionLabel;
    juce::Label detectHeading;
    juce::Label tuningHeading;
    juce::Label hzUnitLabel;
    juce::TextButton detectButton;
    DeherzSourceSlider referenceSlider;
    juce::TextEditor referenceEntry;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> referenceAttachment;
    juce::String lastResultText;
    bool referenceEntryDirty = false;
    uint32 autodetectStartedMillis = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DeherzAudioProcessorEditor)
};

