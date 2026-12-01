#include "PluginProcessor.h"
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;

APVTS::ParameterLayout DelayCatcherProcessor::createLayout()
{
    using juce::ParameterID;
    APVTS::ParameterLayout l;
    l.add (std::make_unique<juce::AudioParameterFloat> (ParameterID { "time", 1 }, "Time",
           juce::NormalisableRange<float> (1.0f, 2600.0f, 0.1f), 1700.0f));
    l.add (std::make_unique<juce::AudioParameterBool>  (ParameterID { "sync", 1 }, "Sync", true));
    l.add (std::make_unique<juce::AudioParameterBool>  (ParameterID { "reverse", 1 }, "Reverse", false));
    l.add (std::make_unique<juce::AudioParameterFloat> (ParameterID { "mod", 1 }, "Mod",
           juce::NormalisableRange<float> (-24.0f, 24.0f, 0.01f), 12.0f));
    l.add (std::make_unique<juce::AudioParameterInt>   (ParameterID { "clock", 1 }, "Clock", 0, 10, 9));
    l.add (std::make_unique<juce::AudioParameterFloat> (ParameterID { "mix", 1 }, "Mix",
           juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.5f));
    l.add (std::make_unique<juce::AudioParameterBool>  (ParameterID { "stereo", 1 }, "Stereo", true));
    l.add (std::make_unique<juce::AudioParameterFloat> (ParameterID { "threshold", 1 }, "Random Threshold",
           juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f, 0.5f), 1.0f));
    l.add (std::make_unique<juce::AudioParameterBool>  (ParameterID { "rndTime", 1 },  "Random: Time", true));
    l.add (std::make_unique<juce::AudioParameterBool>  (ParameterID { "rndMod", 1 },   "Random: Mod", true));
    l.add (std::make_unique<juce::AudioParameterBool>  (ParameterID { "rndClock", 1 }, "Random: Clock", true));
    l.add (std::make_unique<juce::AudioParameterBool>  (ParameterID { "rndDir", 1 },   "Random: Direction", true));
    return l;
}

DelayCatcherProcessor::DelayCatcherProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "DelayCatcher", createLayout())
{
    startTimerHz (60);
}

bool DelayCatcherProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    return (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo())
           && out == l.getMainInputChannelSet();
}

void DelayCatcherProcessor::prepareToPlay (double sampleRate, int)
{
    engine.prepare (sampleRate);
}

void DelayCatcherProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, n);

    dc::Params p;
    p.sync      = get ("sync") > 0.5f;
    p.time      = get ("time");
    p.reverse   = get ("reverse") > 0.5f;
    p.modSemis  = get ("mod");
    p.clock     = (int) std::round (get ("clock"));
    p.mix       = get ("mix");
    p.stereo    = get ("stereo") > 0.5f;
    p.threshold = get ("threshold");

    bool playing = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto bpm = pos->getBpm()) p.bpm = *bpm;
            playing = pos->getIsPlaying();
        }
    if (playing && ! wasPlaying) engine.restartPositions();
    wasPlaying = playing;

    float* l = buffer.getWritePointer (0);
    float* r = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    engine.process (l, r, n, p);

    if (engine.consumeTrigger()) randomRequested.store (true);
}

void DelayCatcherProcessor::timerCallback()
{
    if (randomRequested.exchange (false)) doRandomise();
}

void DelayCatcherProcessor::doRandomise()
{
    auto setRaw = [this] (const char* id, float v)
    {
        if (auto* prm = apvts.getParameter (id))
        {
            prm->beginChangeGesture();
            prm->setValueNotifyingHost (prm->convertTo0to1 (v));
            prm->endChangeGesture();
        }
    };
    if (get ("rndTime")  > 0.5f) setRaw ("time",    rng.nextFloat() * 2600.0f);
    if (get ("rndClock") > 0.5f) setRaw ("clock",   (float) rng.nextInt (10));        // 0..9, as in the original
    if (get ("rndMod")   > 0.5f) setRaw ("mod",     (float) (rng.nextInt (49) - 24)); // whole semitones
    if (get ("rndDir")   > 0.5f) setRaw ("reverse", rng.nextBool() ? 1.0f : 0.0f);
}

void DelayCatcherProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, dest);
}

void DelayCatcherProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* DelayCatcherProcessor::createEditor()
{
    return new DelayCatcherEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DelayCatcherProcessor();
}
