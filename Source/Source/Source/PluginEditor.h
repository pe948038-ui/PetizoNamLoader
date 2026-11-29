#pragma once
#include "PluginProcessor.h"

class MetalHeadLookAndFeel : public juce::LookAndFeel_V4
{
public:
    MetalHeadLookAndFeel();

    void drawRotarySlider(juce::Graphics&, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider&) override;

    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

    void drawToggleButton(juce::Graphics&, juce::ToggleButton&,
                          bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
};

class LevelMeterBar : public juce::Component
{
public:
    void setLevel(float newLinearPeak) noexcept;
    void paint(juce::Graphics&) override;

private:
    float currentLevel = 0.0f;
    float peakHold     = 0.0f;
    int holdCounter    = 0;
};

class PetizoNamAudioProcessorEditor : public juce::AudioProcessorEditor,
                                      private juce::Timer
{
public:
    explicit PetizoNamAudioProcessorEditor(PetizoNamAudioProcessor&);
    ~PetizoNamAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

private:
    PetizoNamAudioProcessor& audioProcessor;
    MetalHeadLookAndFeel metalLookAndFeel;

    juce::TextButton loadNamBtn   { "CARGAR .NAM" };
    juce::TextButton loadIrBtn    { "CARGAR IR (.WAV)" };
    juce::ToggleButton irActiveBtn{ "CAB IR" };

    juce::Label namTitleLabel, namFileLabel;
    juce::Label irTitleLabel, irFileLabel;

    juce::Slider inputSlider, gateSlider, outputSlider;
    juce::Label inputLabel, gateLabel, outputLabel;

    LevelMeterBar inputMeter;
    LevelMeterBar outputMeter;
    juce::Label inputMeterLabel, outputMeterLabel;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> inputAtt, gateAtt, outputAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> irAtt;
    std::unique_ptr<juce::FileChooser> fileChooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PetizoNamAudioProcessorEditor)
};
