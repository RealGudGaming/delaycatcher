#pragma once
#include <JuceHeader.h>
#include "DelayCatcherEngine.h"

class DelayCatcherProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    DelayCatcherProcessor();
    ~DelayCatcherProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 16.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // Called from the UI button; the actual randomising happens on the message thread.
    void requestRandomise() { randomRequested.store (true); }

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void timerCallback() override;
    void doRandomise();
    float get (const char* id) const { return apvts.getRawParameterValue (id)->load(); }

    dc::SlipEngine engine;
    std::atomic<bool> randomRequested { false };
    bool wasPlaying = false;
    juce::Random rng;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DelayCatcherProcessor)
};
