#include "PluginEditor.h"
#include <cmath>

//==============================================================================
// MetalHeadLookAndFeel
//==============================================================================
MetalHeadLookAndFeel::MetalHeadLookAndFeel()
{
    setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffe5e7eb));
    setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff111215));
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0xff3f2424));
    setColour(juce::Label::textColourId, juce::Colour(0xffd1d5db));
}

void MetalHeadLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                            float sliderPosProportional, float rotaryStartAngle,
                                            float rotaryEndAngle, juce::Slider&)
{
    const float radius = juce::jmin(width / 2.0f, height / 2.0f) - 10.0f;
    if (radius <= 4.0f)
        return;

    const float centreX = x + width * 0.5f;
    const float centreY = y + height * 0.5f;
    const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    juce::Path bgArc;
    bgArc.addCentredArc(centreX, centreY, radius + 5.0f, radius + 5.0f, 0.0f,
                        rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(juce::Colour(0xff27272a));
    g.strokePath(bgArc, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path activeArc;
    activeArc.addCentredArc(centreX, centreY, radius + 5.0f, radius + 5.0f, 0.0f,
                           rotaryStartAngle, angle, true);
    g.setColour(juce::Colour(0xffdc2626));
    g.strokePath(activeArc, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    g.setColour(juce::Colour(0xaa000000));
    g.fillEllipse(centreX - radius + 1.0f, centreY - radius + 3.0f, radius * 2.0f, radius * 2.0f);

    juce::ColourGradient knobGrad(juce::Colour(0xff3a3d42), centreX - radius * 0.4f, centreY - radius * 0.4f,
                                  juce::Colour(0xff121316), centreX + radius * 0.5f, centreY + radius * 0.5f, false);
    g.setGradientFill(knobGrad);
    g.fillEllipse(centreX - radius, centreY - radius, radius * 2.0f, radius * 2.0f);

    const int numRidges = 24;
    g.setColour(juce::Colour(0xff52525b));
    for (int i = 0; i < numRidges; ++i)
    {
        const float a = (juce::MathConstants<float>::twoPi * i) / numRidges;
        const float rOuter = radius;
        const float rInner = radius - 3.5f;
        g.drawLine(centreX + std::cos(a) * rInner, centreY + std::sin(a) * rInner,
                   centreX + std::cos(a) * rOuter, centreY + std::sin(a) * rOuter, 1.2f);
    }

    const float innerR = radius * 0.72f;
    g.setColour(juce::Colour(0xff1c1d21));
    g.fillEllipse(centreX - innerR, centreY - innerR, innerR * 2.0f, innerR * 2.0f);
    g.setColour(juce::Colour(0xff3f3f46));
    g.drawEllipse(centreX - innerR, centreY - innerR, innerR * 2.0f, innerR * 2.0f, 1.0f);

    juce::Path pointer;
    const float pointerLen = radius * 0.78f;
    const float pointerThick = 3.2f;
    pointer.addRectangle(-pointerThick * 0.5f, -pointerLen, pointerThick, pointerLen - 4.0f);
    pointer.applyTransform(juce::AffineTransform::rotation(angle).translated(centreX, centreY));
    g.setColour(juce::Colour(0xfff87171));
    g.fillPath(pointer);
}

void MetalHeadLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button,
                                              const juce::Colour&, bool shouldDrawButtonAsHighlighted,
                                              bool shouldDrawButtonAsDown)
{
    auto bounds = button.getLocalBounds().toFloat().reduced(1.0f);
    juce::Colour base = shouldDrawButtonAsDown ? juce::Colour(0xff7f1d1d)
                      : shouldDrawButtonAsHighlighted ? juce::Colour(0xff2c2f36)
                      : juce::Colour(0xff1d1f24);

    g.setColour(base);
    g.fillRoundedRectangle(bounds, 4.0f);

    g.setColour(shouldDrawButtonAsHighlighted ? juce::Colour(0xffef4444) : juce::Colour(0xff454852));
    g.drawRoundedRectangle(bounds, 4.0f, 1.2f);
}

void MetalHeadLookAndFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                                            bool shouldDrawButtonAsHighlighted, bool)
{
    auto bounds = button.getLocalBounds().toFloat().reduced(1.0f);
    const bool isOn = button.getToggleState();

    g.setColour(isOn ? juce::Colour(0xff450a0a) : juce::Colour(0xff18191c));
    g.fillRoundedRectangle(bounds, 4.0f);

    g.setColour(isOn ? juce::Colour(0xffef4444)
                     : (shouldDrawButtonAsHighlighted ? juce::Colour(0xff71717a) : juce::Colour(0xff3f3f46)));
    g.drawRoundedRectangle(bounds, 4.0f, 1.3f);

    const float ledSize = 9.0f;
    const float ledX = bounds.getX() + 10.0f;
    const float ledY = bounds.getCentreY() - ledSize * 0.5f;

    g.setColour(isOn ? juce::Colour(0xffff2a2a) : juce::Colour(0xff3f1d1d));
    g.fillEllipse(ledX, ledY, ledSize, ledSize);

    if (isOn)
    {
        g.setColour(juce::Colour(0x55ff2a2a));
        g.fillEllipse(ledX - 3.0f, ledY - 3.0f, ledSize + 6.0f, ledSize + 6.0f);
    }

    g.setColour(isOn ? juce::Colours::white : juce::Colour(0xff9ca3af));
    g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
    g.drawText(button.getButtonText(),
               static_cast<int>(ledX + ledSize + 8.0f), 0,
               static_cast<int>(bounds.getWidth() - (ledX + ledSize + 12.0f)),
               static_cast<int>(bounds.getHeight()),
               juce::Justification::centredLeft);
}

//==============================================================================
// LevelMeterBar
//==============================================================================
void LevelMeterBar::setLevel(float newLinearPeak) noexcept
{
    const float db = juce::Decibels::gainToDecibels(juce::jmax(newLinearPeak, 1.0e-5f), -60.0f);
    const float norm = juce::jlimit(0.0f, 1.0f, (db + 60.0f) / 60.0f);

    if (norm > currentLevel)
        currentLevel = norm;
    else
        currentLevel = juce::jmax(norm, currentLevel - 0.045f);

    if (currentLevel >= peakHold)
    {
        peakHold = currentLevel;
        holdCounter = 25;
    }
    else if (holdCounter > 0)
    {
        --holdCounter;
    }
    else
    {
        peakHold = juce::jmax(currentLevel, peakHold - 0.015f);
    }

    repaint();
}

void LevelMeterBar::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    g.setColour(juce::Colour(0xff0b0c0e));
    g.fillRoundedRectangle(bounds, 3.0f);

    g.setColour(juce::Colour(0xff33363d));
    g.drawRoundedRectangle(bounds.reduced(0.5f), 3.0f, 1.0f);

    auto inner = bounds.reduced(3.0f);
    const float fillH = inner.getHeight() * currentLevel;

    if (fillH > 0.5f)
    {
        juce::ColourGradient meterGrad(juce::Colour(0xffef4444), inner.getX(), inner.getY(),
                                      juce::Colour(0xff16a34a), inner.getX(), inner.getBottom(), false);
        meterGrad.addColour(0.22, juce::Colour(0xfff59e0b));
        g.setGradientFill(meterGrad);
        g.fillRoundedRectangle(inner.getX(), inner.getBottom() - fillH, inner.getWidth(), fillH, 2.0f);
    }

    if (peakHold > 0.01f)
    {
        const float peakY = inner.getBottom() - inner.getHeight() * peakHold;
        g.setColour(peakHold > 0.92f ? juce::Colour(0xffff3b3b) : juce::Colour(0xffe5e7eb));
        g.fillRect(inner.getX(), peakY, inner.getWidth(), 2.0f);
    }
}

