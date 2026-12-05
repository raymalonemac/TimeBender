#include "PluginEditor.h"
#include "SwingProfiles.h"

using namespace juce;

namespace
{
    Colour accentOf (const Component& c, Colour fallback)
    {
        const auto v = c.getProperties()["accent"];
        return v.isVoid() ? fallback : Colour ((uint32) (int64) v);
    }
    void setAccent (Component& c, Colour col) { c.getProperties().set ("accent", (int64) col.getARGB()); }

    // Fixed design layout (the editor scales it)
    const Rectangle<int> kControls  { 20, 362, 520, 256 };   // both faders, forming a V
    const Rectangle<int> kOffsetCtl { 20, 362, 260, 256 };
    const Rectangle<int> kGrooveCtl { 280, 362, 260, 256 };
    const Rectangle<int> kOffsetInfo { 20, 176, 256, 176 };
    const Rectangle<int> kGrooveInfo { 284, 176, 256, 176 };

    String signedMs (double v) { return (v >= 0.0 ? "+" : "-") + String (std::abs (v), 2); }
}

//==============================================================================
Font ui::mono (float h, bool bold)
{
    return Font (FontOptions (Font::getDefaultMonospacedFontName(), h, bold ? Font::bold : Font::plain));
}

Font ui::sans (float h, bool bold, float kerning)
{
    auto f = Font (FontOptions (h, bold ? Font::bold : Font::plain));
    if (kerning != 0.0f)
        f.setExtraKerningFactor (kerning);
    return f;
}

Path ui::rounded (Rectangle<float> r, float radius)
{
    Path p;
    p.addRoundedRectangle (r, radius);
    return p;
}

void ui::raised (Graphics& g, const Path& p, float d, Colour fill)
{
    const int blur = (int) (d * 2.2f);
    DropShadow (hi.withAlpha (0.95f), blur, { (int) -d, (int) -d }).drawForPath (g, p);
    DropShadow (lo.withAlpha (0.85f), blur, { (int) d, (int) d }).drawForPath (g, p);
    g.setColour (fill);
    g.fillPath (p);
}

void ui::inset (Graphics& g, const Path& p, float d, Colour fill)
{
    g.setColour (fill);
    g.fillPath (p);

    Graphics::ScopedSaveState s (g);
    g.reduceClipRegion (p);
    Path ring;
    ring.addRectangle (p.getBounds().expanded (40.0f));
    ring.addPath (p);
    ring.setUsingNonZeroWinding (false);
    const int blur = (int) (d * 2.0f);
    DropShadow (lo.withAlpha (0.9f), blur, { (int) d, (int) d }).drawForPath (g, ring);
    DropShadow (hi, blur, { (int) -d, (int) -d }).drawForPath (g, ring);
}

void ui::tag (Graphics& g, const String& s, Rectangle<float> r, Colour c, float size, Justification j)
{
    g.setColour (c);
    g.setFont (mono (size, true));
    g.drawText (s.toUpperCase(), r, j, false);
}

void ui::pane (Graphics& g, Rectangle<float> r, Colour accent, const String& title)
{
    raised (g, rounded (r, 22.0f), 7.0f);
    g.setColour (accent);
    g.fillEllipse (Rectangle<float> (7.0f, 7.0f).withCentre ({ r.getX() + 24.0f, r.getY() + 21.0f }));
    tag (g, title, { r.getX() + 34.0f, r.getY() + 12.0f, r.getWidth() - 50.0f, 18.0f }, ui::dim, 10.5f);
}

//==============================================================================
SoftLookAndFeel::SoftLookAndFeel()
{
    setColour (ComboBox::textColourId,                    ui::ink);
    setColour (ComboBox::backgroundColourId,              ui::base2);
    setColour (ComboBox::outlineColourId,                 Colours::transparentBlack);
    setColour (PopupMenu::backgroundColourId,             Colour (0xffeef0f3));
    setColour (PopupMenu::textColourId,                   ui::ink);
    setColour (PopupMenu::headerTextColourId,             ui::dim);
    setColour (PopupMenu::highlightedBackgroundColourId,  ui::base2);
    setColour (PopupMenu::highlightedTextColourId,        ui::amber);
    setColour (TextButton::textColourOffId,               ui::ink);
    setColour (AlertWindow::backgroundColourId,           ui::base);
    setColour (AlertWindow::textColourId,                 ui::ink);
    setColour (AlertWindow::outlineColourId,              ui::lo);
    setColour (TextEditor::backgroundColourId,            ui::base2);
    setColour (TextEditor::textColourId,                  ui::ink);
    setColour (TextEditor::outlineColourId,               ui::lo);
    setColour (TextEditor::focusedOutlineColourId,        ui::amber);
    setColour (TextEditor::highlightColourId,             ui::amber.withAlpha (0.25f));
    setColour (CaretComponent::caretColourId,             ui::amber);
    setColour (Label::textColourId,                       ui::ink);
}

