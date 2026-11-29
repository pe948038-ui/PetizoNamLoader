#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <NAM/dsp.h>
#include <atomic>
#include <memory>
#include <mutex>

class PetizoNamAudioProcessor : public juce::AudioProcessor
{
public:
    PetizoNamAudioProcessor();
    ~PetizoNamAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    bool loadNamModel (const juce::File& file);
    bool loadImpulseResponse (const juce::File& file);

    juce::String getCurrentNamName() const { return currentNamFile.getFileName(); }
    juce::String getCurrentIrName() const { return currentIrFile.getFileName(); }

    float getInputLevel()  const noexcept { return inputPeakLevel.load (std::memory_order_relaxed); }
    float getOutputLevel() const noexcept { return outputPeakLevel.load (std::memory_order_relaxed); }

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    std::unique_ptr<nam::DSP> namModel;
    std::mutex modelMutex;

    juce::dsp::NoiseGate<float> noiseGate;
    juce::dsp::Convolution irConvolver;
    juce::dsp::ProcessSpec currentSpec {};

    juce::File currentNamFile;
    juce::File currentIrFile;
    std::vector<double> inputDoubleBuffer;
    std::vector<double> outputDoubleBuffer;

    std::atomic<float> inputPeakLevel  { 0.0f };
    std::atomic<float> outputPeakLevel { 0.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PetizoNamAudioProcessor)
};
