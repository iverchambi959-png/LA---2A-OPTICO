#pragma once
#include <JuceHeader.h>
#include <atomic>

class LA2AAudioProcessor : public juce::AudioProcessor
{
public:
    LA2AAudioProcessor();
    ~LA2AAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> currentGainReductionDb { 0.0f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    double fs = 44100.0;
    float optoEnvelope = 0.0f;
    float slowReleaseState = 0.0f;
    juce::dsp::IIR::Filter<float> sidechainEmphasisL, sidechainEmphasisR;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LA2AAudioProcessor)
};
