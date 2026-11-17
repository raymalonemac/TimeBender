#include "PluginEditor.h"
#include "SwingProfiles.h"

//==============================================================================
// Look and feel
ClockLookAndFeel::ClockLookAndFeel()
{
    setColour (juce::ComboBox::textColourId,                    ui::text);
    setColour (juce::ComboBox::backgroundColourId,              ui::control);
    setColour (juce::ComboBox::outlineColourId,                 juce::Colours::transparentBlack);
    setColour (juce::PopupMenu::backgroundColourId,             juce::Colour (0xff1c1e1d));
    setColour (juce::PopupMenu::textColourId,                   ui::text);
    setColour (juce::PopupMenu::headerTextColourId,             ui::dim);
    setColour (juce::PopupMenu::highlightedBackgroundColourId,  ui::accentDim);
    setColour (juce::PopupMenu::highlightedTextColourId,        ui::accent);
    setColour (juce::TextButton::buttonColourId,                ui::control);
    setColour (juce::TextButton::textColourOffId,               ui::text);
    setColour (juce::TextButton::textColourOnId,                ui::accent);
    setColour (juce::AlertWindow::backgroundColourId,           juce::Colour (0xff1c1e1d));
    setColour (juce::AlertWindow::textColourId,                 ui::text);
    setColour (juce::AlertWindow::outlineColourId,              ui::accentDim);
    setColour (juce::TextEditor::backgroundColourId,            ui::control);
    setColour (juce::TextEditor::textColourId,                  ui::text);
    setColour (juce::TextEditor::outlineColourId,               juce::Colours::white.withAlpha (0.1f));
    setColour (juce::TextEditor::focusedOutlineColourId,        ui::accent);
    setColour (juce::TextEditor::highlightColourId,             ui::accentDim);
    setColour (juce::CaretComponent::caretColourId,             ui::accent);
    setColour (juce::Label::textColourId,                       ui::text);
}

void ClockLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h,
                                         float pos, float startAngle, float endAngle, juce::Slider& s)
{
    using namespace juce;
    const auto area = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (6.0f);
    const float d = jmin (area.getWidth(), area.getHeight());
    const float r = d * 0.5f;
    const auto c = area.getCentre();
    const auto body = Rectangle<float> (d, d).withCentre (c);

    // drop shadow + body
    g.setColour (Colours::black.withAlpha (0.45f));
    g.fillEllipse (body.translated (0.0f, 4.0f).expanded (2.0f));
    g.setGradientFill (ColourGradient (Colour (0xff1b1e1b), c.x, c.y - r, Colour (0xff040504), c.x, c.y + r, false));
    g.fillEllipse (body);
    g.setColour (Colour (0xff3b3f3b));
    g.drawEllipse (body.reduced (0.75f), 1.5f);

    // value arc (bipolar knobs fill from 12 o'clock)
    const bool bipolar = (bool) s.getProperties()["bipolar"];
    const float angle = startAngle + pos * (endAngle - startAngle);
    const float from  = bipolar ? (startAngle + endAngle) * 0.5f : startAngle;
    const float arcR  = r - 9.0f;

    if (std::abs (angle - from) > 0.001f)
    {
        Path arc;
        arc.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, jmin (from, angle), jmax (from, angle), true);
        g.setColour (ui::accentDim);
        g.strokePath (arc, PathStrokeType (10.0f, PathStrokeType::curved, PathStrokeType::butt));
    }

    // pointer with glow
    const auto p1 = c.getPointOnCircumference (r * 0.12f, angle);
    const auto p2 = c.getPointOnCircumference (r - 14.0f, angle);
    g.setColour (ui::accent.withAlpha (0.18f));
    g.drawLine ({ p1, p2 }, 8.0f);
    g.setColour (ui::accent);
    g.drawLine ({ p1, p2 }, 2.5f);
}

void ClockLookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    using namespace juce;
    const auto r = Rectangle<float> (0.0f, 0.0f, (float) w, (float) h).reduced (0.5f);
    g.setColour (ui::control.brighter (box.isMouseOver (true) ? 0.08f : 0.0f));
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (Colours::white.withAlpha (box.hasKeyboardFocus (false) ? 0.18f : 0.07f));
    g.drawRoundedRectangle (r, 6.0f, 1.0f);

    const float cx = (float) w - 15.0f, cy = (float) h * 0.5f;
    Path p;
    p.startNewSubPath (cx - 4.0f, cy - 2.0f); p.lineTo (cx, cy - 6.0f); p.lineTo (cx + 4.0f, cy - 2.0f);
    p.startNewSubPath (cx - 4.0f, cy + 2.0f); p.lineTo (cx, cy + 6.0f); p.lineTo (cx + 4.0f, cy + 2.0f);
    g.setColour (ui::text.withAlpha (box.isEnabled() ? 0.8f : 0.3f));
    g.strokePath (p, PathStrokeType (1.5f, PathStrokeType::curved, PathStrokeType::rounded));
}

void ClockLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (8, 1, box.getWidth() - 30, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
}

void ClockLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    const auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (ui::control.brighter (down ? 0.25f : over ? 0.12f : 0.0f).withMultipliedAlpha (b.isEnabled() ? 1.0f : 0.5f));
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (juce::Colours::white.withAlpha (0.07f));
    g.drawRoundedRectangle (r, 6.0f, 1.0f);
}

//==============================================================================
void IconButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    using namespace juce;
    const auto r = getLocalBounds().toFloat().reduced (0.5f);

    if (icon != Icon::menu)
    {
        g.setColour (ui::control.brighter (down ? 0.25f : over ? 0.12f : 0.0f));
        g.fillRoundedRectangle (r, 6.0f);
    }

    const auto c = r.getCentre();
    Path p;
    switch (icon)
    {
        case Icon::menu:  p.startNewSubPath (c.x - 11, c.y - 4); p.lineTo (c.x + 11, c.y - 4);
                          p.startNewSubPath (c.x - 11, c.y + 4); p.lineTo (c.x + 11, c.y + 4); break;
        case Icon::prev:  p.startNewSubPath (c.x + 3, c.y - 6); p.lineTo (c.x - 3, c.y); p.lineTo (c.x + 3, c.y + 6); break;
        case Icon::next:  p.startNewSubPath (c.x - 3, c.y - 6); p.lineTo (c.x + 3, c.y); p.lineTo (c.x - 3, c.y + 6); break;
        case Icon::minus: p.startNewSubPath (c.x - 6, c.y); p.lineTo (c.x + 6, c.y); break;
        case Icon::plus:  p.startNewSubPath (c.x - 6, c.y); p.lineTo (c.x + 6, c.y);
                          p.startNewSubPath (c.x, c.y - 6); p.lineTo (c.x, c.y + 6); break;
    }

    g.setColour (over || down ? ui::accent : ui::text);
    g.strokePath (p, PathStrokeType (icon == Icon::menu ? 2.5f : 2.0f, PathStrokeType::curved, PathStrokeType::rounded));
}

//==============================================================================
// Display
void DisplayPanel::drawMarker (juce::Graphics& g, float x, float yCentre, float height)
{
    g.setColour (ui::accent.withAlpha (0.22f));
    g.fillRect (juce::Rectangle<float> (7.0f, height + 6.0f).withCentre ({ x, yCentre }));
    g.setColour (ui::accent);
    g.fillRect (juce::Rectangle<float> (2.0f, height).withCentre ({ x, yCentre }));
}

void DisplayPanel::paint (juce::Graphics& g)
{
    using namespace juce;
    const auto b = getLocalBounds().toFloat();
    g.setColour (ui::panel);
    g.fillRoundedRectangle (b, 14.0f);
    g.setColour (Colours::white.withAlpha (0.05f));
    g.drawRoundedRectangle (b.reduced (0.5f), 14.0f, 1.0f);

    // status row
    const auto led = Rectangle<float> (8.0f, 8.0f).withCentre ({ 20.0f, 16.0f });
    if (state.running && state.beat)
    {
        g.setColour (ui::accent.withAlpha (0.3f));
        g.fillEllipse (led.expanded (3.0f));
    }
    g.setColour (state.running ? (state.beat ? ui::accent : ui::accentDim.brighter (0.4f)) : ui::dim.withAlpha (0.5f));
    g.fillEllipse (led);

    g.setFont (ui::font (11.5f));
    g.setColour (ui::dim);
    g.drawText (state.running ? String (state.bpm, 2) + " BPM" : String ("stopped"),
                Rectangle<float> (30.0f, 8.0f, 140.0f, 16.0f), Justification::centredLeft);

    g.setColour (state.portOk ? ui::dim : ui::warn);
    g.drawText (state.portOk ? state.portLabel : (state.portLabel.isEmpty() ? String ("no port") : state.portLabel + "  offline"),
                Rectangle<float> (b.getWidth() - 236.0f, 8.0f, 220.0f, 16.0f), Justification::centredRight, true);

    const float half = b.getWidth() * 0.5f;
    drawShift   (g, { 0.0f, 28.0f, half, 96.0f });
    drawShuffle (g, { half, 28.0f, half, 96.0f });

    g.setColour (Colours::white.withAlpha (0.06f));
    g.fillRect (Rectangle<float> (half - 0.5f, 34.0f, 1.0f, b.getHeight() - 48.0f));

    // "mul" caption sits between the nudge buttons (see MainContent::resized)
    g.setColour (ui::text);
    g.setFont (ui::font (15.0f));
    g.drawText ("mul", Rectangle<float> (58.0f, 130.0f, 36.0f, 30.0f), Justification::centred);
}

