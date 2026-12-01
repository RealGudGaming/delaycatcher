#include "PluginEditor.h"

namespace
{
    constexpr int kW = 640, kH = 400;
    constexpr int kBandTop = 236, kBandBot = 296;
}

DelayCatcherEditor::DelayCatcherEditor (DelayCatcherProcessor& p)
    : juce::AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&look);
    setSize (kW, kH);

    setupKnob (timeS,  timeL,  "TIME",  pal::purple,   pal::purple,      pal::purple);
    setupKnob (modS,   modL,   "MOD",   pal::purple,   pal::purple,      pal::purple);
    setupKnob (clockS, clockL, "CLOCK", pal::purple,   pal::purple,      pal::purple);
    setupKnob (mixS,   mixL,   "MIX",   pal::purple,   pal::purple,      pal::purple);
    setupKnob (threshS, threshL, "THRESHOLD", pal::lavender, juce::Colours::white, juce::Colours::white);

    auto& a = proc.apvts;
    timeA   = std::make_unique<SliderAtt> (a, "time",   timeS);
    modA    = std::make_unique<SliderAtt> (a, "mod",    modS);
    clockA  = std::make_unique<SliderAtt> (a, "clock",  clockS);
    mixA    = std::make_unique<SliderAtt> (a, "mix",    mixS);
    threshA = std::make_unique<SliderAtt> (a, "threshold", threshS);
    syncA   = std::make_unique<ButtonAtt> (a, "sync",    syncBtn);
    dirA    = std::make_unique<ButtonAtt> (a, "reverse", dirBtn);
    stereoA = std::make_unique<ButtonAtt> (a, "stereo",  stereoBtn);
    diceTimeA  = std::make_unique<ButtonAtt> (a, "rndTime",  diceTime);
    diceModA   = std::make_unique<ButtonAtt> (a, "rndMod",   diceMod);
    diceClockA = std::make_unique<ButtonAtt> (a, "rndClock", diceClock);
    diceDirA   = std::make_unique<ButtonAtt> (a, "rndDir",   diceDir);

    // value read-outs (set after attaching, then refreshed)
    timeS.textFromValueFunction = [this] (double v)
    {
        if (proc.apvts.getRawParameterValue ("sync")->load() > 0.5f)
            return juce::String (dc::syncDivisionName (dc::syncDivisionIndex ((float) v)));
        return juce::String (juce::roundToInt (v)) + " ms";
    };
    modS.textFromValueFunction = [] (double v) { return (v > 0.004 ? "+" : "") + juce::String (v, 1) + " st"; };
    clockS.textFromValueFunction = [] (double v) { return juce::String (dc::clockName ((int) std::round (v))); };
    mixS.textFromValueFunction = [] (double v) { return juce::String (juce::roundToInt (v * 100.0)) + "%"; };
    threshS.textFromValueFunction = [] (double v) { return v >= 0.999 ? juce::String ("OFF") : juce::String (v, 2); };
    for (auto* s : { &timeS, &modS, &clockS, &mixS, &threshS }) s->updateText();

    for (auto* c : std::initializer_list<juce::Component*> { &syncBtn, &dirBtn, &stereoBtn, &diceTime, &diceMod,
                                                             &diceClock, &diceDir, &randBtn })
        addAndMakeVisible (c);

    syncBtn.setTooltip ("Time: free window length. Sync: window length follows the host tempo (Time knob picks the note value).");
    dirBtn.setTooltip ("Read direction: forward or reverse");
    stereoBtn.setTooltip ("Process the input in stereo, or sum it to mono first");
    for (auto* d : { &diceTime, &diceMod, &diceClock, &diceDir }) d->setTooltip ("Include this control when RANDOM fires");
    randBtn.setTooltip ("Randomise the controls that have their dice lit");
    randBtn.onClick = [this] { proc.requestRandomise(); };
    threshS.setTooltip ("When input level crosses this, RANDOM fires by itself. OFF at max.");

    randL.setText ("RANDOM", juce::dontSendNotification);
    randL.setJustificationType (juce::Justification::centred);
    randL.setColour (juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible (randL);

    hintL.setText ("lit dice = included in RANDOM", juce::dontSendNotification);
    hintL.setColour (juce::Label::textColourId, pal::lavender);
    hintL.setFont (juce::Font (11.0f));
    addAndMakeVisible (hintL);

    lastSync = proc.apvts.getRawParameterValue ("sync")->load() > 0.5f;
    startTimerHz (15);
}

