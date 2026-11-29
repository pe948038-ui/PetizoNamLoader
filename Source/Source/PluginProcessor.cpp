#include "PluginProcessor.h"
#include "PluginEditor.h"

PetizoNamAudioProcessor::PetizoNamAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::mono(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout PetizoNamAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        "inputGain", "Input (dB)", juce::NormalisableRange<float>(-24.0f, 24.0f, 0.1f), 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        "gateThresh", "Gate (dB)", juce::NormalisableRange<float>(-90.0f, -10.0f, 0.5f), -65.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat>(
        "outputGain", "Output (dB)", juce::NormalisableRange<float>(-24.0f, 24.0f, 0.1f), 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterBool>(
        "irBypass", "IR Active", true));

    return { params.begin(), params.end() };
}

bool PetizoNamAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& mainIn  = layouts.getMainInputChannelSet();
    const auto& mainOut = layouts.getMainOutputChannelSet();
    return (mainIn == juce::AudioChannelSet::mono() || mainIn == juce::AudioChannelSet::stereo())
        && (mainOut == juce::AudioChannelSet::mono() || mainOut == juce::AudioChannelSet::stereo());
}

void PetizoNamAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSpec.sampleRate = sampleRate;
    currentSpec.maximumBlockSize = static_cast<juce::uint32>(samplesPerBlock);
    currentSpec.numChannels = 1;

    noiseGate.prepare (currentSpec);
    noiseGate.setRatio (10.0f);
    noiseGate.setAttack (1.0f);
    noiseGate.setRelease (80.0f);

    irConvolver.prepare (currentSpec);

    inputDoubleBuffer.resize (static_cast<size_t>(samplesPerBlock), 0.0);
    outputDoubleBuffer.resize (static_cast<size_t>(samplesPerBlock), 0.0);
}

bool PetizoNamAudioProcessor::loadNamModel (const juce::File& file)
{
    if (! file.existsAsFile())
        return false;

    try
    {
        auto newModel = nam::get_dsp (file.getFullPathName().toStdString());
        if (newModel != nullptr)
        {
            std::lock_guard<std::mutex> lock (modelMutex);
            namModel = std::move (newModel);
            currentNamFile = file;
            return true;
        }
    }
    catch (...) {}
    return false;
}

bool PetizoNamAudioProcessor::loadImpulseResponse (const juce::File& file)
{
    if (! file.existsAsFile())
        return false;

    irConvolver.loadImpulseResponse (
        file,
        juce::dsp::Convolution::Stereo::no,
        juce::dsp::Convolution::Trim::yes,
        0,
        juce::dsp::Convolution::Normalise::yes
    );
    currentIrFile = file;
    return true;
}

void PetizoNamAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();

    if (numSamples == 0)
        return;

    const float inGainDb   = apvts.getRawParameterValue ("inputGain")->load();
    const float gateDb     = apvts.getRawParameterValue ("gateThresh")->load();
    const float outGainDb  = apvts.getRawParameterValue ("outputGain")->load();
    const bool irActive    = apvts.getRawParameterValue ("irBypass")->load() > 0.5f;

    const float inLinear  = juce::Decibels::decibelsToGain (inGainDb);
    const float outLinear = juce::Decibels::decibelsToGain (outGainDb);

    // 1. Input Gain + pico de entrada + Noise Gate sobre canal mono 0
    buffer.applyGain (0, 0, numSamples, inLinear);
    const float inPeak = buffer.getMagnitude (0, 0, numSamples);
    inputPeakLevel.store (inPeak, std::memory_order_relaxed);

    noiseGate.setThreshold (gateDb);

    juce::dsp::AudioBlock<float> fullBlock (buffer);
    auto monoBlock = fullBlock.getSingleChannelBlock (0);
    juce::dsp::ProcessContextReplacing<float> monoContext (monoBlock);
    noiseGate.process (monoContext);

    // 2. Procesamiento Neuronal (.nam)
    {
        std::unique_lock<std::mutex> lock (modelMutex, std::try_to_lock);
        if (lock.owns_lock() && namModel != nullptr)
        {
            if (inputDoubleBuffer.size() < static_cast<size_t>(numSamples))
            {
                inputDoubleBuffer.resize (static_cast<size_t>(numSamples));
                outputDoubleBuffer.resize (static_cast<size_t>(numSamples));
            }

            const float* readPtr = buffer.getReadPointer (0);
            for (int i = 0; i < numSamples; ++i)
                inputDoubleBuffer[static_cast<size_t>(i)] = static_cast<double>(readPtr[i]);

            namModel->process (inputDoubleBuffer.data(), outputDoubleBuffer.data(), numSamples);
            namModel->finalize_(numSamples);

            float* writePtr = buffer.getWritePointer (0);
            for (int i = 0; i < numSamples; ++i)
                writePtr[i] = static_cast<float>(outputDoubleBuffer[static_cast<size_t>(i)]);
        }
    }

    // 3. Cargador de Impulsos de Gabinete (IR)
    if (irActive && currentIrFile.existsAsFile())
        irConvolver.process (monoContext);

    // 4. Output Gain, copiado a salida estéreo y pico de salida
    buffer.applyGain (0, 0, numSamples, outLinear);
    for (int ch = 1; ch < buffer.getNumChannels(); ++ch)
        buffer.copyFrom (ch, 0, buffer, 0, 0, numSamples);

    float outPeak = 0.0f;
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        outPeak = juce::jmax (outPeak, buffer.getMagnitude (ch, 0, numSamples));
    outputPeakLevel.store (outPeak, std::memory_order_relaxed);
}

void PetizoNamAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("namPath", currentNamFile.getFullPathName(), nullptr);
    state.setProperty ("irPath", currentIrFile.getFullPathName(), nullptr);
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void PetizoNamAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName (apvts.state.getType()))
    {
        auto tree = juce::ValueTree::fromXml (*xmlState);
        apvts.replaceState (tree);
        loadNamModel (juce::File (tree.getProperty ("namPath").toString()));
        loadImpulseResponse (juce::File (tree.getProperty ("irPath").toString()));
    }
}

juce::AudioProcessorEditor* PetizoNamAudioProcessor::createEditor()
{
    return new PetizoNamAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PetizoNamAudioProcessor();
}
