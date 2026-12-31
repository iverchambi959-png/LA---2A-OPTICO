#include "PluginProcessor.h"
#include "PluginEditor.h"

LA2AAudioProcessor::LA2AAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout LA2AAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterFloat>("GAIN", "Gain", 0.0f, 100.0f, 50.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("PEAK_RED", "Peak Reduction", 0.0f, 100.0f, 35.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("EMPHASIS", "Emphasis", 0.0f, 100.0f, 50.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("WARMTH", "Warmth", 0.0f, 100.0f, 30.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("MIX", "Mix", 0.0f, 100.0f, 100.0f));
    params.push_back(std::make_unique<juce::AudioParameterBool>("LIMIT_MODE", "Limit Mode", false));

    return { params.begin(), params.end() };
}

void LA2AAudioProcessor::prepareToPlay(double sampleRate, int)
{
    fs = sampleRate;
    optoEnvelope = 0.0f;
    slowReleaseState = 0.0f;
    sidechainEmphasisL.reset();
    sidechainEmphasisR.reset();
}

bool LA2AAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void LA2AAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();

    const float gainKnob = apvts.getRawParameterValue("GAIN")->load() / 100.0f;
    const float peakRedKnob = apvts.getRawParameterValue("PEAK_RED")->load() / 100.0f;
    const float emphasisKnob = apvts.getRawParameterValue("EMPHASIS")->load() / 100.0f;
    const float warmthKnob = apvts.getRawParameterValue("WARMTH")->load() / 100.0f;
    const float mixKnob = apvts.getRawParameterValue("MIX")->load() / 100.0f;
    const bool isLimit = apvts.getRawParameterValue("LIMIT_MODE")->load() > 0.5f;

    const float emphasisGainDb = (1.0f - emphasisKnob) * 10.0f;
    auto coeffs = juce::dsp::IIR::Coefficients<float>::makeHighShelf(
        fs, 2200.0f, 0.707f, juce::Decibels::decibelsToGain(emphasisGainDb));
    sidechainEmphasisL.coefficients = coeffs;
    sidechainEmphasisR.coefficients = coeffs;

    const float makeupGain = juce::Decibels::decibelsToGain((gainKnob - 0.5f) * 32.0f);
    const float thresholdDb = -4.0f - (peakRedKnob * 34.0f);
    const float ratio = isLimit ? 12.0f : 3.2f;

    const float attackCoeff = std::exp(-1.0f / (0.010f * (float)fs));
    const float fastRelCoeff = std::exp(-1.0f / (0.060f * (float)fs));
    const float slowRelCoeff = std::exp(-1.0f / (1.200f * (float)fs));

    float maxGrThisBlock = 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        float inL = buffer.getSample(0, i);
        float inR = numChannels > 1 ? buffer.getSample(1, i) : inL;

        float scL = sidechainEmphasisL.processSample(inL);
        float scR = sidechainEmphasisR.processSample(inR);
        float detector = std::max(std::abs(scL), std::abs(scR)) + 1e-6f;
        float detectorDb = juce::Decibels::gainToDecibels(detector);

        float targetGrDb = 0.0f;
        if (detectorDb > thresholdDb)
        {
            float over = detectorDb - thresholdDb;
            targetGrDb = over * (1.0f - 1.0f / ratio);
        }

        if (targetGrDb > optoEnvelope)
            optoEnvelope = attackCoeff * optoEnvelope + (1.0f - attackCoeff) * targetGrDb;
        else
        {
            slowReleaseState = slowRelCoeff * slowReleaseState + (1.0f - slowRelCoeff) * targetGrDb;
            float blendedTarget = 0.65f * targetGrDb + 0.35f * slowReleaseState;
            optoEnvelope = fastRelCoeff * optoEnvelope + (1.0f - fastRelCoeff) * blendedTarget;
        }

        maxGrThisBlock = std::max(maxGrThisBlock, optoEnvelope);
        float compGain = juce::Decibels::decibelsToGain(-optoEnvelope) * makeupGain;

        for (int ch = 0; ch < numChannels; ++ch)
        {
            float dry = buffer.getSample(ch, i);
            float wet = dry * compGain;

            if (warmthKnob > 0.001f)
            {
                float drive = 1.0f + warmthKnob * 2.4f;
                wet = std::tanh(wet * drive + 0.04f * warmthKnob * wet * wet) / std::tanh(drive);
            }

            buffer.setSample(ch, i, dry * (1.0f - mixKnob) + wet * mixKnob);
        }
    }

    currentGainReductionDb.store(maxGrThisBlock);
}

void LA2AAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void LA2AAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState && xmlState->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

juce::AudioProcessorEditor* LA2AAudioProcessor::createEditor()
{
    return new LA2AAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new LA2AAudioProcessor();
}
