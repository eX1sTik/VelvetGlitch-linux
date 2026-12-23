#include "PluginEditor.h"

static const juce::Colour kBgCanvas   (0xff0e0f11);
static const juce::Colour kPanelBg    (0xff191c22);
static const juce::Colour kBorder     (0xff262a33);
static const juce::Colour kTextMain   (0xffeceae4);
static const juce::Colour kTextMuted  (0xff8b919c);
static const juce::Colour kTapeAccent (0xffe09145);
static const juce::Colour kEnvAccent  (0xff49a89d);
static const juce::Colour kStutAccent (0xffd4736c);

VelvetGlitchAudioProcessorEditor::VelvetGlitchAudioProcessorEditor (VelvetGlitchAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setLookAndFeel (&lnf);
    setOpaque (true);
    setSize (920, 440);

    auto bindS = [this] (const char* id, juce::Slider& s) {
        sAtt.push_back (std::make_unique<SA> (audioProcessor.apvts, id, s));
    };
    auto bindB = [this] (const char* id, juce::Button& b) {
        bAtt.push_back (std::make_unique<BA> (audioProcessor.apvts, id, b));
    };

    setupKnob (tapeDepth, lTapeDepth, "Depth", kTapeAccent);   bindS ("tapeDepth", tapeDepth);
    setupKnob (tapeRate,  lTapeRate,  "Rate",  kTapeAccent);   bindS ("tapeRate",  tapeRate);
    setupKnob (tapeDrive, lTapeDrive, "Drive", kTapeAccent);   bindS ("tapeDrive", tapeDrive);
    setupKnob (tapeTone,  lTapeTone,  "Tone",  kTapeAccent);   bindS ("tapeTone",  tapeTone);
    setupKnob (tapeVinyl, lTapeVinyl, "Vinyl", kTapeAccent);   bindS ("tapeVinyl", tapeVinyl);
    setupKnob (tapeMix,   lTapeMix,   "Mix",   kTapeAccent);   bindS ("tapeMix",   tapeMix);
    addAndMakeVisible (tapeOn); bindB ("tapeOn", tapeOn);

    setupKnob (envSens,    lEnvSens,    "Sens",    kEnvAccent); bindS ("envSens",    envSens);
    setupKnob (envAttack,  lEnvAttack,  "Attack",  kEnvAccent); bindS ("envAttack",  envAttack);
    setupKnob (envRelease, lEnvRelease, "Release", kEnvAccent); bindS ("envRelease", envRelease);
    setupKnob (envRes,     lEnvRes,     "Res (Q)", kEnvAccent); bindS ("envRes",     envRes);
    setupKnob (envComp,    lEnvComp,    "Comp",    kEnvAccent); bindS ("envComp",    envComp);
    setupKnob (envMix,     lEnvMix,     "Mix",     kEnvAccent); bindS ("envMix",     envMix);
    addAndMakeVisible (envOn); bindB ("envOn", envOn);

    setupKnob (stutterDensity, lStutDensity, "Glitch",  kStutAccent); bindS ("stutterDensity", stutterDensity);
    setupKnob (stutterDecay,   lStutDecay,   "Decay",   kStutAccent); bindS ("stutterDecay",   stutterDecay);
    setupKnob (stutterSize,    lStutSize,    "Size",    kStutAccent); bindS ("stutterSize",    stutterSize);
    setupKnob (stutterShimmer, lStutShimmer, "Shimmer", kStutAccent); bindS ("stutterShimmer", stutterShimmer);
    setupKnob (stutterMix,     lStutMix,     "Mix",     kStutAccent); bindS ("stutterMix",     stutterMix);

    addAndMakeVisible (stutterOn);      bindB ("stutterOn",      stutterOn);
    addAndMakeVisible (stutterReverse); bindB ("stutterReverse", stutterReverse);
    addAndMakeVisible (stutterFreeze);  bindB ("stutterFreeze",  stutterFreeze);

    gridBox.addItemList ({ "1/8", "1/8T", "1/16", "1/16T" }, 1);
    addAndMakeVisible (gridBox);
    cAtt.push_back (std::make_unique<CA> (audioProcessor.apvts, "stutterGrid", gridBox));

    reverbBox.addItemList ({ "Room", "Plate" }, 1);
    addAndMakeVisible (reverbBox);
    cAtt.push_back (std::make_unique<CA> (audioProcessor.apvts, "reverbType", reverbBox));

    addAndMakeVisible (inputGain);
    inputGain.setSliderStyle (juce::Slider::LinearHorizontal);
    inputGain.setTextBoxStyle (juce::Slider::TextBoxRight, false, 48, 20);
    bindS ("inputGain", inputGain);

    addAndMakeVisible (outputGain);
    outputGain.setSliderStyle (juce::Slider::LinearHorizontal);
    outputGain.setTextBoxStyle (juce::Slider::TextBoxRight, false, 48, 20);
    bindS ("outputGain", outputGain);

    addAndMakeVisible (bypassBtn);
    bindB ("bypass", bypassBtn);

    startTimerHz (24);
}

