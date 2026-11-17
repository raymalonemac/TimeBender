#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <map>

// Factory presets (built in, read-only) + user presets stored as
// ~/Library/Application Support/TimeBender/Presets/*.timebender (XML).
// Presets hold shift / shuffle / mul / profile — not the MIDI port, so one
// calibration can be reused on any interface.
class PresetManager : private juce::AudioProcessorValueTreeState::Listener
{
public:
    explicit PresetManager (juce::AudioProcessorValueTreeState&);
    ~PresetManager() override;

    const juce::StringArray& getNames() const { return names; }
    int  getNumFactory() const;
    bool isFactory (int index) const { return index >= 0 && index < getNumFactory(); }

    int          getCurrentIndex() const { return currentIndex; }
    juce::String getCurrentName() const  { return currentName; }
    bool         isDirty() const         { return dirty.load(); }

    void load (int index);
    void next();
    void previous();
    bool save (const juce::String& name);
    bool deleteCurrent();
    void refresh();
    void restore (const juce::String& name, bool wasDirty);

    juce::File getFolder() const;

    static const juce::StringArray& paramIds();

private:
    void parameterChanged (const juce::String&, float) override;
    void apply (const std::map<juce::String, float>&);

    juce::AudioProcessorValueTreeState& apvts;
    juce::Array<juce::File> userFiles;
    juce::StringArray names;
    int currentIndex = 0;
    juce::String currentName;
    std::atomic<bool> dirty { false }, loading { false };
};
