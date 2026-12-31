#include "PluginEditor.h"
#include "BinaryData.h"

LA2AAudioProcessorEditor::LA2AAudioProcessorEditor(LA2AAudioProcessor& p)
    : AudioProcessorEditor(&p), processorRef(p)
{
    chassisImg = juce::ImageCache::getFromMemory(BinaryData::chassis_png, BinaryData::chassis_pngSize);
    screwImg   = juce::ImageCache::getFromMemory(BinaryData::screw_png, BinaryData::screw_pngSize);
    vuBgImg    = juce::ImageCache::getFromMemory(BinaryData::vu_bg_png, BinaryData::vu_bg_pngSize);
    vuGlassImg = juce::ImageCache::getFromMemory(BinaryData::vu_glass_png, BinaryData::vu_glass_pngSize);

    auto bigStrip   = juce::ImageCache::getFromMemory(BinaryData::knob_big_png, BinaryData::knob_big_pngSize);
    auto smallStrip = juce::ImageCache::getFromMemory(BinaryData::knob_small_png, BinaryData::knob_small_pngSize);

    bigKnobLnf   = std::make_unique<FilmstripKnobLookAndFeel>(bigStrip, 65);
    smallKnobLnf = std::make_unique<FilmstripKnobLookAndFeel>(smallStrip, 65);

    setupKnob(gainSlider, gainLabel, "GAIN", *bigKnobLnf);
    setupKnob(peakRedSlider, peakRedLabel, "PEAK REDUCTION", *bigKnobLnf);
    setupKnob(emphasisSlider, emphasisLabel, "EMPHASIS", *smallKnobLnf);
    setupKnob(warmthSlider, warmthLabel, "WARMTH", *smallKnobLnf);
    setupKnob(mixSlider, mixLabel, "MIX", *smallKnobLnf);

    limitButton.setColour(juce::ToggleButton::textColourId, juce::Colours::black);
    addAndMakeVisible(limitButton);

    gainAtt     = std::make_unique<Attachment>(processorRef.apvts, "GAIN", gainSlider);
    peakRedAtt  = std::make_unique<Attachment>(processorRef.apvts, "PEAK_RED", peakRedSlider);
    emphasisAtt = std::make_unique<Attachment>(processorRef.apvts, "EMPHASIS", emphasisSlider);
    warmthAtt   = std::make_unique<Attachment>(processorRef.apvts, "WARMTH", warmthSlider);
    mixAtt      = std::make_unique<Attachment>(processorRef.apvts, "MIX", mixSlider);
    limitAtt    = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processorRef.apvts, "LIMIT_MODE", limitButton);

    setSize(860, 380);
    startTimerHz(30);
}

LA2AAudioProcessorEditor::~LA2AAudioProcessorEditor()
{
    gainSlider.setLookAndFeel(nullptr);
    peakRedSlider.setLookAndFeel(nullptr);
    emphasisSlider.setLookAndFeel(nullptr);
    warmthSlider.setLookAndFeel(nullptr);
    mixSlider.setLookAndFeel(nullptr);
}

void LA2AAudioProcessorEditor::setupKnob(juce::Slider& s, juce::Label& l, const juce::String& text, FilmstripKnobLookAndFeel& lnf)
{
    s.setSliderStyle(juce::Slider::RotaryVerticalDrag);
    s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    s.setLookAndFeel(&lnf);
    addAndMakeVisible(s);

    l.setText(text, juce::dontSendNotification);
    l.setJustificationType(juce::Justification::centred);
    l.setColour(juce::Label::textColourId, juce::Colour(30, 32, 36));
    l.setFont(juce::FontOptions(13.0f, juce::Font::bold));
    addAndMakeVisible(l);
}

void LA2AAudioProcessorEditor::paint(juce::Graphics& g)
{
    if (chassisImg.isValid())
        g.drawImage(chassisImg, getLocalBounds().toFloat());

    g.setColour(juce::Colour(235, 225, 200));
    g.setFont(juce::FontOptions(20.0f, juce::Font::bold));
    g.drawText("TELETRONIX STYLE  LA-2A  LEVELING AMPLIFIER", 44, 34, 600, 36, juce::Justification::centredLeft);

    if (screwImg.isValid())
    {
        g.drawImageAt(screwImg, 18, 18);
        g.drawImageAt(screwImg, getWidth() - 46, 18);
        g.drawImageAt(screwImg, 18, getHeight() - 46);
        g.drawImageAt(screwImg, getWidth() - 46, getHeight() - 46);
    }

    juce::Rectangle<int> vuArea(290, 108, 280, 175);
    if (vuBgImg.isValid())
        g.drawImage(vuBgImg, vuArea.toFloat());

    float norm = juce::jlimit(0.0f, 1.0f, displayedNeedleDb / 20.0f);
    float angleRad = juce::degreesToRadians(-225.0f + (1.0f - norm) * 100.0f);
    juce::Point<float> pivot((float)vuArea.getCentreX(), (float)vuArea.getBottom() + 18.0f);
    juce::Point<float> tip(pivot.x + std::cos(angleRad) * 145.0f, pivot.y + std::sin(angleRad) * 145.0f);

    g.setColour(juce::Colour(25, 22, 20));
    g.drawLine(pivot.x, pivot.y, tip.x, tip.y, 2.6f);

    g.setColour(juce::Colour(45, 38, 32));
    g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
    g.drawText("GR: -" + juce::String(displayedNeedleDb, 1) + " dB", vuArea.getX(), vuArea.getBottom() - 36, vuArea.getWidth(), 20, juce::Justification::centred);

    if (vuGlassImg.isValid())
        g.drawImage(vuGlassImg, vuArea.toFloat());
}

void LA2AAudioProcessorEditor::resized()
{
    gainSlider.setBounds(95, 118, 120, 120);
    gainLabel.setBounds(85, 240, 140, 22);

    peakRedSlider.setBounds(645, 118, 120, 120);
    peakRedLabel.setBounds(625, 240, 160, 22);

    emphasisSlider.setBounds(130, 275, 76, 76);
    emphasisLabel.setBounds(118, 348, 100, 18);

    warmthSlider.setBounds(392, 290, 76, 76);
    warmthLabel.setBounds(380, 360, 100, 18);

    mixSlider.setBounds(655, 275, 76, 76);
    mixLabel.setBounds(643, 348, 100, 18);

    limitButton.setBounds(650, 36, 175, 32);
}

void LA2AAudioProcessorEditor::timerCallback()
{
    float target = processorRef.currentGainReductionDb.load();
    displayedNeedleDb += (target - displayedNeedleDb) * 0.25f;
    repaint(290, 108, 280, 175);
}
