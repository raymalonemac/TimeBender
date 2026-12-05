#include "PresetManager.h"

namespace
{
    struct Factory { const char* name; float shift, shuffle, mul, profile; };

    // profile index: 0 Linear 16, 1 MP 1% 16, 2 12-Bit 6-Step, 3 TR 7-Step, 4 Linear 8, 5 8th 6-Step, 6 To Triplet
    // mul index:     0 = 0.5x, 1 = 1x, 2 = 2x, 3 = 4x
    const Factory factoryPresets[] {
        { "Init",                   0.0f,   0.0f, 1, 0 },
        { "Tight +2 ms",            2.0f,   0.0f, 1, 0 },
        { "Laid Back +12 ms",      12.0f,   0.0f, 1, 0 },
        { "Push -8 ms",            -8.0f,   0.0f, 1, 0 },
        { "Swing 54 (SP)",      0.0f,  20.0f, 1, 2 },
        { "Swing 58 (MP)",          0.0f,  32.0f, 1, 1 },
        { "Swing 62 (MP)",          0.0f,  48.0f, 1, 1 },
        { "Swing 66 (TR)",          0.0f,  66.7f, 1, 3 },
        { "Hard Swing 71 (SP)", 0.0f, 100.0f, 1, 2 },
        { "Triplet Feel",           0.0f, 100.0f, 1, 6 },
        { "Lazy 8ths 58",           0.0f,  32.0f, 1, 4 },
        { "Half-Time Clock",        0.0f,   0.0f, 0, 0 },
        { "Double-Time Clock",      0.0f,   0.0f, 2, 0 },
    };

    constexpr const char* kExt = ".timebender";
}

const juce::StringArray& PresetManager::paramIds()
{
    static const juce::StringArray ids { "shift", "shuffle", "mul", "profile" };
    return ids;
}

PresetManager::PresetManager (juce::AudioProcessorValueTreeState& s) : apvts (s)
{
    getFolder().createDirectory();
    refresh();
    currentName = factoryPresets[0].name;

    for (auto& id : paramIds())
        apvts.addParameterListener (id, this);
}

PresetManager::~PresetManager()
{
    for (auto& id : paramIds())
        apvts.removeParameterListener (id, this);
}

int PresetManager::getNumFactory() const { return (int) std::size (factoryPresets); }

juce::File PresetManager::getFolder() const
{
    // macOS: ~/Library/Application Support/TimeBender/Presets
    // Windows: %APPDATA%\TimeBender\Presets
    auto base = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #if JUCE_MAC
    base = base.getChildFile ("Application Support");
   #endif
    return base.getChildFile ("TimeBender").getChildFile ("Presets");
}

void PresetManager::refresh()
{
    userFiles = getFolder().findChildFiles (juce::File::findFiles, false, juce::String ("*") + kExt);

    struct ByName
    {
        static int compareElements (const juce::File& a, const juce::File& b)
        {
            return a.getFileName().compareIgnoreCase (b.getFileName());
        }
    } cmp;
    userFiles.sort (cmp);

    names.clear();
    for (auto& f : factoryPresets) names.add (f.name);
    for (auto& f : userFiles)      names.add (f.getFileNameWithoutExtension());
}

void PresetManager::load (int index)
{
    if (index < 0 || index >= names.size())
        return;

    std::map<juce::String, float> values;

    if (isFactory (index))
    {
        const auto& f = factoryPresets[index];
        values = { { "shift", f.shift }, { "shuffle", f.shuffle }, { "mul", f.mul }, { "profile", f.profile } };
    }
    else
    {
        const auto xml = juce::XmlDocument::parse (userFiles[index - getNumFactory()]);
        if (xml == nullptr)
            return;

        for (auto& id : paramIds())
            if (xml->hasAttribute (id))
                values[id] = (float) xml->getDoubleAttribute (id);
    }

    apply (values);
    currentIndex = index;
    currentName  = names[index];
    dirty = false;
}

void PresetManager::apply (const std::map<juce::String, float>& values)
{
    loading = true;
    for (const auto& [id, v] : values)
    {
        if (auto* p = apvts.getParameter (id))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (p->convertTo0to1 (v));
            p->endChangeGesture();
        }
    }
    loading = false;
}

void PresetManager::next()
{
    const int n = names.size();
    if (n > 0) load (currentIndex < 0 ? 0 : (currentIndex + 1) % n);
}

void PresetManager::previous()
{
    const int n = names.size();
    if (n > 0) load (currentIndex <= 0 ? n - 1 : currentIndex - 1);
}

bool PresetManager::save (const juce::String& name)
{
    const auto clean = juce::File::createLegalFileName (name.trim());
    if (clean.isEmpty())
        return false;

    const auto file = getFolder().getChildFile (clean + kExt);

    juce::XmlElement xml ("TimeBenderPreset");
    xml.setAttribute ("name", name.trim());
    for (auto& id : paramIds())
        xml.setAttribute (id, (double) apvts.getRawParameterValue (id)->load());

    if (! xml.writeTo (file))
        return false;

    refresh();
    currentIndex = getNumFactory() + userFiles.indexOf (file);
    currentName  = names[currentIndex];
    dirty = false;
    return true;
}

bool PresetManager::deleteCurrent()
{
    if (currentIndex < getNumFactory())
        return false;

    if (! userFiles[currentIndex - getNumFactory()].moveToTrash())
        return false;

    refresh();
    currentIndex = -1; // values stay; name shows as modified
    dirty = true;
    return true;
}

void PresetManager::restore (const juce::String& name, bool wasDirty)
{
    refresh();
    currentName  = name.isNotEmpty() ? name : names[0];
    currentIndex = names.indexOf (currentName);
    dirty = wasDirty || currentIndex < 0;
}

void PresetManager::parameterChanged (const juce::String&, float)
{
    if (! loading)
        dirty = true;
}