void DisplayPanel::drawShift (juce::Graphics& g, juce::Rectangle<float> a)
{
    using namespace juce;
    const double v = state.shiftMs;
    g.setColour (ui::text);
    g.setFont (ui::font (18.0f, true));
    g.drawText ((v >= 0.0 ? "+" : "-") + String (std::abs (v), 2) + "ms",
                a.withHeight (26.0f), Justification::centred);

    const float y  = a.getY() + 56.0f;
    const float x0 = a.getX() + 24.0f, x1 = a.getRight() - 24.0f, c = (x0 + x1) * 0.5f;
    const double range = std::abs (v) <= 25.0 ? 25.0 : 100.0;

    g.setColour (ui::text.withAlpha (0.45f));
    g.fillRect (Rectangle<float> (x0, y - 0.5f, x1 - x0, 1.0f));
    g.setColour (ui::text.withAlpha (0.8f));
    g.fillRect (Rectangle<float> (1.5f, 32.0f).withCentre ({ c, y }));
    g.setColour (ui::text.withAlpha (0.3f));
    for (float f : { -0.5f, 0.5f })
        g.fillRect (Rectangle<float> (1.0f, 12.0f).withCentre ({ c + f * (x1 - c), y }));

    g.setColour (ui::dim);
    g.setFont (ui::font (10.0f));
    g.drawText ("-" + String ((int) range), Rectangle<float> (x0 - 4.0f, y + 10.0f, 30.0f, 12.0f), Justification::centredLeft);
    g.drawText ("+" + String ((int) range), Rectangle<float> (x1 - 26.0f, y + 10.0f, 30.0f, 12.0f), Justification::centredRight);

    drawMarker (g, c + (float) (v / range) * (x1 - c), y, 26.0f);
}

void DisplayPanel::drawShuffle (juce::Graphics& g, juce::Rectangle<float> a)
{
    using namespace juce;
    g.setColour (ui::text);
    g.setFont (ui::font (18.0f, true));
    g.drawText (String (state.ratio * 100.0, 1) + "%  " + (state.pairLen > 0.75 ? "8ths" : "16ths"),
                a.withHeight (26.0f), Justification::centred);

    const float y  = a.getY() + 56.0f;
    const float x0 = a.getX() + 24.0f, x1 = a.getRight() - 24.0f;
    const auto xFor = [&] (double ratio) { return x0 + (float) ratio * (x1 - x0); };
    const auto bar = Rectangle<float> (x0, y - 15.0f, x1 - x0, 30.0f);

    // fill from straight (50 %) to current ratio
    const float mid = xFor (0.5), cur = xFor (state.ratio);
    g.setColour (ui::accentDim.withAlpha (0.85f));
    g.fillRect (Rectangle<float> (jmin (mid, cur), bar.getY(), std::abs (cur - mid), bar.getHeight()));

    g.setColour (ui::text.withAlpha (0.35f));
    g.drawRect (bar, 1.0f);
    g.setColour (ui::text.withAlpha (0.8f));
    g.fillRect (Rectangle<float> (1.5f, 36.0f).withCentre ({ mid, y }));

    // triplet reference + stepped-profile positions
    g.setColour (ui::text.withAlpha (0.35f));
    g.fillRect (Rectangle<float> (1.0f, 8.0f).withCentre ({ xFor (2.0 / 3.0), bar.getY() + 4.0f }));
    g.setColour (ui::accent.withAlpha (0.45f));
    for (auto s : state.steps)
        g.fillRect (Rectangle<float> (1.0f, 6.0f).withCentre ({ xFor (s), bar.getBottom() - 3.0f }));

    g.setColour (ui::dim);
    g.setFont (ui::font (10.0f));
    g.drawText ("straight", Rectangle<float> (mid - 40.0f, y + 16.0f, 80.0f, 12.0f), Justification::centred);

    drawMarker (g, cur, y, 26.0f);
}

