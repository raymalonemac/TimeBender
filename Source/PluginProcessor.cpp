#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "SwingProfiles.h"

juce::AudioProcessorValueTreeState::ParameterLayout TimeBenderProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;

    p.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { "shift", 1 }, "Shift",
        NormalisableRange<float> (-100.0f, 100.0f, 0.25f), 0.0f,
        AudioParameterFloatAttributes().withLabel ("ms")
            .withStringFromValueFunction ([] (float v, int) { return String (v > 0.0f ? "+" : "") + String (v, 2) + " ms"; })));

    p.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { "shuffle", 1 }, "Shuffle",
        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f,
        AudioParameterFloatAttributes().withLabel ("%")));

    p.push_back (std::make_unique<AudioParameterChoice> (
        ParameterID { "mul", 1 }, "Clock Multiplier", StringArray { "0.5x", "1x", "2x", "4x" }, 1));

    StringArray profileNames;
    for (auto& prof : swing::profiles())
        profileNames.add (prof.name);
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "profile", 1 }, "Shuffle Profile", profileNames, 0));

    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "transport", 1 }, "Send Transport", true));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "active", 1 }, "Clock Active", true));

    return { p.begin(), p.end() };
}

TimeBenderProcessor::TimeBenderProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "TimeBender", createLayout()),
      engine (ClockEngine::Params { apvts.getRawParameterValue ("shift"),
                                    apvts.getRawParameterValue ("shuffle"),
                                    apvts.getRawParameterValue ("mul"),
                                    apvts.getRawParameterValue ("profile"),
                                    apvts.getRawParameterValue ("transport"),
                                    apvts.getRawParameterValue ("active") }),
      presets (apvts)
{
}

bool TimeBenderProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

void TimeBenderProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    for (auto ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, buffer.getNumSamples());

    // Audio passes through untouched — the plugin only reads the host transport.
    bool playing = false;
    double ppq = 0.0, bpm = 120.0;
    uint64_t hostNs = 0;

    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            playing = pos->getIsPlaying();
            if (auto v = pos->getPpqPosition()) ppq = *v; else playing = false;
            if (auto v = pos->getBpm())         bpm = *v;
            if (auto v = pos->getHostTimeNs())  hostNs = *v;
        }
    }

    engine.pushTransport (playing, ppq, bpm, hostNs);
}

juce::AudioProcessorEditor* TimeBenderProcessor::createEditor() { return new TimeBenderEditor (*this); }

void TimeBenderProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("port",        engine.getPortId(),       nullptr);
    state.setProperty ("portName",    engine.getPortName(),     nullptr);
    state.setProperty ("preset",      presets.getCurrentName(), nullptr);
    state.setProperty ("presetDirty", presets.isDirty(),        nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, dest);
}

void TimeBenderProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
    {
        if (! xml->hasTagName (apvts.state.getType()))
            return;

        const auto state = juce::ValueTree::fromXml (*xml);
        apvts.replaceState (state);
        engine.setPort (state.getProperty ("port").toString(), state.getProperty ("portName").toString());
        presets.restore (state.getProperty ("preset").toString(), (bool) state.getProperty ("presetDirty"));
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TimeBenderProcessor();
}