//==============================================================================
// PetizoNamAudioProcessorEditor
//==============================================================================
PetizoNamAudioProcessorEditor::PetizoNamAudioProcessorEditor(PetizoNamAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setSize(640, 390);
    setLookAndFeel(&metalLookAndFeel);

    auto styleTitle = [](juce::Label& lbl, const juce::String& text)
    {
        lbl.setText(text, juce::dontSendNotification);
        lbl.setFont(juce::FontOptions(11.0f, juce::Font::bold));
        lbl.setColour(juce::Label::textColourId, juce::Colour(0xffef4444));
    };

    auto styleSlot = [](juce::Label& lbl, const juce::String& text)
    {
        lbl.setText(text, juce::dontSendNotification);
        lbl.setFont(juce::FontOptions(12.0f));
        lbl.setColour(juce::Label::textColourId, juce::Colour(0xffe5e7eb));
    };

    styleTitle(namTitleLabel, "AMP / CAPTURE (.NAM)");
    styleTitle(irTitleLabel,  "CABINET IMPULSE (.WAV)");

    const juce::String namName = audioProcessor.getCurrentNamName();
    const juce::String irName  = audioProcessor.getCurrentIrName();
    styleSlot(namFileLabel, namName.isEmpty() ? "Sin archivo .nam cargado" : namName);
    styleSlot(irFileLabel,  irName.isEmpty()  ? "Sin impulso IR cargado"  : irName);

    addAndMakeVisible(loadNamBtn);
    addAndMakeVisible(loadIrBtn);
    addAndMakeVisible(irActiveBtn);
    addAndMakeVisible(namTitleLabel);
    addAndMakeVisible(namFileLabel);
    addAndMakeVisible(irTitleLabel);
    addAndMakeVisible(irFileLabel);

    loadNamBtn.onClick = [this]
    {
        fileChooser = std::make_unique<juce::FileChooser>("Seleccionar captura NAM", juce::File{}, "*.nam");
        fileChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [this](const juce::FileChooser& fc)
            {
                const auto file = fc.getResult();
                if (audioProcessor.loadNamModel(file))
                    namFileLabel.setText(file.getFileName(), juce::dontSendNotification);
            });
    };

    loadIrBtn.onClick = [this]
    {
        fileChooser = std::make_unique<juce::FileChooser>("Seleccionar impulso IR", juce::File{}, "*.wav");
        fileChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [this](const juce::FileChooser& fc)
            {
                const auto file = fc.getResult();
                if (audioProcessor.loadImpulseResponse(file))
                    irFileLabel.setText(file.getFileName(), juce::dontSendNotification);
            });
    };

    auto setupKnob = [this](juce::Slider& s, juce::Label& l, const juce::String& text)
    {
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 72, 20);
        addAndMakeVisible(s);

        l.setText(text, juce::dontSendNotification);
        l.setJustificationType(juce::Justification::centred);
        l.setFont(juce::FontOptions(12.0f, juce::Font::bold));
        l.setColour(juce::Label::textColourId, juce::Colour(0xfff3f4f6));
        addAndMakeVisible(l);
    };

    setupKnob(inputSlider,  inputLabel,  "INPUT");
    setupKnob(gateSlider,   gateLabel,   "GATE");
    setupKnob(outputSlider, outputLabel, "MASTER");

    inputAtt  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "inputGain",  inputSlider);
    gateAtt   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "gateThresh", gateSlider);
    outputAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "outputGain", outputSlider);
    irAtt     = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(audioProcessor.apvts, "irBypass",   irActiveBtn);

    addAndMakeVisible(inputMeter);
    addAndMakeVisible(outputMeter);

    inputMeterLabel.setText("IN", juce::dontSendNotification);
    inputMeterLabel.setJustificationType(juce::Justification::centred);
    inputMeterLabel.setFont(juce::FontOptions(10.5f, juce::Font::bold));
    addAndMakeVisible(inputMeterLabel);

    outputMeterLabel.setText("OUT", juce::dontSendNotification);
    outputMeterLabel.setJustificationType(juce::Justification::centred);
    outputMeterLabel.setFont(juce::FontOptions(10.5f, juce::Font::bold));
    addAndMakeVisible(outputMeterLabel);

    startTimerHz(30);
}