//==============================================================================
// Main content (fixed 520x490 layout, scaled by the editor)
MainContent::MainContent (TimeBenderProcessor& p) : proc (p)
{
    setLookAndFeel (&lnf);

    addAndMakeVisible (display);
    display.setInterceptsMouseClicks (false, false);

    for (auto* c : std::initializer_list<juce::Component*> { &portBox, &presetBox, &mulBox, &profileBox,
                                                              &menuButton, &prevButton, &nextButton,
                                                              &minusButton, &plusButton, &saveButton, &deleteButton })
        addAndMakeVisible (c);

    // parameters
    if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter ("mul")))
        mulBox.addItemList (c->choices, 1);
    if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter ("profile")))
        profileBox.addItemList (c->choices, 1);
    mulAtt     = std::make_unique<ComboAtt> (proc.apvts, "mul", mulBox);
    profileAtt = std::make_unique<ComboAtt> (proc.apvts, "profile", profileBox);

    for (auto* k : { &shiftKnob, &shuffleKnob })
    {
        k->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k->setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        k->setRotaryParameters (juce::MathConstants<float>::pi * 1.2f, juce::MathConstants<float>::pi * 2.8f, true);
        k->setMouseDragSensitivity (500);
        addAndMakeVisible (k);
    }
    shiftKnob.getProperties().set ("bipolar", true);
    shiftAtt   = std::make_unique<SliderAtt> (proc.apvts, "shift", shiftKnob);
    shuffleAtt = std::make_unique<SliderAtt> (proc.apvts, "shuffle", shuffleKnob);
    shiftKnob.setDoubleClickReturnValue (true, 0.0);
    shuffleKnob.setDoubleClickReturnValue (true, 0.0);

    // 0.25 ms nudges (hold to repeat)
    minusButton.setRepeatSpeed (350, 60);
    plusButton.setRepeatSpeed (350, 60);
    minusButton.onClick = [this] { nudgeShift (-0.25f); };
    plusButton.onClick  = [this] { nudgeShift (0.25f); };

    // ports
    portBox.setTextWhenNothingSelected ("Select MIDI port...");
    portBox.onChange = [this]
    {
        const int i = portBox.getSelectedId() - 1;
        if (i >= 0 && i < portIds.size() && portIds[i] != proc.engine.getPortId())
            proc.engine.setPort (portIds[i], portNames[i]);
    };

    // presets
    presetBox.onChange = [this]
    {
        if (const int id = presetBox.getSelectedId(); id > 0)
        {
            proc.presets.load (id - 1);
            refreshPresetBox (true);
        }
    };
    prevButton.onClick = [this] { proc.presets.previous(); refreshPresetBox (true); };
    nextButton.onClick = [this] { proc.presets.next();     refreshPresetBox (true); };

    saveButton.onClick = [this]
    {
        auto& pm = proc.presets;
        const auto suggestion = pm.isFactory (pm.getCurrentIndex()) ? pm.getCurrentName() + " copy" : pm.getCurrentName();
        askUser ("Save preset", "Name", "Save", true, suggestion, [this] (juce::String name)
        {
            if (name.isNotEmpty())
                proc.presets.save (name);
            refreshPresetBox (true);
        });
    };

    deleteButton.onClick = [this]
    {
        askUser ("Delete preset", "Move \"" + proc.presets.getCurrentName() + "\" to the Trash?", "Delete", false, {},
                 [this] (juce::String)
                 {
                     proc.presets.deleteCurrent();
                     refreshPresetBox (true);
                 });
    };

    menuButton.onClick = [this] { showMenu(); };

    rebuildPorts();
    refreshPresetBox (true);
    setSize (W, H);
    startTimerHz (30);
}

