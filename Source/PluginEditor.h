#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class FilmstripKnobLookAndFeel : public juce::LookAndFeel_V4
{
public:
    FilmstripKnobLookAndFeel(const juce::Image& filmstrip, int numFrames)
        : strip(filmstrip), frames(numFrames) {}

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float, float, juce::Slider&) override
    {
        if (!strip.isValid() || frames <= 0) return;
        const int frameHeight = strip.getHeight() / frames;
        const int frameIndex = juce::jlimit(0, frames - 1, (int)std::round(sliderPos * (frames - 1)));

        g.drawImage(strip, x, y, width, height,
                    0, frameIndex * frameHeight, strip.getWidth(), frameHeight);
    }

private:
    juce::Image strip;
    int frames;
};

class LA2AAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit LA2AAudioProcessorEditor(LA2AAudioProcessor&);
    ~LA2AAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void setupKnob(juce::Slider& s, juce::Label& l, const juce::String& text, FilmstripKnobLookAndFeel& lnf);

    LA2AAudioProcessor& processorRef;

    juce::Image chassisImg, screwImg, vuBgImg, vuGlassImg;
    std::unique_ptr<FilmstripKnobLookAndFeel> bigKnobLnf, smallKnobLnf;

    juce::Slider gainSlider, peakRedSlider, emphasisSlider, warmthSlider, mixSlider;
    juce::Label gainLabel, peakRedLabel, emphasisLabel, warmthLabel, mixLabel;
    juce::ToggleButton limitButton { "LIMIT / COMPRESS" };

    using Attachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<Attachment> gainAtt, peakRedAtt, emphasisAtt, warmthAtt, mixAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> limitAtt;

    float displayedNeedleDb = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LA2AAudioProcessorEditor)
};
