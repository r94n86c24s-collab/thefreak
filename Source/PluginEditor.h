#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

//==============================================================================
// Zeichnet die Regler: duenner Ring um den gemalten Knopf plus ein Zeiger,
// der sich mit dem Wert dreht. Der gemalte Knopf aus dem Hintergrundbild
// bleibt sichtbar.
class KnobLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider&) override
    {
        const auto centre = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).getCentre();
        const float radius = (float) juce::jmin (width, height) * 0.5f;
        const float angle  = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        // Ring: Hintergrundbogen und Wertebogen
        const float arcRadius = radius - 3.0f;
        juce::Path track;
        track.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f,
                             rotaryStartAngle, rotaryEndAngle, true);
        g.setColour (juce::Colour (0x558070a8));
        g.strokePath (track, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));

        juce::Path value;
        value.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f,
                             rotaryStartAngle, angle, true);
        g.setColour (juce::Colour (0xff6a55a8));
        g.strokePath (value, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));

        // Zeiger auf dem Knopf
        const float len = radius * 0.70f;
        juce::Path pointer;
        pointer.addRoundedRectangle (-1.8f, -len, 3.6f, len * 0.62f, 1.6f);
        pointer.applyTransform (juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
        g.setColour (juce::Colour (0xff2a1f45));
        g.strokePath (pointer, juce::PathStrokeType (1.2f));
        g.setColour (juce::Colour (0xfff4efff));
        g.fillPath (pointer);
    }
};

//==============================================================================
class Thefreak23AudioProcessorEditor : public juce::AudioProcessorEditor,
                                       private juce::Timer
{
public:
    Thefreak23AudioProcessorEditor (Thefreak23AudioProcessor&);
    ~Thefreak23AudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    // Umrechnung von Bildkoordinaten (Originalbild 735 x 818) auf das Fenster
    float scaleX() const { return (float) getWidth()  / 735.0f; }
    float scaleY() const { return (float) getHeight() / 818.0f; }
    juce::Rectangle<float> imageRectToLocal (juce::Rectangle<float> r) const;
    void drawNeedle (juce::Graphics& g, juce::Point<float> pivot,
                     juce::Rectangle<float> clip, float vuValue) const;

    Thefreak23AudioProcessor& audioProcessor;

    KnobLookAndFeel knobLookAndFeel;
    juce::Image background;

    juce::Slider thresholdSlider, makeupSlider, attackSlider, releaseSlider;

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<SliderAttachment> thresholdAttachment, makeupAttachment,
                                      attackAttachment, releaseAttachment;

    // Zeigerstellung in "VU" (0 = Markierung "0" auf der Skala)
    float inputNeedle = -20.0f;
    float reductionNeedle = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Thefreak23AudioProcessorEditor)
};