PetizoNamAudioProcessorEditor::~PetizoNamAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void PetizoNamAudioProcessorEditor::timerCallback()
{
    inputMeter.setLevel(audioProcessor.getInputLevel());
    outputMeter.setLevel(audioProcessor.getOutputLevel());
}

void PetizoNamAudioProcessorEditor::paint(juce::Graphics& g)
{
    const auto w = static_cast<float>(getWidth());
    const auto h = static_cast<float>(getHeight());

    g.fillAll(juce::Colour(0xff0c0d10));

    juce::Rectangle<float> grillArea(14.0f, 12.0f, w - 28.0f, 64.0f);
    g.setColour(juce::Colour(0xff141519));
    g.fillRoundedRectangle(grillArea, 6.0f);

    g.setColour(juce::Colour(0xff23252c));
    for (float y = grillArea.getY() + 7.0f; y < grillArea.getBottom() - 5.0f; y += 6.0f)
        g.drawHorizontalLine(static_cast<int>(y), grillArea.getX() + 12.0f, grillArea.getRight() - 12.0f);

    g.setColour(juce::Colours::white);
    g.setFont(juce::FontOptions(22.0f, juce::Font::bold));
    g.drawText("PETIZO OREJUDO  //  NAM & IR HEAD", grillArea.reduced(16.0f, 0.0f), juce::Justification::centredLeft);

    juce::Rectangle<float> faceplate(14.0f, 84.0f, w - 28.0f, h - 98.0f);
    juce::ColourGradient plateGrad(juce::Colour(0xff1b1d22), faceplate.getX(), faceplate.getY(),
                                   juce::Colour(0xff111216), faceplate.getX(), faceplate.getBottom(), false);
    g.setGradientFill(plateGrad);
    g.fillRoundedRectangle(faceplate, 6.0f);

    g.setColour(juce::Colour(0xff383b44));
    g.drawRoundedRectangle(faceplate, 6.0f, 1.2f);

    auto drawSlotBox = [&](int y)
    {
        juce::Rectangle<float> box(26.0f, static_cast<float>(y), 372.0f, 44.0f);
        g.setColour(juce::Colour(0xff0d0e11));
        g.fillRoundedRectangle(box, 4.0f);
        g.setColour(juce::Colour(0xff2c2f38));
        g.drawRoundedRectangle(box, 4.0f, 1.0f);
    };
    drawSlotBox(98);
    drawSlotBox(152);

    const juce::Point<float> screws[4] = {
        { faceplate.getX() + 8.0f,  faceplate.getY() + 8.0f },
        { faceplate.getRight() - 8.0f, faceplate.getY() + 8.0f },
        { faceplate.getX() + 8.0f,  faceplate.getBottom() - 8.0f },
        { faceplate.getRight() - 8.0f, faceplate.getBottom() - 8.0f }
    };
    for (const auto& pt : screws)
    {
        g.setColour(juce::Colour(0xff272930));
        g.fillEllipse(pt.x - 4.0f, pt.y - 4.0f, 8.0f, 8.0f);
        g.setColour(juce::Colour(0xff525663));
        g.drawLine(pt.x - 2.5f, pt.y - 1.5f, pt.x + 2.5f, pt.y + 1.5f, 1.0f);
    }
}