DelayCatcherEditor::~DelayCatcherEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void DelayCatcherEditor::setupKnob (juce::Slider& s, juce::Label& l, const juce::String& name,
                                    juce::Colour tick, juce::Colour textColour, juce::Colour labelColour)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setRotaryParameters (juce::degreesToRadians (225.0f), juce::degreesToRadians (495.0f), true);
    s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 84, 18);
    s.setColour (juce::Slider::rotarySliderOutlineColourId, tick);
    s.setColour (juce::Slider::textBoxTextColourId, textColour);
    s.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    s.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    s.setColour (juce::Slider::textBoxHighlightColourId, pal::band);
    s.setDoubleClickReturnValue (true, s.getValue());
    addAndMakeVisible (s);

    l.setText (name, juce::dontSendNotification);
    l.setJustificationType (juce::Justification::centred);
    l.setColour (juce::Label::textColourId, labelColour);
    addAndMakeVisible (l);
}

void DelayCatcherEditor::timerCallback()
{
    const bool s = proc.apvts.getRawParameterValue ("sync")->load() > 0.5f;
    if (s != lastSync) { lastSync = s; timeS.updateText(); }
}

void DelayCatcherEditor::paint (juce::Graphics& g)
{
    auto body = juce::Rectangle<float> (0.0f, 0.0f, (float) kW, (float) kBandTop);
    g.setGradientFill (juce::ColourGradient (pal::peachTop, 0.0f, 0.0f, pal::peachBot, 0.0f, (float) kBandTop, false));
    g.fillRect (body);

    g.setColour (pal::band);
    g.fillRect (0, kBandTop, kW, kBandBot - kBandTop);
    g.setColour (pal::bandEdge);
    g.fillRect (0, kBandTop, kW, 2);
    g.setColour (juce::Colour (0x33000000));
    g.fillRect (0, kBandBot - 2, kW, 2);

    g.setGradientFill (juce::ColourGradient (pal::navyTop, 0.0f, (float) kBandBot, pal::navyBot, 0.0f, (float) kH, false));
    g.fillRect (0, kBandBot, kW, kH - kBandBot);

    g.setColour (juce::Colours::white);
    g.setFont (juce::Font (40.0f));
    g.drawText ("D E L A Y   C A T C H E R", 0, kBandTop, kW, kBandBot - kBandTop, juce::Justification::centred);
}

void DelayCatcherEditor::resized()
{
    const int cell = 148, x0 = 24;
    juce::Slider* knobs[4]  = { &timeS, &modS, &clockS, &mixS };
    juce::Label*  labels[4] = { &timeL, &modL, &clockL, &mixL };
    for (int i = 0; i < 4; ++i)
    {
        const int cx = x0 + i * cell + cell / 2;
        knobs[i]->setBounds (cx - 55, 18, 110, 122);
        labels[i]->setBounds (cx - 55, 142, 110, 18);
    }
    diceTime.setBounds  (x0 + 0 * cell + cell / 2 + 40, 20, 20, 20);
    diceMod.setBounds   (x0 + 1 * cell + cell / 2 + 40, 20, 20, 20);
    diceClock.setBounds (x0 + 2 * cell + cell / 2 + 40, 20, 20, 20);

    syncBtn.setBounds   (24,  314, 100, 28);
    dirBtn.setBounds    (132, 314, 100, 28);
    stereoBtn.setBounds (240, 314, 100, 28);
    diceDir.setBounds   (132 + 40, 350, 20, 20);
    hintL.setBounds     (24, 372, 220, 18);

    threshS.setBounds (404, 302, 96, 76);
    threshL.setBounds (404, 376, 96, 16);
    randBtn.setBounds (540, 310, 60, 60);
    randL.setBounds   (530, 376, 80, 16);
}
