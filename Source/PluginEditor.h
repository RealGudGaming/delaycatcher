#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

// Palette is loosely inspired by a coral/red/navy pedal enclosure. Original artwork, no logos copied.
namespace pal
{
    const juce::Colour peachTop   { 0xfff9b6a1 };
    const juce::Colour peachBot   { 0xffee8a73 };
    const juce::Colour band       { 0xffd9163c };
    const juce::Colour bandEdge   { 0xffff6a86 };
    const juce::Colour navyTop    { 0xff2a2a6c };
    const juce::Colour navyBot    { 0xff191947 };
    const juce::Colour purple     { 0xff4c3a9e };
    const juce::Colour lavender   { 0xffb9b2f0 };
    const juce::Colour ink        { 0xff3b3b55 };
}

class MoodLook : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float a0, float a1, juce::Slider& s) override
    {
        auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (6.0f);
        const float r = std::min (b.getWidth(), b.getHeight()) * 0.5f;
        const auto  c = b.getCentre();

        // tick ring
        g.setColour (s.findColour (juce::Slider::rotarySliderOutlineColourId));
        for (int i = 0; i <= 10; ++i)
        {
            const float a = a0 + (a1 - a0) * (float) i / 10.0f;
            const juce::Point<float> d (std::sin (a), -std::cos (a));
            g.drawLine (c.x + d.x * r * 0.86f, c.y + d.y * r * 0.86f,
                        c.x + d.x * r * 1.00f, c.y + d.y * r * 1.00f, 1.6f);
        }

        // knob body
        const float rk = r * 0.74f;
        g.setColour (juce::Colour (0x44000000));
        g.fillEllipse (c.x - rk, c.y - rk + 3.0f, rk * 2.0f, rk * 2.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xfffafafc), c.x - rk * 0.6f, c.y - rk * 0.8f,
                                                 juce::Colour (0xff9d9daa), c.x + rk * 0.7f, c.y + rk * 0.9f, false));
        g.fillEllipse (c.x - rk, c.y - rk, rk * 2.0f, rk * 2.0f);
        g.setColour (juce::Colour (0x55303050));
        g.drawEllipse (c.x - rk, c.y - rk, rk * 2.0f, rk * 2.0f, 1.2f);
        g.setColour (juce::Colour (0x33ffffff));
        g.drawEllipse (c.x - rk * 0.62f, c.y - rk * 0.62f, rk * 1.24f, rk * 1.24f, 1.0f);

        // pointer
        const float a = a0 + pos * (a1 - a0);
        const juce::Point<float> d (std::sin (a), -std::cos (a));
        g.setColour (pal::ink);
        g.drawLine (c.x + d.x * rk * 0.28f, c.y + d.y * rk * 0.28f,
                    c.x + d.x * rk * 0.90f, c.y + d.y * rk * 0.90f, 3.2f);
    }

    juce::Font getLabelFont (juce::Label&) override { return juce::Font (12.5f, juce::Font::bold); }
};

class PillToggle : public juce::ToggleButton
{
public:
    PillToggle (juce::String offLabel, juce::String onLabel) : offText (offLabel), onText (onLabel)
    { setClickingTogglesState (true); }

    void paintButton (juce::Graphics& g, bool, bool) override
    {
        auto b = getLocalBounds().toFloat().reduced (1.0f);
        const float rad = b.getHeight() * 0.5f;
        g.setColour (juce::Colour (0xff12123a));
        g.fillRoundedRectangle (b, rad);
        g.setColour (juce::Colour (0xff6b63b8));
        g.drawRoundedRectangle (b, rad, 1.2f);

        auto left  = b.removeFromLeft (b.getWidth() * 0.5f);
        auto right = b;
        g.setColour (pal::band);
        g.fillRoundedRectangle ((getToggleState() ? right : left).reduced (2.5f), rad - 2.5f);

        g.setFont (juce::Font (13.0f, juce::Font::bold));
        g.setColour (getToggleState() ? pal::lavender : juce::Colours::white);
        g.drawText (offText, left.toNearestInt(), juce::Justification::centred);
        g.setColour (getToggleState() ? juce::Colours::white : pal::lavender);
        g.drawText (onText, right.toNearestInt(), juce::Justification::centred);
    }

private:
    juce::String offText, onText;
};

