#pragma once

#include "PluginProcessor.h"

class VelvetLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider& slider) override
    {
        const auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (6.0f);
        const auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const auto cx = bounds.getCentreX();
        const auto cy = bounds.getCentreY();
        const auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
        const auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);

        juce::Path bgArc;
        bgArc.addCentredArc (cx, cy, radius, radius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour (juce::Colour (0xff2a2f3a));
        g.strokePath (bgArc, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::Path valArc;
        valArc.addCentredArc (cx, cy, radius, radius, 0.0f, rotaryStartAngle, angle, true);
        g.setColour (accent);
        g.strokePath (valArc, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        const float capR = radius * 0.72f;
        g.setColour (juce::Colour (0xff1c1f26));
        g.fillEllipse (cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);
        g.setColour (juce::Colour (0xff343a46));
        g.drawEllipse (cx - capR, cy - capR, capR * 2.0f, capR * 2.0f, 1.0f);

        juce::Path ptr;
        ptr.addRoundedRectangle (-1.25f, -capR + 3.0f, 2.5f, capR * 0.55f, 1.2f);
        g.setColour (juce::Colour (0xffeceae4));
        g.fillPath (ptr, juce::AffineTransform::rotation (angle).translated (cx, cy));
    }
};

class VelvetGlitchAudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit VelvetGlitchAudioProcessorEditor (VelvetGlitchAudioProcessor&);
    ~VelvetGlitchAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void setupKnob (juce::Slider& s, juce::Label& l, const juce::String& text, juce::Colour accent);

    VelvetGlitchAudioProcessor& audioProcessor;
    VelvetLookAndFeel lnf;

    // Tape Warble
    juce::Slider tapeDepth, tapeRate, tapeDrive, tapeTone, tapeVinyl, tapeMix;
    juce::Label  lTapeDepth, lTapeRate, lTapeDrive, lTapeTone, lTapeVinyl, lTapeMix;
    juce::ToggleButton tapeOn { "ON" };

    // Liquid Envelope
    juce::Slider envSens, envAttack, envRelease, envRes, envComp, envMix;
    juce::Label  lEnvSens, lEnvAttack, lEnvRelease, lEnvRes, lEnvComp, lEnvMix;
    juce::ToggleButton envOn { "ON" };

    // Stutter Cloud
    juce::Slider stutterDensity, stutterDecay, stutterSize, stutterShimmer, stutterMix;
    juce::Label  lStutDensity, lStutDecay, lStutSize, lStutShimmer, lStutMix;
    juce::ToggleButton stutterOn { "ON" }, stutterReverse { "Reverse" }, stutterFreeze { "Freeze" };
    juce::ComboBox gridBox, reverbBox;

    // Master
    juce::Slider inputGain, outputGain;
    juce::ToggleButton bypassBtn { "Bypass" };

    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    std::vector<std::unique_ptr<SA>> sAtt;
    std::vector<std::unique_ptr<BA>> bAtt;
    std::vector<std::unique_ptr<CA>> cAtt;

    float uiEnv = 0.0f;
    float uiCut = 310.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VelvetGlitchAudioProcessorEditor)
};