MainContent::~MainContent()
{
    stopTimer();
    if (alert != nullptr)
        alert->setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void MainContent::paint (juce::Graphics& g)
{
    using namespace juce;
    g.fillAll (ui::background);

    // logo: clock face with an offset hand
    const auto logo = Rectangle<float> (18.0f, 16.0f, 30.0f, 30.0f);
    const auto c = logo.getCentre();
    g.setColour (ui::text);
    g.drawEllipse (logo.reduced (1.5f), 2.0f);
    g.drawLine ({ c, c.getPointOnCircumference (9.0f, 0.0f) }, 2.0f);
    g.setColour (ui::accent);
    g.drawLine ({ c, c.getPointOnCircumference (11.0f, MathConstants<float>::pi * 0.28f) }, 2.0f);
    g.fillEllipse (Rectangle<float> (4.0f, 4.0f).withCentre (c));

    // knob captions + divider
    g.setColour (ui::text);
    g.setFont (ui::font (16.0f));
    g.drawText ("shift",   Rectangle<float> (30.0f, 288.0f, 220.0f, 22.0f), Justification::centred);
    g.drawText ("shuffle", Rectangle<float> (270.0f, 288.0f, 220.0f, 22.0f), Justification::centred);
    g.setColour (Colours::white.withAlpha (0.1f));
    g.fillRect (Rectangle<float> (259.5f, 292.0f, 1.0f, 180.0f));
}

void MainContent::resized()
{
    portBox.setBounds    (140, 16, 240, 30);
    menuButton.setBounds (468, 16, 34, 30);

    prevButton.setBounds   (18, 58, 30, 28);
    presetBox.setBounds    (52, 58, 310, 28);
    nextButton.setBounds   (366, 58, 30, 28);
    saveButton.setBounds   (402, 58, 48, 28);
    deleteButton.setBounds (454, 58, 48, 28);

    display.setBounds (18, 96, 484, 176);
    const int dx = 18, dy = 96; // display origin — keep in sync with DisplayPanel::paint
    minusButton.setBounds (dx + 22,  dy + 130, 30, 30);
    mulBox.setBounds      (dx + 96,  dy + 130, 76, 30);
    plusButton.setBounds  (dx + 190, dy + 130, 30, 30);
    profileBox.setBounds  (dx + 286, dy + 130, 154, 30);

    shiftKnob.setBounds   (65, 316, 150, 150);
    shuffleKnob.setBounds (305, 316, 150, 150);
}

void MainContent::timerCallback()
{
    const auto st = proc.engine.getStatus();
    const int profile = (int) proc.apvts.getRawParameterValue ("profile")->load();
    const auto& prof = swing::get (profile);

    DisplayPanel::State s;
    s.shiftMs   = proc.apvts.getRawParameterValue ("shift")->load();
    s.ratio     = swing::ratioFor (profile, proc.apvts.getRawParameterValue ("shuffle")->load() / 100.0);
    s.pairLen   = prof.pairLen;
    s.steps     = prof.table;
    s.running   = st.running;
    s.bpm       = st.bpm;
    s.beat      = st.running && st.ticksPerQuarter > 0
                  && (st.ticks % (uint32_t) st.ticksPerQuarter) < (uint32_t) juce::jmax (1, st.ticksPerQuarter / 4);
    s.portOk    = proc.engine.isPortConnected();
    s.portLabel = proc.engine.getPortName();
    display.setState (std::move (s));

    if (++timerTicks % 60 == 0)
        rebuildPorts();

    refreshPresetBox (false);
}

void MainContent::rebuildPorts()
{
    const auto ports   = ClockEngine::listPorts();
    const auto current = proc.engine.getPortId();

    juce::String sig = current + "|" + juce::String ((int) proc.engine.isPortConnected());
    for (auto& pt : ports)
        sig << "|" << pt.id << pt.name;
    if (sig == portSignature)
        return;
    portSignature = sig;

    portIds.clear();
    portNames.clear();
    portIds.add (ClockEngine::virtualPortId);
    portNames.add ("Virtual: " + proc.engine.getVirtualPortName());
    for (auto& pt : ports)
    {
        portIds.add (pt.id);
        portNames.add (pt.name);
    }
    if (current.isNotEmpty() && ! portIds.contains (current))
    {
        portIds.add (current);
        portNames.add (proc.engine.getPortName() + " (offline)");
    }

    portBox.clear (juce::dontSendNotification);
    for (int i = 0; i < portNames.size(); ++i)
        portBox.addItem (portNames[i], i + 1);

    if (const int sel = portIds.indexOf (current); sel >= 0)
        portBox.setSelectedId (sel + 1, juce::dontSendNotification);
}

void MainContent::refreshPresetBox (bool force)
{
    auto& pm = proc.presets;
    const auto& names = pm.getNames();
    const auto sig = names.joinIntoString ("\n") + "#" + juce::String (pm.getCurrentIndex())
                     + pm.getCurrentName() + (pm.isDirty() ? "*" : "");
    if (! force && sig == presetSignature)
        return;
    presetSignature = sig;

    presetBox.clear (juce::dontSendNotification);
    presetBox.addSectionHeading ("Factory");
    for (int i = 0; i < names.size(); ++i)
    {
        if (i == pm.getNumFactory())
            presetBox.addSectionHeading ("User");
        presetBox.addItem (names[i], i + 1);
    }

    if (pm.getCurrentIndex() >= 0 && ! pm.isDirty())
        presetBox.setSelectedId (pm.getCurrentIndex() + 1, juce::dontSendNotification);
    else
        presetBox.setText (pm.getCurrentName() + (pm.isDirty() ? " *" : ""), juce::dontSendNotification);

    deleteButton.setEnabled (pm.getCurrentIndex() >= pm.getNumFactory());
}

void MainContent::nudgeShift (float deltaMs)
{
    if (auto* p = proc.apvts.getParameter ("shift"))
    {
        const float v = proc.apvts.getRawParameterValue ("shift")->load() + deltaMs;
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (juce::jlimit (-100.0f, 100.0f, v)));
        p->endChangeGesture();
    }
}

