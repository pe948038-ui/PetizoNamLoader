
}
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <vector>
#include <cmath>

PetizoNamAudioProcessor::PetizoNamAudioProcessor()
    : AudioProcessor(BusesProperties()
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

PetizoNamAudioProcessor::~PetizoNamAudioProcessor()
{
}

juce::AudioProcessorValueTreeState::ParameterLayout PetizoNamAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "input", "Input", juce::NormalisableRange<float>(-24.0f, 24.0f, 0.1f), 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "gate", "Gate", juce::NormalisableRange<float>(-90.0f, 0.0f, 0.5f), -60.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "master", "Master", juce::NormalisableRange<float>(-24.0f, 24.0f, 0.1f), 0.0f));

    return { params.begin(), params.end() };
}

const juce::String PetizoNamAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool PetizoNamAudioProcessor::acceptsMidi() const { return false; }
bool PetizoNamAudioProcessor::producesMidi() const { return false; }
bool PetizoNamAudioProcessor::isMidiEffect() const { return false; }
double PetizoNamAudioProcessor::getTailLengthSeconds() const { return 0.0; }

int PetizoNamAudioProcessor::getNumPrograms() { return 1; }
int PetizoNamAudioProcessor::getCurrentProgram() { return 0; }
void PetizoNamAudioProcessor::setCurrentProgram(int) {}
const juce::String PetizoNamAudioProcessor::getProgramName(int) { return {}; }
void PetizoNamAudioProcessor::changeProgramName(int, const juce::String&) {}

void PetizoNamAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    currentBlockSize = samplesPerBlock;

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32>(samplesPerBlock);
    spec.numChannels = static_cast<juce::uint32>(getTotalNumOutputChannels());

    irProcessor.prepare(spec);
    irProcessor.reset();
}

void PetizoNamAudioProcessor::releaseResources()
{
}

bool PetizoNamAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
        && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;

    return true;
}

void PetizoNamAudioProcessor::loadNamModel(const juce::File& namFile)
{
    if (!namFile.existsAsFile())
        return;

    const juce::ScopedLock sl(dspLock);
    try
    {
        auto model = nam::get_dsp(namFile.getFullPathName().toStdString());
        if (model != nullptr)
        {
            namModel = std::move(model);
            namLoaded = true;
            currentNamName = namFile.getFileName();
        }
    }
    catch (...)
    {
        namModel.reset();
        namLoaded = false;
    }
}

void PetizoNamAudioProcessor::loadImpulseResponse(const juce::File& irFile)
{
    if (!irFile.existsAsFile())
        return;

    const juce::ScopedLock sl(dspLock);
    try
    {
        irProcessor.loadImpulseResponse(
            irFile,
            juce::dsp::Convolution::Stereo::yes,
            juce::dsp::Convolution::Trim::yes,
            0);
        irLoaded = true;
        currentIrName = irFile.getFileName();
    }
    catch (...)
    {
        irLoaded = false;
    }
}

void PetizoNamAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numChannels = buffer.getNumChannels();
    const int numSamples = buffer.getNumSamples();
    if (numChannels == 0 || numSamples == 0)
        return;

    const float inputGainDb = apvts.getRawParameterValue("input")->load();
    const float gateDb = apvts.getRawParameterValue("gate")->load();
    const float masterGainDb = apvts.getRawParameterValue("master")->load();

    const float inputGainLin = juce::Decibels::decibelsToGain(inputGainDb);
    const float gateThresholdLin = juce::Decibels::decibelsToGain(gateDb);
    const float masterGainLin = juce::Decibels::decibelsToGain(masterGainDb);

    buffer.applyGain(inputGainLin);

    float maxIn = 0.0f;
    for (int ch = 0; ch < numChannels; ++ch)
    {
        const float* data = buffer.getReadPointer(ch);
        for (int i = 0; i < numSamples; ++i)
        {
            const float absSample = std::abs(data[i]);
            if (absSample > maxIn)
                maxIn = absSample;
        }
    }
    inputLevel.store(maxIn);

    for (int ch = 0; ch < numChannels; ++ch)
    {
        float* data = buffer.getWritePointer(ch);
        for (int i = 0; i < numSamples; ++i)
        {
            if (std::abs(data[i]) < gateThresholdLin)
                data[i] *= 0.05f;
        }
    }

    {
        const juce::ScopedLock sl(dspLock);
        if (namLoaded && namModel != nullptr)
        {
            std::vector<double> inBuf(static_cast<size_t>(numSamples), 0.0);
            std::vector<double> outBuf(static_cast<size_t>(numSamples), 0.0);

            const float* ch0 = buffer.getReadPointer(0);
            for (int i = 0; i < numSamples; ++i)
                inBuf[static_cast<size_t>(i)] = static_cast<double>(ch0[i]);

            double* inPtr = inBuf.data();
            double* outPtr = outBuf.data();
            namModel->process(&inPtr, &outPtr, numSamples);

            for (int ch = 0; ch < numChannels; ++ch)
            {
                float* dst = buffer.getWritePointer(ch);
                for (int i = 0; i < numSamples; ++i)
                    dst[i] = static_cast<float>(outBuf[static_cast<size_t>(i)]);
            }
        }

        if (irLoaded)
        {
            juce::dsp::AudioBlock<float> block(buffer);
            juce::dsp::ProcessContextReplacing<float> context(block);
            irProcessor.process(context);
        }
    }

    buffer.applyGain(masterGainLin);

    float maxOut = 0.0f;
    for (int ch = 0; ch < numChannels; ++ch)
    {
        const float* data = buffer.getReadPointer(ch);
        for (int i = 0; i < numSamples; ++i)
        {
            const float absSample = std::abs(data[i]);
            if (absSample > maxOut)
                maxOut = absSample;
        }
    }
    outputLevel.store(maxOut);
}

bool PetizoNamAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessorEditor* PetizoNamAudioProcessor::createEditor()
{
    return new PetizoNamAudioProcessorEditor(*this);
}

void PetizoNamAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void PetizoNamAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PetizoNamAudioProcessor();
}