class DiceToggle : public juce::ToggleButton
{
public:
    DiceToggle() { setClickingTogglesState (true); }

    void paintButton (juce::Graphics& g, bool over, bool) override
    {
        auto b = getLocalBounds().toFloat().reduced (1.5f);
        const bool on = getToggleState();
        if (on) { g.setColour (juce::Colour (0xfffff4ee)); g.fillRoundedRectangle (b, 4.0f); }
        g.setColour (on ? juce::Colour (0x00000000) : juce::Colour (over ? 0xaaffffff : 0x77ffffff));
        if (! on) g.drawRoundedRectangle (b, 4.0f, 1.3f);

        g.setColour (on ? pal::band : juce::Colour (0x66ffffff));
        const float u = b.getWidth() * 0.25f, pr = b.getWidth() * 0.075f;
        const auto  c = b.getCentre();
        const juce::Point<float> pips[5] = { { c.x - u, c.y - u }, { c.x + u, c.y - u }, { c.x, c.y },
                                             { c.x - u, c.y + u }, { c.x + u, c.y + u } };
        for (auto& p : pips) g.fillEllipse (p.x - pr, p.y - pr, pr * 2.0f, pr * 2.0f);
    }
};

class FootButton : public juce::Button
{
public:
    FootButton() : juce::Button ("random") {}

    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        auto b = getLocalBounds().toFloat().reduced (3.0f);
        const float r = std::min (b.getWidth(), b.getHeight()) * 0.5f;
        const auto  c = b.getCentre() + juce::Point<float> (0.0f, down ? 1.5f : 0.0f);
        g.setColour (juce::Colour (0x66000000));
        g.fillEllipse (c.x - r, c.y - r + 3.0f, r * 2.0f, r * 2.0f);
        g.setColour (juce::Colour (0xff2c2c3a));
        g.fillEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f);
        const float ri = r * 0.84f;
        g.setGradientFill (juce::ColourGradient (juce::Colour (over ? 0xffffffff : 0xfff2f2f6), c.x - ri * 0.5f, c.y - ri * 0.7f,
                                                 juce::Colour (0xff8a8a98), c.x + ri * 0.6f, c.y + ri * 0.9f, false));
        g.fillEllipse (c.x - ri, c.y - ri, ri * 2.0f, ri * 2.0f);
        g.setColour (juce::Colour (0x55303050));
        g.drawEllipse (c.x - ri * 0.55f, c.y - ri * 0.55f, ri * 1.1f, ri * 1.1f, 1.0f);
    }
};

class DelayCatcherEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit DelayCatcherEditor (DelayCatcherProcessor&);
    ~DelayCatcherEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;

    void timerCallback() override;
    void setupKnob (juce::Slider&, juce::Label&, const juce::String& name,
                    juce::Colour tick, juce::Colour textColour, juce::Colour labelColour);

    DelayCatcherProcessor& proc;
    MoodLook look;

    juce::Slider timeS, modS, clockS, mixS, threshS;
    juce::Label  timeL, modL, clockL, mixL, threshL, randL, hintL;
    PillToggle   syncBtn   { "Time", "Sync" };
    PillToggle   dirBtn    { juce::String (juce::CharPointer_UTF8 ("\xe2\x86\x92")),
                             juce::String (juce::CharPointer_UTF8 ("\xe2\x86\x90")) };
    PillToggle   stereoBtn { "Mono", "Stereo" };
    DiceToggle   diceTime, diceMod, diceClock, diceDir;
    FootButton   randBtn;
    juce::TooltipWindow tooltip { this, 500 };
    bool lastSync = true;

    // attachments last: destroyed before the widgets they point at
    std::unique_ptr<SliderAtt> timeA, modA, clockA, mixA, threshA;
    std::unique_ptr<ButtonAtt> syncA, dirA, stereoA, diceTimeA, diceModA, diceClockA, diceDirA;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DelayCatcherEditor)
};