void MainContent::toggleParam (const juce::String& id)
{
    if (auto* p = proc.apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->getValue() > 0.5f ? 0.0f : 1.0f);
        p->endChangeGesture();
    }
}

void MainContent::showMenu()
{
    const bool transport = proc.apvts.getRawParameterValue ("transport")->load() > 0.5f;
    const bool active    = proc.apvts.getRawParameterValue ("active")->load() > 0.5f;

    juce::PopupMenu m;
    m.setLookAndFeel (&lnf);
    m.addItem (1, "Clock output active", true, active);
    m.addItem (2, "Send Start / Stop / Song Position", true, transport);
    m.addSeparator();
    m.addItem (3, "Rescan MIDI ports");
    m.addItem (4, "Show presets folder");
    m.addSeparator();
    m.addItem (5, "Virtual port: " + proc.engine.getVirtualPortName(), false, false);

    juce::Component::SafePointer<MainContent> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&menuButton), [safe] (int r)
    {
        if (safe == nullptr) return;
        switch (r)
        {
            case 1: safe->toggleParam ("active"); break;
            case 2: safe->toggleParam ("transport"); break;
            case 3: safe->portSignature.clear(); safe->rebuildPorts(); break;
            case 4: safe->proc.presets.getFolder().revealToUser(); break;
            default: break;
        }
    });
}

void MainContent::askUser (const juce::String& title, const juce::String& message, const juce::String& okText,
                           bool withName, const juce::String& defaultName, std::function<void (juce::String)> onOk)
{
    // Shown inside the plugin window — host-owned floating windows can end up behind the DAW.
    alert = std::make_unique<juce::AlertWindow> (title, message, juce::MessageBoxIconType::NoIcon);
    alert->setLookAndFeel (&lnf);
    if (withName)
        alert->addTextEditor ("name", defaultName);
    alert->addButton (okText,   1, juce::KeyPress (juce::KeyPress::returnKey));
    alert->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));

    addAndMakeVisible (*alert);
    alert->setCentrePosition (getLocalBounds().getCentre());

    juce::Component::SafePointer<MainContent> safe (this);
    alert->enterModalState (true, juce::ModalCallbackFunction::create ([safe, withName, onOk] (int result)
    {
        if (safe == nullptr || safe->alert == nullptr)
            return;
        const auto text = withName ? safe->alert->getTextEditorContents ("name").trim() : juce::String();
        safe->alert->setVisible (false);
        if (result == 1)
            onOk (text);
    }), false);
}

//==============================================================================
TimeBenderEditor::TimeBenderEditor (TimeBenderProcessor& p) : AudioProcessorEditor (p), content (p)
{
    addAndMakeVisible (content);
    setResizable (true, true);
    setResizeLimits (MainContent::W * 3 / 4, MainContent::H * 3 / 4, MainContent::W * 2, MainContent::H * 2);
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio ((double) MainContent::W / (double) MainContent::H);
    setSize (MainContent::W, MainContent::H);
}

void TimeBenderEditor::resized()
{
    content.setBounds (0, 0, MainContent::W, MainContent::H);
    content.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) MainContent::W));
}