VelvetGlitchAudioProcessorEditor::~VelvetGlitchAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void VelvetGlitchAudioProcessorEditor::setupKnob (juce::Slider& s, juce::Label& l, const juce::String& text, juce::Colour accent)
{
    s.setSliderStyle (juce::Slider::RotaryVerticalDrag);
    s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 16);
    s.setColour (juce::Slider::rotarySliderFillColourId, accent);
    s.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    s.setColour (juce::Slider::textBoxTextColourId, kTextMain);
    addAndMakeVisible (s);

    l.setText (text, juce::dontSendNotification);
    l.setJustificationType (juce::Justification::centred);
    l.setColour (juce::Label::textColourId, kTextMuted);
    l.setFont (juce::Font (11.5f));
    addAndMakeVisible (l);
}

void VelvetGlitchAudioProcessorEditor::timerCallback()
{
    uiEnv = audioProcessor.meterEnvLevel.load();
    uiCut = audioProcessor.meterCutoffHz.load();
    const bool isBypassed = audioProcessor.apvts.getRawParameterValue ("bypass")->load() > 0.5f;
    const juce::String nextText = isBypassed ? "BYPASSED" : "Bypass";
    if (bypassBtn.getButtonText() != nextText)
        bypassBtn.setButtonText (nextText);
    repaint (318, 318, 286, 52);
}

void VelvetGlitchAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (kBgCanvas);

    // Header
    g.setColour (kTextMain);
    g.setFont (juce::Font (19.0f, juce::Font::bold));
    g.drawText ("Velvet Glitch", 24, 14, 240, 28, juce::Justification::centredLeft);

    g.setColour (kTextMuted);
    g.setFont (juce::Font (11.5f));
    g.drawText ("Tape Warble  /  Liquid Envelope  /  Stutter Cloud", 160, 18, 360, 22, juce::Justification::centredLeft);

    // 3 Cascade Panels
    const int pw = 282;
    const int ph = 310;
    const int py = 58;
    const char* titles[] = { "01. Tape Warble", "02. Liquid Envelope", "03. Stutter Cloud" };
    const juce::Colour accents[] = { kTapeAccent, kEnvAccent, kStutAccent };

    for (int i = 0; i < 3; ++i)
    {
        const int px = 20 + i * (pw + 17);
        g.setColour (kPanelBg);
        g.fillRoundedRectangle (static_cast<float> (px), static_cast<float> (py), static_cast<float> (pw), static_cast<float> (ph), 8.0f);
        g.setColour (kBorder);
        g.drawRoundedRectangle (static_cast<float> (px), static_cast<float> (py), static_cast<float> (pw), static_cast<float> (ph), 8.0f, 1.0f);

        g.setColour (accents[i]);
        g.setFont (juce::Font (14.0f, juce::Font::bold));
        g.drawText (titles[i], px + 14, py + 12, 180, 24, juce::Justification::centredLeft);
    }

    // Live Envelope follower bar inside Cascade 2
    const int barX = 20 + pw + 17 + 14;
    const int barY = py + ph - 26;
    const int barW = pw - 28;
    g.setColour (juce::Colour (0xff0f1115));
    g.fillRoundedRectangle (static_cast<float> (barX), static_cast<float> (barY), static_cast<float> (barW), 8.0f, 4.0f);
    g.setColour (kEnvAccent);
    g.fillRoundedRectangle (static_cast<float> (barX), static_cast<float> (barY), barW * juce::jlimit (0.0f, 1.0f, uiEnv), 8.0f, 4.0f);

    g.setColour (kTextMuted);
    g.setFont (juce::Font (11.0f));
    g.drawText ("Cutoff: " + juce::String (juce::roundToInt (uiCut)) + " Hz", barX, barY - 18, 160, 16, juce::Justification::centredLeft);

    // Master Footer labels
    g.setColour (kTextMuted);
    g.drawText ("Input dB", 24, 392, 65, 22, juce::Justification::centredLeft);
    g.drawText ("Output dB", 310, 392, 70, 22, juce::Justification::centredLeft);
}

