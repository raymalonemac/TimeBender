#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

namespace ui
{
    const juce::Colour base   { 0xffe3e6eb };
    const juce::Colour base2  { 0xffd9dde3 };
    const juce::Colour hi     { 0xffffffff };
    const juce::Colour lo     { 0xffb9bfc9 };
    const juce::Colour ink    { 0xff262a31 };
    const juce::Colour ink2   { 0xff4a505b };
    const juce::Colour dim    { 0xff6a717d };
    const juce::Colour amber  { 0xffb07a12 }; // offset accent
    const juce::Colour blue   { 0xff3b5b9a }; // groove accent
    const juce::Colour green  { 0xff5fae6e };
    const juce::Colour red    { 0xffb5432f };

    juce::Font mono (float h, bool bold = false);
    juce::Font sans (float h, bool bold = true, float kerning = 0.0f);

    juce::Path rounded (juce::Rectangle<float>, float radius);
    void raised (juce::Graphics&, const juce::Path&, float depth = 6.0f, juce::Colour fill = base);
    void inset  (juce::Graphics&, const juce::Path&, float depth = 4.0f, juce::Colour fill = base2);
    void tag (juce::Graphics&, const juce::String&, juce::Rectangle<float>, juce::Colour,
              float size = 11.0f, juce::Justification = juce::Justification::centredLeft);
    void pane (juce::Graphics&, juce::Rectangle<float>, juce::Colour accent, const juce::String& title);
}

//==============================================================================
class SoftLookAndFeel : public juce::LookAndFeel_V4
{
public:
    SoftLookAndFeel();
    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return ui::mono (14.0f); }
    juce::Font getPopupMenuFont() override                { return ui::mono (14.0f); }
    void drawPopupMenuBackground (juce::Graphics&, int, int) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
};

//==============================================================================
class IconButton : public juce::Button
{
public:
    enum class Icon { menu, prev, next, minus, plus };
    IconButton (Icon i, juce::Colour c) : juce::Button ({}), icon (i), colour (c) {}
    void paintButton (juce::Graphics&, bool over, bool down) override;
private:
    Icon icon;
    juce::Colour colour;
};

//==============================================================================
// Fader that travels on a 45° diagonal, bottom (min) to top (max).
// Drag the thumb for relative moves (Shift = fine), click the rail to jump,
// scroll for single steps, double-click to reset.
class DiagonalFader : public juce::Component
{
public:
    // mirrored = rail runs bottom-right (min) to top-left (max); two faders, one mirrored, form a V.
    DiagonalFader (juce::RangedAudioParameter&, juce::Colour, bool bipolar, bool mirrored, juce::String minLabel, juce::String maxLabel);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

private:
    juce::Line<float> rail() const;
    float project (juce::Point<float>) const;
    float norm() const { return param.convertTo0to1 (value); }
    void setNorm (float);

    juce::RangedAudioParameter& param;
    juce::Colour colour;
    bool bipolar, mirrored;
    juce::String minLabel, maxLabel;
    float value = 0.0f, dragStartNorm = 0.0f;
    bool relativeDrag = false;
    juce::ParameterAttachment attachment; // keep last
};

//==============================================================================
class OffsetPane : public juce::Component
{
public:
    void set (double ms, const juce::String& rate);
    void paint (juce::Graphics&) override;
private:
    double ms = 1.0e9;
    juce::String rate;
};

class GroovePane : public juce::Component
{
public:
    void set (double ratio, double pairLen, const juce::String& feel, const std::vector<double>& steps);
    void paint (juce::Graphics&) override;
private:
    double ratio = -1.0, pairLen = 0.5;
    juce::String feel;
    std::vector<double> steps;
};

class TelemetryStrip : public juce::Component
{
public:
    struct State
    {
        juce::String link; bool linkOk = false;
        bool running = false; double bpm = 0.0; int beat = 0;
        bool clockOn = true, transportOn = true;
        bool operator!= (const State& o) const
        {
            return link != o.link || linkOk != o.linkOk || running != o.running || std::abs (bpm - o.bpm) > 0.01
                || beat != o.beat || clockOn != o.clockOn || transportOn != o.transportOn;
        }
    };
    void set (const State& s) { if (s != state) { state = s; repaint(); } }
    void paint (juce::Graphics&) override;
private:
    State state;
};

//==============================================================================
class MainContent : public juce::Component,
                    private juce::Timer
{
public:
    static constexpr int W = 560, H = 700;

    explicit MainContent (TimeBenderProcessor&);
    ~MainContent() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void rebuildPorts();
    void refreshPresetBox (bool force);
    void showMenu();
    void nudgeOffset (float deltaMs);
    void toggleParam (const juce::String& id);
    void askUser (const juce::String& title, const juce::String& message, const juce::String& okText,
                  bool withName, const juce::String& defaultName, std::function<void (juce::String)> onOk);

    TimeBenderProcessor& proc;
    SoftLookAndFeel lnf;

    OffsetPane offsetPane;
    GroovePane groovePane;
    TelemetryStrip telemetry;
    DiagonalFader offsetFader, grooveFader;

    juce::ComboBox portBox, presetBox, rateBox, feelBox;
    IconButton menuButton  { IconButton::Icon::menu,  ui::ink2 },
               prevButton  { IconButton::Icon::prev,  ui::ink2 },
               nextButton  { IconButton::Icon::next,  ui::ink2 },
               minusButton { IconButton::Icon::minus, ui::amber },
               plusButton  { IconButton::Icon::plus,  ui::amber };
    juce::TextButton storeButton { "Store" }, purgeButton { "Purge" };

    using ComboAtt = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    std::unique_ptr<ComboAtt> rateAtt, feelAtt;

    std::unique_ptr<juce::AlertWindow> alert;

    juce::StringArray portIds, portNames;
    juce::String portSignature, presetSignature;
    int timerTicks = 0;
    bool live = false;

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