void PetizoNamAudioProcessorEditor::resized()
{
    namTitleLabel.setBounds(34, 101, 220, 14);
    namFileLabel.setBounds(34, 117, 356, 20);
    loadNamBtn.setBounds(410, 100, 130, 40);

    irTitleLabel.setBounds(34, 155, 220, 14);
    irFileLabel.setBounds(34, 171, 356, 20);
    loadIrBtn.setBounds(410, 154, 130, 40);
    irActiveBtn.setBounds(548, 154, 64, 40);

    const int knobW = 126;
    const int knobH = 128;
    const int knobY = 234;

    inputLabel.setBounds(32,  knobY - 22, knobW, 18);
    inputSlider.setBounds(32, knobY,      knobW, knobH);

    gateLabel.setBounds(172,  knobY - 22, knobW, 18);
    gateSlider.setBounds(172, knobY,      knobW, knobH);

    outputLabel.setBounds(312, knobY - 22, knobW, 18);
    outputSlider.setBounds(312, knobY,    knobW, knobH);

    inputMeterLabel.setBounds(474,  212, 34, 16);
    inputMeter.setBounds(478,     230, 26, 126);

    outputMeterLabel.setBounds(538, 212, 34, 16);
    outputMeter.setBounds(542,    230, 26, 126);
}