void VelvetGlitchAudioProcessorEditor::resized()
{
    const int pw = 282;
    const int py = 58;

    auto layoutGrid = [] (juce::Slider* sliders[], juce::Label* labels[], int count, int startX, int startY) {
        const int colW = 84;
        const int rowH = 112;
        for (int i = 0; i < count; ++i)
        {
            const int c = i % 3;
            const int r = i / 3;
            const int x = startX + c * colW;
            const int y = startY + r * rowH;
            labels[i]->setBounds (x, y, colW, 18);
            sliders[i]->setBounds (x + 6, y + 16, colW - 12, 82);
        }
    };

    tapeOn.setBounds (20 + pw - 58, py + 12, 48, 22);
    juce::Slider* tS[] = { &tapeDepth, &tapeRate, &tapeDrive, &tapeTone, &tapeVinyl, &tapeMix };
    juce::Label*  tL[] = { &lTapeDepth, &lTapeRate, &lTapeDrive, &lTapeTone, &lTapeVinyl, &lTapeMix };
    layoutGrid (tS, tL, 6, 20 + 15, py + 48);

    const int p2x = 20 + pw + 17;
    envOn.setBounds (p2x + pw - 58, py + 12, 48, 22);
    juce::Slider* eS[] = { &envSens, &envAttack, &envRelease, &envRes, &envComp, &envMix };
    juce::Label*  eL[] = { &lEnvSens, &lEnvAttack, &lEnvRelease, &lEnvRes, &lEnvComp, &lEnvMix };
    layoutGrid (eS, eL, 6, p2x + 15, py + 48);

    const int p3x = p2x + pw + 17;
    stutterOn.setBounds (p3x + pw - 58, py + 12, 48, 22);
    gridBox.setBounds (p3x + 14, py + 44, 118, 24);
    reverbBox.setBounds (p3x + 144, py + 44, 122, 24);

    juce::Slider* sS[] = { &stutterDensity, &stutterDecay, &stutterSize, &stutterShimmer, &stutterMix };
    juce::Label*  sL[] = { &lStutDensity, &lStutDecay, &lStutSize, &lStutShimmer, &lStutMix };
    layoutGrid (sS, sL, 5, p3x + 15, py + 78);

    stutterReverse.setBounds (p3x + 188, py + 206, 78, 24);
    stutterFreeze.setBounds  (p3x + 188, py + 236, 78, 24);

    inputGain.setBounds  (88, 390, 195, 26);
    outputGain.setBounds (384, 390, 195, 26);
    bypassBtn.setBounds  (790, 16, 106, 26);
}