void SoftLookAndFeel::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& box)
{
    const auto r = Rectangle<float> (0.0f, 0.0f, (float) w, (float) h).reduced (3.0f);
    ui::inset (g, ui::rounded (r, 12.0f), 3.0f);

    const auto accent = accentOf (box, ui::ink);
    if (accent != ui::ink)
    {
        g.setColour (accent.withAlpha (0.7f));
        g.drawRoundedRectangle (r.reduced (1.0f), 11.0f, 1.2f);
    }

    const float cx = (float) w - 20.0f, cy = (float) h * 0.5f;
    Path p;
    p.startNewSubPath (cx - 4.5f, cy - 2.0f);
    p.lineTo (cx, cy + 2.5f);
    p.lineTo (cx + 4.5f, cy - 2.0f);
    g.setColour (ui::ink2.withAlpha (box.isEnabled() ? 1.0f : 0.4f));
    g.strokePath (p, PathStrokeType (1.8f, PathStrokeType::curved, PathStrokeType::rounded));
}

void SoftLookAndFeel::positionComboBoxText (ComboBox& box, Label& label)
{
    label.setBounds (14, 1, box.getWidth() - 40, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
}

void SoftLookAndFeel::drawPopupMenuBackground (Graphics& g, int w, int h)
{
    g.fillAll (Colour (0xffeef0f3));
    g.setColour (ui::lo);
    g.drawRect (0, 0, w, h, 1);
}

void SoftLookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
{
    const auto shape = ui::rounded (b.getLocalBounds().toFloat().reduced (6.0f), 12.0f);
    if (down)
        ui::inset (g, shape, 3.0f, ui::base);
    else
        ui::raised (g, shape, over ? 3.5f : 2.8f);
}

void SoftLookAndFeel::drawButtonText (Graphics& g, TextButton& b, bool, bool)
{
    const auto accent = accentOf (b, ui::ink);
    const auto r = b.getLocalBounds().toFloat();
    g.setFont (ui::sans (13.5f, true));
    const float tw = GlyphArrangement::getStringWidth (g.getCurrentFont(), b.getButtonText());
    const float x0 = r.getCentreX() - (tw + 14.0f) * 0.5f;
    const float alpha = b.isEnabled() ? 1.0f : 0.35f;
    g.setColour (accent.withMultipliedAlpha (alpha));
    g.fillEllipse (Rectangle<float> (7.0f, 7.0f).withCentre ({ x0 + 3.5f, r.getCentreY() }));
    g.setColour (ui::ink.withMultipliedAlpha (alpha));
    g.drawText (b.getButtonText(), Rectangle<float> (x0 + 14.0f, r.getY(), tw + 4.0f, r.getHeight()), Justification::centredLeft, false);
}

//==============================================================================
void IconButton::paintButton (Graphics& g, bool over, bool down)
{
    const auto r = getLocalBounds().toFloat().reduced (6.0f);
    const auto shape = ui::rounded (r, 12.0f);
    if (down) ui::inset (g, shape, 3.0f, ui::base);
    else      ui::raised (g, shape, over ? 3.5f : 2.8f);

    const auto c = r.getCentre();
    g.setColour (colour);
    Path p;
    switch (icon)
    {
        case Icon::menu:
            for (float dy : { -5.0f, 0.0f, 5.0f })
                g.fillRoundedRectangle (Rectangle<float> (16.0f, 2.0f).withCentre ({ c.x, c.y + dy }), 1.0f);
            return;
        case Icon::prev:
            p.startNewSubPath (c.x + 3, c.y - 6); p.lineTo (c.x - 3, c.y); p.lineTo (c.x + 3, c.y + 6);
            g.strokePath (p, PathStrokeType (2.0f, PathStrokeType::curved, PathStrokeType::rounded)); return;
        case Icon::next:
            p.startNewSubPath (c.x - 3, c.y - 6); p.lineTo (c.x + 3, c.y); p.lineTo (c.x - 3, c.y + 6);
            g.strokePath (p, PathStrokeType (2.0f, PathStrokeType::curved, PathStrokeType::rounded)); return;
        case Icon::minus: g.fillRoundedRectangle (Rectangle<float> (12.0f, 2.2f).withCentre (c), 1.1f); return;
        case Icon::plus:  g.fillRoundedRectangle (Rectangle<float> (12.0f, 2.2f).withCentre (c), 1.1f);
                          g.fillRoundedRectangle (Rectangle<float> (2.2f, 12.0f).withCentre (c), 1.1f); return;
    }
}

//==============================================================================
DiagonalFader::DiagonalFader (RangedAudioParameter& p, Colour c, bool bip, bool mir, String lo, String hi)
    : param (p), colour (c), bipolar (bip), mirrored (mir), minLabel (std::move (lo)), maxLabel (std::move (hi)),
      attachment (p, [this] (float v) { value = v; repaint(); }, nullptr)
{
    attachment.sendInitialUpdate();
    setMouseCursor (MouseCursor::PointingHandCursor);
}

Line<float> DiagonalFader::rail() const
{
    // Square region so the rail is exactly 45°, pushed toward the inner edge so the
    // bottom ends of a normal + mirrored pair meet in the middle (the point of the V).
    auto b = getLocalBounds().toFloat().withTrimmedTop (20.0f).withTrimmedBottom (22.0f);
    b = mirrored ? b.withTrimmedLeft (26.0f).withTrimmedRight (12.0f)
                 : b.withTrimmedLeft (12.0f).withTrimmedRight (26.0f);
    const float side = jmin (b.getWidth(), b.getHeight());
    const auto sq = Rectangle<float> (side, side).withPosition (mirrored ? b.getRight() - side : b.getX(), b.getBottom() - side);
    return mirrored ? Line<float> (sq.getBottomRight(), sq.getTopLeft())
                    : Line<float> (sq.getBottomLeft(),  sq.getTopRight());
}

float DiagonalFader::project (juce::Point<float> pt) const
{
    const auto l = rail();
    const auto d = l.getEnd() - l.getStart();
    const auto v = pt - l.getStart();
    return jlimit (0.0f, 1.0f, (v.x * d.x + v.y * d.y) / (d.x * d.x + d.y * d.y));
}

void DiagonalFader::setNorm (float n)
{
    const auto& range = param.getNormalisableRange();
    attachment.setValueAsPartOfGesture (range.snapToLegalValue (range.convertFrom0to1 (jlimit (0.0f, 1.0f, n))));
}

void DiagonalFader::mouseDown (const MouseEvent& e)
{
    attachment.beginGesture();
    const auto thumb = rail().getPointAlongLineProportionally (norm());
    relativeDrag = e.position.getDistanceFrom (thumb) < 26.0f;
    dragStartNorm = norm();
    if (! relativeDrag)
        setNorm (project (e.position));
}

void DiagonalFader::mouseDrag (const MouseEvent& e)
{
    if (! relativeDrag)
    {
        setNorm (project (e.position));
        return;
    }
    const auto l = rail();
    const auto dir = (l.getEnd() - l.getStart()) / l.getLength();
    const auto off = e.getOffsetFromDragStart().toFloat();
    const float along = (off.x * dir.x + off.y * dir.y) / l.getLength();
    setNorm (dragStartNorm + along * (e.mods.isShiftDown() ? 0.12f : 1.0f));
}

void DiagonalFader::mouseUp (const MouseEvent&)            { attachment.endGesture(); }
void DiagonalFader::mouseDoubleClick (const MouseEvent&)
{
    attachment.setValueAsCompleteGesture (param.convertFrom0to1 (param.getDefaultValue()));
}

void DiagonalFader::mouseWheelMove (const MouseEvent&, const MouseWheelDetails& w)
{
    const auto& range = param.getNormalisableRange();
    const float step = jmax (range.interval, (range.end - range.start) / 200.0f);
    const float dir = (w.deltaY + w.deltaX) >= 0.0f ? 1.0f : -1.0f;
    attachment.setValueAsCompleteGesture (range.snapToLegalValue (jlimit (range.start, range.end, value + dir * step)));
}

void DiagonalFader::paint (Graphics& g)
{
    const auto l = rail();
    const auto a = l.getStart(), b = l.getEnd();
    const auto dir = (b - a) / l.getLength();
    // tick side: the inside of the V
    const juce::Point<float> perp = mirrored ? juce::Point<float> { -dir.y, dir.x } : juce::Point<float> { dir.y, -dir.x };
    const float n = norm();
    auto at = [&] (float t) { return a + (b - a) * t; };

    // tick ladder
    for (int i = 0; i <= 20; ++i)
    {
        const float f = (float) i / 20.0f;
        const auto p = at (f);
        const float len = (i % 10 == 0) ? 14.0f : (i % 5 == 0 ? 10.0f : 6.0f);
        const bool lit = bipolar ? (f - 0.5f) * (n - 0.5f) >= 0.0f && std::abs (f - 0.5f) <= std::abs (n - 0.5f) + 0.001f
                                 : f <= n + 0.001f;
        g.setColour (lit ? colour.withAlpha (0.9f) : ui::dim.withAlpha (0.35f));
        g.drawLine ({ p + perp * 16.0f, p + perp * (16.0f + len) }, i % 10 == 0 ? 1.8f : 1.2f);
    }

    // recessed groove
    Path line, groove;
    line.startNewSubPath (a);
    line.lineTo (b);
    PathStrokeType (18.0f, PathStrokeType::curved, PathStrokeType::rounded).createStrokedPath (groove, line);
    ui::inset (g, groove, 3.0f);

    // filled part
    const float origin = bipolar ? 0.5f : 0.0f;
    if (std::abs (n - origin) > 0.002f)
    {
        Path seg;
        seg.startNewSubPath (at (origin));
        seg.lineTo (at (n));
        g.setColour (colour.withAlpha (0.85f));
        g.strokePath (seg, PathStrokeType (6.0f, PathStrokeType::curved, PathStrokeType::rounded));
    }

    if (bipolar)
    {
        const auto m = at (0.5f);
        g.setColour (ui::ink2.withAlpha (0.6f));
        g.drawLine ({ m - perp * 12.0f, m + perp * 12.0f }, 1.5f);
    }

    // raised cap across the groove
    const auto t = at (n);
    const float angle = std::atan2 (dir.y, dir.x);
    Path cap;
    cap.addRoundedRectangle (-11.0f, -24.0f, 22.0f, 48.0f, 9.0f);
    cap.applyTransform (AffineTransform::rotation (angle).translated (t));
    ui::raised (g, cap, 4.0f);
    g.setColour (colour);
    g.drawLine ({ t - perp * 13.0f, t + perp * 13.0f }, 2.5f);

    // end labels
    g.setFont (ui::mono (11.0f, true));
    g.setColour (ui::dim);
    if (mirrored)
    {
        g.drawText (minLabel, Rectangle<float> (a.x - 64.0f, a.y + 4.0f, 50.0f, 14.0f), Justification::centredRight, false);
        g.drawText (maxLabel, Rectangle<float> (b.x - 64.0f, b.y - 7.0f, 50.0f, 14.0f), Justification::centredRight, false);
    }
    else
    {
        g.drawText (minLabel, Rectangle<float> (a.x + 14.0f, a.y + 4.0f, 50.0f, 14.0f), Justification::centredLeft, false);
        g.drawText (maxLabel, Rectangle<float> (b.x + 14.0f, b.y - 7.0f, 50.0f, 14.0f), Justification::centredLeft, false);
    }
}

//==============================================================================
namespace
{
    // Shared "screen" well used by the info panes.
    Rectangle<float> drawScreen (Graphics& g, Rectangle<float> r)
    {
        const auto scope = Rectangle<float> (r.getX() + 14.0f, r.getY() + 76.0f, r.getWidth() - 28.0f, 72.0f);
        ui::inset (g, ui::rounded (scope, 14.0f), 4.0f);
        return scope.reduced (6.0f, 4.0f);
    }

    void drawValue (Graphics& g, Rectangle<float> r, const String& value, const String& unit)
    {
        const auto valueR = Rectangle<float> (r.getX() + 22.0f, r.getY() + 32.0f, r.getWidth() - 40.0f, 38.0f);
        g.setFont (ui::mono (30.0f, true));
        g.setColour (ui::ink);
        g.drawText (value, valueR, Justification::centredLeft, false);
        const float tw = GlyphArrangement::getStringWidth (ui::mono (30.0f, true), value);
        ui::tag (g, unit, valueR.withTrimmedLeft (tw + 8.0f).translated (0.0f, 5.0f), ui::dim, 12.0f);
    }
}

void OffsetPane::set (double newMs, const String& newRate)
{
    if (std::abs (newMs - ms) < 1.0e-6 && newRate == rate) return;
    ms = newMs; rate = newRate;
    repaint();
}

void OffsetPane::paint (Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    drawValue (g, r, signedMs (ms), "ms");
    const auto scope = drawScreen (g, r);

    g.setColour (ui::ink.withAlpha (0.07f));
    for (int i = 1; i < 8; ++i)
        g.fillRect (Rectangle<float> (scope.getX() + scope.getWidth() * (float) i / 8.0f, scope.getY() + 2.0f, 1.0f, scope.getHeight() - 4.0f));

    const double window = std::abs (ms) <= 25.0 ? 25.0 : 100.0;
    const float base = scope.getBottom() - 6.0f, peak = scope.getY() + 10.0f;
    auto pulse = [&] (float x)
    {
        Path p;
        p.startNewSubPath (scope.getX(), base);
        p.lineTo (x - 2.0f, base);
        p.lineTo (x, peak);
        p.quadraticTo (x + 6.0f, base - 4.0f, x + 34.0f, base);
        p.lineTo (scope.getRight(), base);
        return p;
    };

    const float cx = scope.getCentreX();
    const float mx = cx + (float) (ms / window) * (scope.getWidth() * 0.5f - 14.0f);
    {
        const float d[] { 3.0f, 3.0f };
        Path dashed;
        PathStrokeType (1.2f).createDashedStroke (dashed, pulse (cx), d, 2);
        g.setColour (ui::ink.withAlpha (0.35f));
        g.fillPath (dashed);
    }
    {
        Graphics::ScopedSaveState s (g);
        g.reduceClipRegion (scope.toNearestInt());
        g.setColour (ui::amber);
        g.strokePath (pulse (mx), PathStrokeType (2.0f, PathStrokeType::curved, PathStrokeType::rounded));
    }

    g.setFont (ui::mono (10.0f, true));
    g.setColour (ui::dim);
    g.drawText ("EARLY", scope.withHeight (14.0f).translated (4.0f, 2.0f), Justification::centredLeft, false);
    g.drawText ("LATE", scope.withHeight (14.0f).translated (-4.0f, 2.0f), Justification::centredRight, false);

    const auto foot = Rectangle<float> (r.getX() + 22.0f, scope.getBottom() + 10.0f, r.getWidth() - 44.0f, 16.0f);
    g.setFont (ui::mono (11.0f));
    g.setColour (ui::dim);
    g.drawText ("window +/-" + String ((int) window) + " ms", foot, Justification::centredLeft, false);
    g.setColour (ui::ink2);
    g.drawText ("rate " + rate, foot, Justification::centredRight, false);
}

//==============================================================================
void GroovePane::set (double newRatio, double newPairLen, const String& newFeel, const std::vector<double>& newSteps)
{
    if (std::abs (newRatio - ratio) < 1.0e-9 && newPairLen == pairLen && newFeel == feel) return;
    ratio = newRatio; pairLen = newPairLen; feel = newFeel; steps = newSteps;
    repaint();
}

void GroovePane::paint (Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    drawValue (g, r, String (ratio * 100.0, 1), "%");
    const auto scope = drawScreen (g, r);

    const float stepW = scope.getWidth() / 4.0f;
    for (int i = 0; i < 4; ++i)
    {
        const float straightX = scope.getX() + stepW * ((float) i + 0.5f);
        const bool late = (i % 2) == 1;
        const float pairStart = scope.getX() + stepW * ((float) (i - (i % 2)) + 0.5f);
        const float actualX = late ? pairStart + (float) ratio * 2.0f * stepW : straightX;

        g.setColour (ui::ink.withAlpha (0.25f));
        g.fillRect (Rectangle<float> (1.0f, scope.getHeight() - 14.0f).withPosition (straightX, scope.getY() + 6.0f));

        if (late && std::abs (actualX - straightX) > 0.5f)
        {
            g.setColour (ui::ink2.withAlpha (0.7f));
            const float y = scope.getBottom() - 8.0f;
            g.drawArrow ({ straightX, y, actualX, y }, 1.2f, 6.0f, 6.0f);
        }

        g.setColour (i % 2 == 0 ? ui::blue.withAlpha (0.55f) : ui::blue);
        g.fillRoundedRectangle (Rectangle<float> (7.0f, scope.getHeight() - 26.0f).withPosition (actualX - 3.5f, scope.getY() + 6.0f), 3.0f);
    }

    g.setColour (ui::blue.withAlpha (0.7f));
    for (auto s : steps)
        g.fillEllipse (Rectangle<float> (4.0f, 4.0f).withCentre ({ scope.getX() + stepW * 0.5f + (float) s * 2.0f * stepW, scope.getY() + 3.0f }));

    const auto foot = Rectangle<float> (r.getX() + 22.0f, scope.getBottom() + 10.0f, r.getWidth() - 44.0f, 16.0f);
    g.setFont (ui::mono (11.0f));
    g.setColour (ui::dim);
    g.drawText (pairLen > 0.75 ? "grid 1/8" : "grid 1/16", foot, Justification::centredLeft, false);
    g.setColour (ui::ink2);
    g.drawText (feel.toLowerCase(), foot, Justification::centredRight, false);
}

//==============================================================================
void TelemetryStrip::paint (Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (2.0f);
    ui::inset (g, ui::rounded (r, 16.0f), 4.0f, ui::base);

    auto cells = r.reduced (18.0f, 8.0f);
    const float w = cells.getWidth();

    auto cell = [&] (float frac, const String& key, const String& val, Colour c)
    {
        auto cr = cells.removeFromLeft (w * frac);
        ui::tag (g, key, cr.removeFromTop (16.0f), ui::dim, 9.5f);
        g.setFont (ui::mono (14.0f, true));
        g.setColour (c);
        g.drawText (val, cr, Justification::centredLeft, true);
    };

    cell (0.40f, "port", state.link.isEmpty() ? String ("none") : (state.linkOk ? state.link : state.link + " (offline)"),
          state.link.isEmpty() || ! state.linkOk ? ui::red : ui::ink);
    cell (0.17f, "tempo", state.running ? String (state.bpm, 1) : String ("--.-"), state.running ? ui::ink : ui::dim);

    {
        auto cr = cells.removeFromLeft (w * 0.20f);
        ui::tag (g, "beat", cr.removeFromTop (16.0f), ui::dim, 9.5f);
        for (int i = 0; i < 4; ++i)
        {
            const auto b = Rectangle<float> (cr.getX() + (float) i * 19.0f, cr.getCentreY() - 6.0f, 13.0f, 13.0f);
            const bool on = state.running && state.beat == i;
            if (on) { g.setColour (ui::amber); g.fillEllipse (b); }
            else    ui::inset (g, ui::rounded (b, 6.5f), 1.5f);
        }
    }

    auto flags = cells;
    ui::tag (g, "out", flags.removeFromTop (16.0f), ui::dim, 9.5f);
    auto flag = [&] (const String& s, bool on)
    {
        auto fr = flags.removeFromLeft (48.0f);
        g.setColour (on ? ui::green : ui::dim.withAlpha (0.4f));
        g.fillEllipse (Rectangle<float> (6.0f, 6.0f).withCentre ({ fr.getX() + 4.0f, fr.getCentreY() }));
        g.setFont (ui::mono (12.0f, true));
        g.setColour (on ? ui::ink : ui::dim);
        g.drawText (s, fr.withTrimmedLeft (11.0f), Justification::centredLeft, false);
    };
    flag ("CLK", state.clockOn);
    flag ("SPP", state.transportOn);
}

//==============================================================================
MainContent::MainContent (TimeBenderProcessor& p)
    : proc (p),
      offsetFader (*proc.apvts.getParameter ("shift"),   ui::amber, true,  true,  "-100", "+100"),
      grooveFader (*proc.apvts.getParameter ("shuffle"), ui::blue,  false, false, "0",    "MAX")
{
    setLookAndFeel (&lnf);

    for (auto* c : std::initializer_list<Component*> { &offsetPane, &groovePane, &telemetry, &offsetFader, &grooveFader,
                                                       &portBox, &presetBox, &rateBox, &feelBox,
                                                       &menuButton, &prevButton, &nextButton,
                                                       &minusButton, &plusButton, &storeButton, &purgeButton })
        addAndMakeVisible (c);

    setAccent (storeButton, ui::amber);
    setAccent (purgeButton, ui::red);

    if (auto* c = dynamic_cast<AudioParameterChoice*> (proc.apvts.getParameter ("mul")))
        rateBox.addItemList (c->choices, 1);
    if (auto* c = dynamic_cast<AudioParameterChoice*> (proc.apvts.getParameter ("profile")))
        feelBox.addItemList (c->choices, 1);
    rateAtt = std::make_unique<ComboAtt> (proc.apvts, "mul", rateBox);
    feelAtt = std::make_unique<ComboAtt> (proc.apvts, "profile", feelBox);

    minusButton.setRepeatSpeed (350, 60);
    plusButton.setRepeatSpeed (350, 60);
    minusButton.onClick = [this] { nudgeOffset (-0.25f); };
    plusButton.onClick  = [this] { nudgeOffset (0.25f); };

    portBox.setTextWhenNothingSelected ("Select MIDI port");
    portBox.onChange = [this]
    {
        const int i = portBox.getSelectedId() - 1;
        if (i >= 0 && i < portIds.size() && portIds[i] != proc.engine.getPortId())
            proc.engine.setPort (portIds[i], portNames[i]);
    };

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

    storeButton.onClick = [this]
    {
        auto& pm = proc.presets;
        const auto suggestion = pm.isFactory (pm.getCurrentIndex()) ? pm.getCurrentName() + " copy" : pm.getCurrentName();
        askUser ("Store preset", "Name", "Store", true, suggestion, [this] (String name)
        {
            if (name.isNotEmpty())
                proc.presets.save (name);
            refreshPresetBox (true);
        });
    };

    purgeButton.onClick = [this]
    {
        askUser ("Purge preset", "Move \"" + proc.presets.getCurrentName() + "\" to the Trash?", "Purge", false, {},
                 [this] (String)
                 {
                     proc.presets.deleteCurrent();
                     refreshPresetBox (true);
                 });
    };

    menuButton.onClick = [this] { showMenu(); };

    rebuildPorts();
    refreshPresetBox (true);
    setSize (W, H);
    timerCallback();
    startTimerHz (30);
}

MainContent::~MainContent()
{
    stopTimer();
    if (alert != nullptr)
        alert->setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void MainContent::paint (Graphics& g)
{
    g.fillAll (ui::base);

    // title
    g.setColour (ui::ink);
    g.setFont (ui::sans (30.0f, true, -0.01f));
    g.drawText ("TimeBender", Rectangle<float> (26.0f, 10.0f, 260.0f, 46.0f), Justification::centredLeft, false);
    g.setColour (ui::dim);
    g.setFont (ui::mono (11.0f));
    g.drawText ("midi clock offset + groove", Rectangle<float> (196.0f, 22.0f, 220.0f, 24.0f), Justification::centredLeft, false);

    // status pill
    const auto chip = Rectangle<float> ((float) W - 132.0f, 16.0f, 112.0f, 34.0f);
    ui::inset (g, ui::rounded (chip, 17.0f), 3.0f, ui::base);
    const auto led = Rectangle<float> (9.0f, 9.0f).withCentre ({ chip.getX() + 20.0f, chip.getCentreY() });
    if (live)
    {
        g.setColour (ui::green.withAlpha (0.35f));
        g.fillEllipse (led.expanded (3.0f));
    }
    g.setColour (live ? ui::green : ui::lo);
    g.fillEllipse (led);
    ui::tag (g, live ? "synced" : "idle", chip.withTrimmedLeft (34.0f), live ? ui::ink : ui::dim, 11.0f);

    // panels behind the child components (shadows can't be drawn by the children themselves)
    ui::pane (g, kOffsetInfo.toFloat(), ui::amber, "time offset");
    ui::pane (g, kGrooveInfo.toFloat(), ui::blue, "groove");
    ui::pane (g, kControls.toFloat(), ui::amber, "offset");
    {
        const auto r = kControls.toFloat();
        ui::tag (g, "groove amount", { r.getRight() - 210.0f, r.getY() + 12.0f, 172.0f, 18.0f }, ui::dim, 10.5f, Justification::centredRight);
        g.setColour (ui::blue);
        g.fillEllipse (Rectangle<float> (7.0f, 7.0f).withCentre ({ r.getRight() - 26.0f, r.getY() + 21.0f }));
    }
    ui::tag (g, "rate", { 72.0f, 576.0f, 40.0f, 30.0f }, ui::dim, 10.0f, Justification::centred);
}

void MainContent::resized()
{
    portBox.setBounds    (20, 76, 456, 40);
    menuButton.setBounds (480, 72, 64, 48);

    prevButton.setBounds  (16, 120, 52, 48);
    presetBox.setBounds   (68, 124, 278, 40);
    nextButton.setBounds  (346, 120, 52, 48);
    storeButton.setBounds (396, 120, 76, 48);
    purgeButton.setBounds (468, 120, 76, 48);

    offsetPane.setBounds (kOffsetInfo);
    groovePane.setBounds (kGrooveInfo);

    offsetFader.setBounds (kOffsetCtl.getX() + 8, kOffsetCtl.getY() + 26, kOffsetCtl.getWidth() - 8, 178);
    minusButton.setBounds (kOffsetCtl.getX() + 8, 570, 48, 42);
    rateBox.setBounds     (kOffsetCtl.getX() + 94, 574, 108, 34);
    plusButton.setBounds  (kOffsetCtl.getRight() - 56, 570, 48, 42);

    grooveFader.setBounds (kGrooveCtl.getX(), kGrooveCtl.getY() + 26, kGrooveCtl.getWidth() - 8, 178);
    feelBox.setBounds     (kGrooveCtl.getX() + 12, 574, 232, 34);

    telemetry.setBounds (20, 630, 520, 56);
}

void MainContent::timerCallback()
{
    const auto st = proc.engine.getStatus();
    const int profile = (int) proc.apvts.getRawParameterValue ("profile")->load();
    const auto& prof = swing::get (profile);
    const double offset = proc.apvts.getRawParameterValue ("shift")->load();
    const double amount = proc.apvts.getRawParameterValue ("shuffle")->load() / 100.0;

    offsetPane.set (offset, rateBox.getText());
    groovePane.set (swing::ratioFor (profile, amount), prof.pairLen, prof.name, prof.table);

    TelemetryStrip::State t;
    t.link        = proc.engine.getPortName();
    t.linkOk      = proc.engine.isPortConnected();
    t.running     = st.running;
    t.bpm         = st.bpm;
    t.beat        = st.ticksPerQuarter > 0 ? (int) ((st.ticks / (uint32) st.ticksPerQuarter) % 4u) : 0;
    t.clockOn     = proc.apvts.getRawParameterValue ("active")->load() > 0.5f;
    t.transportOn = proc.apvts.getRawParameterValue ("transport")->load() > 0.5f;
    telemetry.set (t);

    if (st.running != live)
    {
        live = st.running;
        repaint (W - 150, 8, 140, 52);
    }

    const auto portColour = proc.engine.getPortId().isEmpty() || proc.engine.isPortConnected() ? ui::ink : ui::red;
    if (accentOf (portBox, ui::ink) != portColour)
    {
        setAccent (portBox, portColour);
        portBox.repaint();
    }

    if (++timerTicks % 60 == 0)
        rebuildPorts();

    refreshPresetBox (false);
}

void MainContent::rebuildPorts()
{
    const auto ports   = ClockEngine::listPorts();
    const auto current = proc.engine.getPortId();

    String sig = current + "|" + String ((int) proc.engine.isPortConnected());
    for (auto& pt : ports)
        sig << "|" << pt.id << pt.name;
    if (sig == portSignature)
        return;
    portSignature = sig;

    portIds.clear();
    portNames.clear();
    if (ClockEngine::supportsVirtualPort())
    {
        portIds.add (ClockEngine::virtualPortId);
        portNames.add ("Virtual: " + proc.engine.getVirtualPortName());
    }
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

    portBox.clear (dontSendNotification);
    for (int i = 0; i < portNames.size(); ++i)
        portBox.addItem (portNames[i], i + 1);

    if (const int sel = portIds.indexOf (current); sel >= 0)
        portBox.setSelectedId (sel + 1, dontSendNotification);
}

void MainContent::refreshPresetBox (bool force)
{
    auto& pm = proc.presets;
    const auto& names = pm.getNames();
    const auto sig = names.joinIntoString ("\n") + "#" + String (pm.getCurrentIndex())
                     + pm.getCurrentName() + (pm.isDirty() ? "*" : "");
    if (! force && sig == presetSignature)
        return;
    presetSignature = sig;

    presetBox.clear (dontSendNotification);
    presetBox.addSectionHeading ("Factory");
    for (int i = 0; i < names.size(); ++i)
    {
        if (i == pm.getNumFactory())
            presetBox.addSectionHeading ("User");
        presetBox.addItem (names[i], i + 1);
    }

    if (pm.getCurrentIndex() >= 0 && ! pm.isDirty())
        presetBox.setSelectedId (pm.getCurrentIndex() + 1, dontSendNotification);
    else
        presetBox.setText (pm.getCurrentName() + (pm.isDirty() ? " *" : ""), dontSendNotification);

    purgeButton.setEnabled (pm.getCurrentIndex() >= pm.getNumFactory());
}

void MainContent::nudgeOffset (float deltaMs)
{
    if (auto* p = proc.apvts.getParameter ("shift"))
    {
        const float v = proc.apvts.getRawParameterValue ("shift")->load() + deltaMs;
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (jlimit (-100.0f, 100.0f, v)));
        p->endChangeGesture();
    }
}

void MainContent::toggleParam (const String& id)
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

    PopupMenu m;
    m.setLookAndFeel (&lnf);
    m.addItem (1, "Clock output active", true, active);
    m.addItem (2, "Send Start / Stop / Song Position", true, transport);
    m.addSeparator();
    m.addItem (3, "Rescan MIDI ports");
    m.addItem (4, "Show presets folder");
    if (ClockEngine::supportsVirtualPort())
    {
        m.addSeparator();
        m.addItem (5, "Virtual port: " + proc.engine.getVirtualPortName(), false, false);
    }

    Component::SafePointer<MainContent> safe (this);
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (&menuButton), [safe] (int r)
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

void MainContent::askUser (const String& title, const String& message, const String& okText,
                           bool withName, const String& defaultName, std::function<void (String)> onOk)
{
    alert = std::make_unique<AlertWindow> (title, message, MessageBoxIconType::NoIcon);
    alert->setLookAndFeel (&lnf);
    if (withName)
        alert->addTextEditor ("name", defaultName);
    alert->addButton (okText,   1, KeyPress (KeyPress::returnKey));
    alert->addButton ("Cancel", 0, KeyPress (KeyPress::escapeKey));

    addAndMakeVisible (*alert);
    alert->setCentrePosition (getLocalBounds().getCentre());

    Component::SafePointer<MainContent> safe (this);
    alert->enterModalState (true, ModalCallbackFunction::create ([safe, withName, onOk] (int result)
    {
        if (safe == nullptr || safe->alert == nullptr)
            return;
        const auto text = withName ? safe->alert->getTextEditorContents ("name").trim() : String();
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
    setResizeLimits (MainContent::W * 3 / 5, MainContent::H * 3 / 5, MainContent::W * 2, MainContent::H * 2);
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio ((double) MainContent::W / (double) MainContent::H);
    setSize (MainContent::W, MainContent::H);
}

void TimeBenderEditor::resized()
{
    content.setBounds (0, 0, MainContent::W, MainContent::H);
    content.setTransform (AffineTransform::scale ((float) getWidth() / (float) MainContent::W));
}
