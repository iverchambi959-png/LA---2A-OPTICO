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

    setupKnob(gainSlider, gainLabel, "", *bigKnobLnf);
    setupKnob(peakRedSlider, peakRedLabel, "", *bigKnobLnf);
    setupKnob(emphasisSlider, emphasisLabel, "", *smallKnobLnf);
    setupKnob(warmthSlider, warmthLabel, "", *smallKnobLnf);
    setupKnob(mixSlider, mixLabel, "", *smallKnobLnf);

    limitButton.setButtonText("LIMIT");
    limitButton.setColour(juce::ToggleButton::textColourId, juce::Colour(238, 234, 224));
    limitButton.setColour(juce::ToggleButton::tickColourId, juce::Colour(245, 185, 75));
    addAndMakeVisible(limitButton);

    gainAtt     = std::make_unique<Attachment>(processorRef.apvts, "GAIN", gainSlider);
    peakRedAtt  = std::make_unique<Attachment>(processorRef.apvts, "PEAK_RED", peakRedSlider);
    emphasisAtt = std::make_unique<Attachment>(processorRef.apvts, "EMPHASIS", emphasisSlider);
    warmthAtt   = std::make_unique<Attachment>(processorRef.apvts, "WARMTH", warmthSlider);
    mixAtt      = std::make_unique<Attachment>(processorRef.apvts, "MIX", mixSlider);
    limitAtt    = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processorRef.apvts, "LIMIT_MODE", limitButton);

    setSize(920, 410);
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

void LA2AAudioProcessorEditor::setupKnob(juce::Slider& s, juce::Label&, const juce::String&, FilmstripKnobLookAndFeel& lnf)
{
    s.setSliderStyle(juce::Slider::RotaryVerticalDrag);
    s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    s.setLookAndFeel(&lnf);
    addAndMakeVisible(s);
}

void LA2AAudioProcessorEditor::paint(juce::Graphics& g)
{
    if (chassisImg.isValid())
        g.drawImage(chassisImg, getLocalBounds().toFloat());

    // Tornillos 3D en las 4 esquinas del panel frontal
    if (screwImg.isValid())
    {
        g.drawImageAt(screwImg, 44, 14);
        g.drawImageAt(screwImg, getWidth() - 70, 14);
        g.drawImageAt(screwImg, 44, getHeight() - 40);
        g.drawImageAt(screwImg, getWidth() - 70, getHeight() - 40);
    }

    // Medidor VU central
    juce::Rectangle<int> vuArea(295, 96, 330, 196);
    if (vuBgImg.isValid())
        g.drawImage(vuBgImg, vuArea.toFloat());

    // Aguja del VU con sombra proyectada sobre la carátula
    float norm = juce::jlimit(0.0f, 1.0f, displayedNeedleDb / 20.0f);
    float angleRad = juce::degreesToRadians(-224.0f + (1.0f - norm) * 68.0f);
    juce::Point<float> pivot((float)vuArea.getCentreX(), (float)vuArea.getBottom() + 28.0f);
    juce::Point<float> tip(pivot.x + std::cos(angleRad) * 168.0f, pivot.y + std::sin(angleRad) * 168.0f);

    // Recortar dibujo de aguja al interior de la pantalla del VU
    {
        juce::Graphics::ScopedSaveState state(g);
        g.reduceClipRegion(vuArea.reduced(14));

        // Sombra de la aguja
        g.setColour(juce::Colour(60, 45, 25).withAlpha(0.32f));
        g.drawLine(pivot.x + 3.0f, pivot.y + 4.0f, tip.x + 3.0f, tip.y + 4.0f, 2.8f);

        // Aguja metálica fina con punta roja
        g.setColour(juce::Colour(28, 24, 20));
        g.drawLine(pivot.x, pivot.y, tip.x, tip.y, 2.2f);

        // Lectura digital discreta de reducción de ganancia
        g.setColour(juce::Colour(55, 42, 28));
        g.setFont(juce::FontOptions(11.5f, juce::Font::bold));
        g.drawText("-" + juce::String(displayedNeedleDb, 1) + " dB",
                   vuArea.getX(), vuArea.getBottom() - 42, vuArea.getWidth(), 18,
                   juce::Justification::centred);
    }

    if (vuGlassImg.isValid())
        g.drawImage(vuGlassImg, vuArea.toFloat());
}

void LA2AAudioProcessorEditor::resized()
{
    // Centros exactos sobre las escalas dibujadas en chassis.png
    gainSlider.setBounds(175 - 64, 175 - 64, 128, 128);
    peakRedSlider.setBounds(745 - 64, 175 - 64, 128, 128);

    emphasisSlider.setBounds(175 - 41, 322 - 41, 82, 82);
    warmthSlider.setBounds(460 - 41, 332 - 41, 82, 82);
    mixSlider.setBounds(745 - 41, 322 - 41, 82, 82);

    limitButton.setBounds(755, 34, 95, 28);
}

void LA2AAudioProcessorEditor::timerCallback()
{
    float target = processorRef.currentGainReductionDb.load();
    displayedNeedleDb += (target - displayedNeedleDb) * 0.25f;
    repaint(295, 96, 330, 196);
}
