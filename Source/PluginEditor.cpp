#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    // --- Geometrie der Instrumente im Originalbild (735 x 818 Pixel) ---
    const juce::Point<float> inputPivot     { 208.0f, 470.0f };
    const juce::Point<float> reductionPivot { 475.0f, 470.0f };
    const juce::Rectangle<float> inputWindow     { 113.0f, 288.0f, 231.0f, 98.0f };
    const juce::Rectangle<float> reductionWindow { 375.0f, 288.0f, 229.0f, 98.0f };
    constexpr float needleLength = 172.0f;

    // Skalenwerte der Instrumente und der zugehoerige Zeigerwinkel (Grad, 0 = senkrecht, + = rechts)
    constexpr float scaleVu[]    = { -20.0f, -10.0f, -7.0f, -5.0f, -3.0f,  0.0f,  3.0f,  5.0f };
    constexpr float scaleAngle[] = { -22.3f, -11.9f, -4.7f,  1.5f,  8.6f, 18.6f, 28.6f, 40.0f };
    constexpr int   scaleSize    = 8;

    float vuToAngleDegrees (float vu)
    {
        vu = juce::jlimit (scaleVu[0], scaleVu[scaleSize - 1], vu);
        for (int i = 1; i < scaleSize; ++i)
            if (vu <= scaleVu[i])
            {
                const float t = (vu - scaleVu[i - 1]) / (scaleVu[i] - scaleVu[i - 1]);
                return scaleAngle[i - 1] + t * (scaleAngle[i] - scaleAngle[i - 1]);
            }
        return scaleAngle[scaleSize - 1];
    }
}

//==============================================================================
Thefreak23AudioProcessorEditor::Thefreak23AudioProcessorEditor (Thefreak23AudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    // Hintergrundbild einmal laden (nicht bei jedem Neuzeichnen)
    background = juce::ImageCache::getFromMemory (BinaryData::thefreakplugin_png,
                                                  BinaryData::thefreakplugin_pngSize);

    auto setupKnob = [this] (juce::Slider& s, const juce::String& suffix)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
        s.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                               juce::MathConstants<float>::pi * 2.75f, true);
        s.setTextValueSuffix (suffix);
        s.setPopupDisplayEnabled (true, true, this);
        s.setLookAndFeel (&knobLookAndFeel);
        addAndMakeVisible (s);
    };

    setupKnob (thresholdSlider, " dB");
    setupKnob (makeupSlider,    " dB");
    setupKnob (attackSlider,    " ms");
    setupKnob (releaseSlider,   " ms");

    thresholdAttachment = std::make_unique<SliderAttachment> (audioProcessor.apvts, "Threshold", thresholdSlider);
    makeupAttachment    = std::make_unique<SliderAttachment> (audioProcessor.apvts, "Makeup",    makeupSlider);
    attackAttachment    = std::make_unique<SliderAttachment> (audioProcessor.apvts, "Attack",    attackSlider);
    releaseAttachment   = std::make_unique<SliderAttachment> (audioProcessor.apvts, "Release",   releaseSlider);

    // Seitenverhaeltnis wie im Originalbild (735 : 818)
    setSize (588, 654);

    startTimerHz (30);
}

Thefreak23AudioProcessorEditor::~Thefreak23AudioProcessorEditor()
{
    stopTimer();
    thresholdSlider.setLookAndFeel (nullptr);
    makeupSlider.setLookAndFeel (nullptr);
    attackSlider.setLookAndFeel (nullptr);
    releaseSlider.setLookAndFeel (nullptr);
}

//==============================================================================
juce::Rectangle<float> Thefreak23AudioProcessorEditor::imageRectToLocal (juce::Rectangle<float> r) const
{
    return { r.getX() * scaleX(), r.getY() * scaleY(), r.getWidth() * scaleX(), r.getHeight() * scaleY() };
}

void Thefreak23AudioProcessorEditor::drawNeedle (juce::Graphics& g, juce::Point<float> pivot,
                                                 juce::Rectangle<float> clip, float vuValue) const
{
    const float angle = juce::degreesToRadians (vuToAngleDegrees (vuValue));
    const juce::Point<float> tip (pivot.x + std::sin (angle) * needleLength,
                                  pivot.y - std::cos (angle) * needleLength);

    const juce::Point<float> p0 (pivot.x * scaleX(), pivot.y * scaleY());
    const juce::Point<float> p1 (tip.x   * scaleX(), tip.y   * scaleY());

    juce::Graphics::ScopedSaveState saved (g);
    g.reduceClipRegion (imageRectToLocal (clip).toNearestInt());

    g.setColour (juce::Colour (0x38000000));                       // leichter Schatten
    g.drawLine (p0.x + 1.5f, p0.y + 1.5f, p1.x + 1.5f, p1.y + 1.5f, 2.0f);
    g.setColour (juce::Colour (0xff2a1f45));                       // Nadel
    g.drawLine (p0.x, p0.y, p1.x, p1.y, 1.6f);
}

void Thefreak23AudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::white);
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    if (background.isValid())
        g.drawImage (background, getLocalBounds().toFloat());

    drawNeedle (g, inputPivot,     inputWindow,     inputNeedle);
    drawNeedle (g, reductionPivot, reductionWindow, reductionNeedle);
}

void Thefreak23AudioProcessorEditor::resized()
{
    // Mittelpunkte der gemalten Knoepfe im Originalbild
    auto place = [this] (juce::Slider& s, float imgX, float imgY)
    {
        const int size = juce::roundToInt (88.0f * scaleX());
        const juce::Point<int> centre (juce::roundToInt (imgX * scaleX()),
                                       juce::roundToInt (imgY * scaleY()));
        s.setBounds (juce::Rectangle<int> (size, size).withCentre (centre));
    };

    place (thresholdSlider, 390.0f, 470.0f);
    place (makeupSlider,    548.0f, 470.0f);
    place (attackSlider,    390.0f, 640.0f);
    place (releaseSlider,   548.0f, 640.0f);
}

void Thefreak23AudioProcessorEditor::timerCallback()
{
    // Eingang: -18 dBFS (RMS) entsprechen der Markierung "0"
    const float inputTarget     = audioProcessor.inputLevelDb.load() + 18.0f;
    // Gain Reduction: 0 dB = Markierung "0", mehr Absenkung wandert nach links
    const float reductionTarget = -audioProcessor.gainReductionDb.load();

    inputNeedle     += (inputTarget     - inputNeedle)     * 0.22f;
    reductionNeedle += (reductionTarget - reductionNeedle) * 0.22f;

    repaint (imageRectToLocal (inputWindow).toNearestInt());
    repaint (imageRectToLocal (reductionWindow).toNearestInt());
}
