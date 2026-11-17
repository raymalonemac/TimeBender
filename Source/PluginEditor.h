#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

namespace ui
{
    const juce::Colour background { 0xff2b2c2e };
    const juce::Colour panel      { 0xff0a0f0b };
    const juce::Colour control    { 0xff353738 };
    const juce::Colour text       { 0xffdadedb };
    const juce::Colour dim        { 0xff7f877f };
    const juce::Colour accent     { 0xff2ee6d6 }; // teal — change these two lines to re-theme
    const juce::Colour accentDim  { 0xff0f4a46 };
    const juce::Colour warn       { 0xffff6b5e };

    inline juce::Font font (float h, bool bold = false)
    {
        return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain));
    }
}

//==============================================================================
class ClockLookAndFeel : public juce::LookAndFeel_V4
{
public:
    ClockLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override       { return ui::font (14.0f); }
    juce::Font getPopupMenuFont() override                      { return ui::font (14.0f); }
    juce::Font getTextButtonFont (juce::TextButton&, int) override { return ui::font (13.0f); }
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
};

//==============================================================================
class IconButton : public juce::Button
{
public:
    enum class Icon { menu, prev, next, minus, plus };
    explicit IconButton (Icon i) : juce::Button ({}), icon (i) {}
    void paintButton (juce::Graphics&, bool over, bool down) override;
private:
    Icon icon;
};

//==============================================================================
class DisplayPanel : public juce::Component
{
public:
    struct State
    {
        double shiftMs = 0.0, ratio = 0.5, pairLen = 0.5, bpm = 120.0;
        std::vector<double> steps;
        bool running = false, beat = false, portOk = false;
        juce::String portLabel;
    };

    void setState (State s) { state = std::move (s); repaint(); }
    void paint (juce::Graphics&) override;

private:
    void drawShift   (juce::Graphics&, juce::Rectangle<float>);
    void drawShuffle (juce::Graphics&, juce::Rectangle<float>);
    static void drawMarker (juce::Graphics&, float x, float yCentre, float height);
    State state;
};

//==============================================================================
class MainContent : public juce::Component,
                    private juce::Timer
{
public:
    static constexpr int W = 520, H = 490;

    explicit MainContent (TimeBenderProcessor&);
    ~MainContent() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void rebuildPorts();
    void refreshPresetBox (bool force);
    void showMenu();
    void nudgeShift (float deltaMs);
    void toggleParam (const juce::String& id);
    void askUser (const juce::String& title, const juce::String& message, const juce::String& okText,
                  bool withName, const juce::String& defaultName, std::function<void (juce::String)> onOk);

    TimeBenderProcessor& proc;
    ClockLookAndFeel lnf;

    DisplayPanel display;
    juce::ComboBox portBox, presetBox, mulBox, profileBox;
    IconButton menuButton { IconButton::Icon::menu }, prevButton { IconButton::Icon::prev },
               nextButton { IconButton::Icon::next }, minusButton { IconButton::Icon::minus },
               plusButton { IconButton::Icon::plus };
    juce::TextButton saveButton { "Save" }, deleteButton { "Delete" };
    juce::Slider shiftKnob, shuffleKnob;

    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAtt  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    std::unique_ptr<SliderAtt> shiftAtt, shuffleAtt;
    std::unique_ptr<ComboAtt>  mulAtt, profileAtt;

    std::unique_ptr<juce::AlertWindow> alert;

    juce::StringArray portIds, portNames;
    juce::String portSignature, presetSignature;
    int timerTicks = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainContent)
};

//==============================================================================
class TimeBenderEditor : public juce::AudioProcessorEditor
{
public:
    explicit TimeBenderEditor (TimeBenderProcessor&);
    void resized() override;
private:
    MainContent content;
};
