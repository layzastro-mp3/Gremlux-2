// Colours, knobs, drag sources and drawable displays.
#pragma once
#include "Processor.h"

namespace ui
{
// The colours are variables so a theme can change them; the editor is rebuilt after that.
inline juce::Colour background { 0xff6669a0 }, panel { 0xff4d5084 }, deep { 0xff0e0e1f },
                    accent { 0xffd7d9f6 }, soft { 0xffa9acd8 }, white { 0xffffffff };
inline float glowAmount = 0.5f;                // 0 = off, 1 = strongest

struct Theme { const char* name; juce::uint32 c[6]; };       // background, panel, display, accent, soft, text
inline const std::array<Theme, 8>& themes()
{
    static const std::array<Theme, 8> t {{
        { "Periwinkle", { 0xff6669a0, 0xff4d5084, 0xff0e0e1f, 0xffd7d9f6, 0xffa9acd8, 0xffffffff } },
        { "Midnight",   { 0xff141830, 0xff1f2547, 0xff05060f, 0xff7aa2ff, 0xff5f70b0, 0xffeef2ff } },
        { "Sunset",     { 0xffa0546a, 0xff7d3a55, 0xff1f0e16, 0xffffc08a, 0xffe49aae, 0xffffffff } },
        { "Toxic",      { 0xff2f5a3a, 0xff244530, 0xff07140b, 0xffb6ff5a, 0xff7fc27a, 0xfff4fff0 } },
        { "Rose",       { 0xffb0688a, 0xff8c4d6e, 0xff1d0f17, 0xffffd0e6, 0xffe6a4c4, 0xffffffff } },
        { "Mono",       { 0xff4a4a4f, 0xff36363a, 0xff0b0b0c, 0xffe8e8ea, 0xff9a9aa0, 0xffffffff } },
        { "Cyber",      { 0xff1a1033, 0xff2b1a5c, 0xff07040f, 0xff3df2ff, 0xffb07aff, 0xffffffff } },
        { "Candy",      { 0xff7c5cc4, 0xff5d44a0, 0xff140a2a, 0xffffe14d, 0xffff9ee0, 0xffffffff } } }};
    return t;
}
inline void setColours (const juce::uint32* c)
{
    background = juce::Colour (c[0]); panel = juce::Colour (c[1]); deep = juce::Colour (c[2]);
    accent = juce::Colour (c[3]); soft = juce::Colour (c[4]); white = juce::Colour (c[5]);
}
// Six hex colours separated by spaces; used by the custom theme.
inline juce::String colourString (const juce::uint32* c) { juce::StringArray s; for (int i = 0; i < 6; ++i) s.add (juce::String::toHexString ((int) c[i])); return s.joinIntoString (" "); }
inline bool parseColours (const juce::String& text, juce::uint32* out)
{
    juce::StringArray s; s.addTokens (text, " ", "");
    if (s.size() != 6) return false;
    for (int i = 0; i < 6; ++i) out[i] = (juce::uint32) s[i].getHexValue64();
    return true;
}
inline void currentColours (juce::uint32* out)
{
    const juce::Colour list[] = { background, panel, deep, accent, soft, white };
    for (int i = 0; i < 6; ++i) out[i] = list[i].getARGB();
}
// Reads the saved theme and glow.
inline void loadTheme()
{
    const auto name = GremlinProcessor::themeName();
    juce::uint32 c[6];
    bool found = false;
    for (const auto& t : themes()) if (name == t.name) { setColours (t.c); found = true; }
    if (! found && name == "Custom" && parseColours (GremlinProcessor::customTheme(), c)) setColours (c);
    else if (! found) setColours (themes()[0].c);
    glowAmount = juce::jlimit (0.0f, 1.0f, GremlinProcessor::glow());
}

// Draws a line with a soft halo when glow is on. Used by every picture and visualizer.
inline void glowPath (juce::Graphics& g, const juce::Path& p, juce::Colour colour, float thickness)
{
    if (glowAmount > 0.01f)
    {
        for (int i = 3; i >= 1; --i)
        {
            g.setColour (colour.withAlpha (glowAmount * (i == 3 ? 0.07f : i == 2 ? 0.12f : 0.2f)));
            g.strokePath (p, juce::PathStrokeType (thickness + (float) i * 3.0f * (0.5f + glowAmount), juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
    }
    g.setColour (colour);
    g.strokePath (p, juce::PathStrokeType (thickness, juce::PathStrokeType::curved));
}

inline juce::Font font (float h, bool bold = true) { return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain)); }

struct Look : juce::LookAndFeel_V4
{
    Look() { refresh(); }
    void refresh()
    {
        setColour (juce::ComboBox::backgroundColourId, deep);
        setColour (juce::ComboBox::outlineColourId, soft);
        setColour (juce::ComboBox::textColourId, white);
        setColour (juce::ComboBox::arrowColourId, accent);
        setColour (juce::PopupMenu::backgroundColourId, deep);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, background);
        setColour (juce::TextButton::buttonColourId, deep);
        setColour (juce::TextButton::buttonOnColourId, accent);
        setColour (juce::TextButton::textColourOffId, white);
        setColour (juce::TextButton::textColourOnId, deep);
        setColour (juce::ToggleButton::textColourId, white);
        setColour (juce::ToggleButton::tickColourId, white);
        setColour (juce::ToggleButton::tickDisabledColourId, soft);
        setColour (juce::Label::textColourId, white);
        setColour (juce::Slider::textBoxTextColourId, white);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::trackColourId, accent);
        setColour (juce::Slider::backgroundColourId, deep);
        setColour (juce::Slider::thumbColourId, white);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override
    {
        const float r = (float) juce::jmin (w, h) * 0.5f - 5.0f;
        const juce::Point<float> c ((float) x + (float) w * 0.5f, (float) y + (float) h * 0.5f);
        g.setColour (deep);
        g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2);
        juce::Path arc;
        arc.addCentredArc (c.x, c.y, r - 2, r - 2, 0, start, start + pos * (end - start), true);
        g.setColour (accent);
        g.strokePath (arc, juce::PathStrokeType (3.0f));
        const float a = start + pos * (end - start);
        g.setColour (white);
        g.drawLine ({ c, c.getPointOnCircumference (r - 5, a) }, 2.0f);
    }
};

inline bool canModulate (int index)
{
    return index >= 0 && index < gremlin::globalStart && gremlin::defOf (index).kind == 0;
}

// A knob that accepts dropped modulation sources and shows how far they move it.
struct Knob : juce::Component, juce::DragAndDropTarget
{
    struct Dial : juce::Slider
    {
        explicit Dial (Knob& k) : juce::Slider (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow), owner (k) {}
        void mouseDown (const juce::MouseEvent& e) override
        {
            if (e.mods.isPopupMenu()) { owner.menu(); return; }
            if (e.mods.isCommandDown() && owner.lastMod() >= 0) { owner.depthStart = owner.processor.bank()->mods[(size_t) owner.lastMod()].depth; return; }
            juce::Slider::mouseDown (e);
        }
        void mouseDrag (const juce::MouseEvent& e) override
        {
            if (e.mods.isPopupMenu()) return;
            if (e.mods.isCommandDown() && owner.lastMod() >= 0)
            {
                const int slot = owner.lastMod();
                const float depth = juce::jlimit (-1.0f, 1.0f, owner.depthStart - (float) e.getDistanceFromDragStartY() / 150.0f);
                owner.processor.editBank ([=] (gremlin::Bank& b) { b.mods[(size_t) slot].depth = depth; });
                repaint();
                return;
            }
            juce::Slider::mouseDrag (e);
        }
        void paintOverChildren (juce::Graphics& g) override
        {
            const auto b = owner.processor.bank();
            auto area = getLookAndFeel().getSliderLayout (*this).sliderBounds.toFloat();
            const float r = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f - 2.0f;
            const auto params = getRotaryParameters();
            const float value = (float) valueToProportionOfLength (getValue());
            float ring = r;
            for (const auto& m : b->mods)
                if (m.dest == owner.index && ring > r - 7.0f)
                {
                    const float from = juce::jlimit (0.0f, 1.0f, gremlin::isBipolar (m.source) ? value - std::abs (m.depth) : value);
                    const float to = juce::jlimit (0.0f, 1.0f, value + (gremlin::isBipolar (m.source) ? std::abs (m.depth) : m.depth));
                    auto angle = [&] (float p) { return params.startAngleRadians + p * (params.endAngleRadians - params.startAngleRadians); };
                    juce::Path arc;
                    arc.addCentredArc (area.getCentreX(), area.getCentreY(), ring, ring, 0, angle (from), angle (to), true);
                    g.setColour (juce::Colour (0xff7df2ff));
                    g.strokePath (arc, juce::PathStrokeType (2.0f));
                    ring -= 3.0f;
                }
        }
        Knob& owner;
    };

    Knob (GremlinProcessor& p, int paramIndex, const juce::String& text) : processor (p), index (paramIndex), dial (*this)
    {
        label.setText (text, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setFont (font (12.0f));
        label.setMinimumHorizontalScale (0.7f);
        label.setInterceptsMouseClicks (false, false);
        dial.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, 15);
        addAndMakeVisible (label);
        addAndMakeVisible (dial);
        attachment = std::make_unique<APVTS::SliderAttachment> (p.state, gremlin::paramId (index), dial);
        const bool whole = gremlin::defOf (index).kind == 1;
        dial.textFromValueFunction = [whole] (double v)
        {
            if (whole) return juce::String (juce::roundToInt (v));
            const double a = std::abs (v);
            return juce::String (v, a >= 100.0 ? 0 : a >= 10.0 ? 1 : a >= 0.1 || a <= 0.0 ? 2 : 3);
        };
        dial.updateText();
    }

    void resized() override
    {
        auto r = getLocalBounds();
        label.setBounds (r.removeFromTop (15));
        dial.setBounds (r);
    }
    void paintOverChildren (juce::Graphics& g) override
    {
        if (hovering) { g.setColour (white); g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (1), 6, 2); }
        if (processor.learnTarget.load() == index) { g.setColour (juce::Colour (0xffffd24a)); g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (1), 6, 2); }
    }

    int lastMod() const
    {
        const auto b = processor.bank();
        for (int i = (int) b->mods.size() - 1; i >= 0; --i)
            if (b->mods[(size_t) i].dest == index) return i;
        return -1;
    }

    void menu()
    {
        juce::PopupMenu m;
        const auto b = processor.bank();
        juce::Component::SafePointer<Knob> safe (this);
        if (canModulate (index))
        {
            juce::PopupMenu assign;
            for (int s = 0; s < gremlin::numSources; ++s)
                if (accepts (s))
                    assign.addItem (gremlin::sourceName (s), [safe, s] { if (safe) safe->processor.addMod (s, safe->index); });
            m.addSubMenu ("Modulate with", assign);
        }
        for (int i = 0; i < (int) b->mods.size(); ++i)
        {
            const auto mod = b->mods[(size_t) i];
            if (mod.dest != index) continue;
            juce::PopupMenu sub;
            for (int d : { 100, 75, 50, 25, 17, 10, -10, -25, -50, -75, -100 })
                sub.addItem (juce::String (d) + "%", [safe, i, d] { if (safe) safe->processor.editBank ([=] (gremlin::Bank& k) { if (i < (int) k.mods.size()) k.mods[(size_t) i].depth = (float) d / 100.0f; }); });
            sub.addItem ("Remove", [safe, i] { if (safe) safe->processor.editBank ([=] (gremlin::Bank& k) { if (i < (int) k.mods.size()) k.mods.erase (k.mods.begin() + i); }); });
            m.addSubMenu (juce::String (gremlin::sourceName (mod.source)) + "  " + juce::String (juce::roundToInt (mod.depth * 100)) + "%", sub);
        }
        m.addSeparator();
        const bool learning = processor.learnTarget.load() == index;
        const int cc = processor.ccFor (index);
        m.addItem (learning ? "Waiting for a MIDI knob... (click to cancel)" : "MIDI learn", [safe, learning] { if (safe) safe->processor.learnTarget = learning ? -1 : safe->index; });
        if (cc >= 0) m.addItem ("Forget MIDI CC " + juce::String (cc), [safe] { if (safe) safe->processor.clearCc (safe->index); });
        m.addItem ("Reset knob", [safe] { if (safe) safe->processor.setParam (safe->index, gremlin::defOf (safe->index).def); });
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this));
    }

    // Effects are shared by all notes, so only LFOs and macros can move them.
    bool accepts (int s) const { return index < gremlin::fxStart || s <= gremlin::srcLfo4 || (s >= gremlin::srcMacro1 && s <= gremlin::srcMacro4) || s == gremlin::srcRandom || s == gremlin::srcKey; }
    bool isInterestedInDragSource (const SourceDetails& d) override
    {
        if (! canModulate (index) || ! d.description.toString().startsWith ("mod:")) return false;
        return accepts (d.description.toString().substring (4).getIntValue());
    }
    void itemDragEnter (const SourceDetails&) override { hovering = true; repaint(); }
    void itemDragExit (const SourceDetails&) override { hovering = false; repaint(); }
    void itemDropped (const SourceDetails& d) override
    {
        hovering = false;
        processor.addMod (d.description.toString().substring (4).getIntValue(), index);
        repaint();
    }

    GremlinProcessor& processor;
    int index;
    bool hovering = false;
    float depthStart = 0;
    juce::Label label;
    Dial dial;
    std::unique_ptr<APVTS::SliderAttachment> attachment;
};

struct Choice : juce::ComboBox
{
    Choice (GremlinProcessor& p, int index)
    {
        const auto id = gremlin::paramId (index);
        tables = id.size() >= 5 && (id.find ("table") != std::string::npos || id.find ("Table") != std::string::npos);
        addItemList (choicesFor (id), 1);
        attachment = std::make_unique<APVTS::ComboBoxAttachment> (p.state, id, *this);
    }
    // The wavetable list is long, so it opens as a menu with a folder for each family.
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (! tables || ! isEnabled() || e.mods.isPopupMenu()) { juce::ComboBox::mouseDown (e); return; }
        juce::PopupMenu menu;
        std::vector<juce::PopupMenu> sub;
        juce::StringArray names;
        for (int i = 0; i < gremlin::numTables; ++i)
        {
            const juce::String cat = gremlin::tableCategory (i);
            int at = names.indexOf (cat);
            if (at < 0) { names.add (cat); sub.emplace_back(); at = names.size() - 1; }
            sub[(size_t) at].addItem (i + 1, gremlin::tableName (i), true, getSelectedId() == i + 1);
        }
        for (int c = 0; c < names.size(); ++c) menu.addSubMenu (names[c], sub[(size_t) c]);
        juce::Component::SafePointer<Choice> safe (this);
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMinimumWidth (getWidth()),
                            [safe] (int result) { if (safe != nullptr && result > 0) safe->setSelectedId (result, juce::sendNotificationSync); });
    }
    bool tables = false;
    std::unique_ptr<APVTS::ComboBoxAttachment> attachment;
};

struct Toggle : juce::ToggleButton
{
    Toggle (GremlinProcessor& p, int index, const juce::String& title) : juce::ToggleButton (title)
    {
        attachment = std::make_unique<APVTS::ButtonAttachment> (p.state, gremlin::paramId (index), *this);
    }
    std::unique_ptr<APVTS::ButtonAttachment> attachment;
};

// Drag one of these onto a knob.
struct SourceChip : juce::Component
{
    explicit SourceChip (int s) : source (s) { setMouseCursor (juce::MouseCursor::DraggingHandCursor); }
    void paint (juce::Graphics& g) override
    {
        g.setColour (selected ? accent : deep);
        g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (1), 6);
        g.setColour (selected ? deep : white);
        g.setFont (font (12.0f));
        g.drawText (juce::String (gremlin::sourceName (source)) + " +", getLocalBounds(), juce::Justification::centred);
    }
    void mouseDrag (const juce::MouseEvent&) override
    {
        if (auto* c = juce::DragAndDropContainer::findParentDragContainerFor (this))
            if (! c->isDragAndDropActive())
                c->startDragging ("mod:" + juce::String (source), this);
    }
    void mouseDown (const juce::MouseEvent&) override { if (onClick) onClick(); }
    std::function<void()> onClick;
    int source;
    bool selected = false;
};

// Harmonic bars you can paint with the mouse. Values run from 0 to 1.
struct BarPad : juce::Component
{
    std::function<std::vector<float>()> get;
    std::function<void (const std::vector<float>&)> set;

    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();
        g.setColour (deep);
        g.fillRoundedRectangle (r, 6);
        const auto v = dragging ? working : get();
        const int n = (int) v.size();
        g.setColour (accent);
        for (int i = 0; i < n; ++i)
            g.fillRect (r.getWidth() * (float) i / (float) n + 1.0f, r.getHeight() * (1 - v[(size_t) i]), r.getWidth() / (float) n - 2.0f, r.getHeight() * v[(size_t) i]);
    }
    void mouseDown (const juce::MouseEvent& e) override { working = get(); dragging = true; mouseDrag (e); }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        const int n = (int) working.size();
        if (n == 0) return;
        working[(size_t) juce::jlimit (0, n - 1, e.x * n / juce::jmax (1, getWidth()))] = juce::jlimit (0.0f, 1.0f, 1.0f - (float) e.y / (float) getHeight());
        repaint();
    }
    void mouseUp (const juce::MouseEvent&) override { dragging = false; set (working); repaint(); }
    std::vector<float> working;
    bool dragging = false;
};

// Point editor. Click: add a point. Drag a point: move it. Drag a line: bend it.
// Double-click or right-click a point: delete it.
struct CurveEditor : juce::Component
{
    std::function<gremlin::Points()> get;
    std::function<void (const gremlin::Points&)> set;
    std::function<float()> playhead;           // negative hides it
    bool live = false, snap = false;

    CurveEditor() { setMouseCursor (juce::MouseCursor::CrosshairCursor); }

    juce::Point<float> screen (float x, float y) const { return { 4 + x * ((float) getWidth() - 8), 4 + (1 - y) * ((float) getHeight() - 8) }; }
    juce::Point<float> value (juce::Point<float> p) const
    {
        float x = juce::jlimit (0.0f, 1.0f, (p.x - 4) / ((float) getWidth() - 8));
        float y = juce::jlimit (0.0f, 1.0f, 1 - (p.y - 4) / ((float) getHeight() - 8));
        if (snap) { x = std::round (x * 16) / 16; y = std::round (y * 8) / 8; }
        return { x, y };
    }

    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();
        g.setColour (deep);
        g.fillRoundedRectangle (r, 6);
        g.setColour (panel);
        for (int i = 1; i < 8; ++i) g.drawVerticalLine (juce::roundToInt (screen ((float) i / 8, 0).x), 2, r.getHeight() - 2);
        for (int i = 1; i < 4; ++i) g.drawHorizontalLine (juce::roundToInt (screen (0, (float) i / 4).y), 2, r.getWidth() - 2);

        const auto points = dragging ? working : get();
        if (points.size() < 2) return;
        juce::Path line;
        line.startNewSubPath (screen (points[0].x, points[0].y));
        for (size_t i = 1; i < points.size(); ++i)
        {
            const auto& a = points[i - 1];
            const auto& b = points[i];
            const int steps = std::abs (a.curve) > 0.001f ? 24 : 1;
            for (int k = 1; k <= steps; ++k)
            {
                float t = (float) k / (float) steps;
                const float shaped = std::abs (a.curve) > 0.001f ? std::pow (t, std::exp2 (a.curve * 3.0f)) : t;
                line.lineTo (screen (a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * shaped));
            }
        }
        glowPath (g, line, accent, 2.0f);
        g.setColour (white);
        for (const auto& p : points) g.fillEllipse (juce::Rectangle<float> (7, 7).withCentre (screen (p.x, p.y)));

        const float head = playhead ? playhead() : -1.0f;
        if (head >= 0.0f)
        {
            const float x = screen (head, 0).x;
            g.drawVerticalLine (juce::roundToInt (x), 0, r.getHeight());
            g.fillEllipse (juce::Rectangle<float> (9, 9).withCentre (screen (head, gremlin::pointValue (points, head))));
        }
    }

    int pointAt (juce::Point<float> p) const
    {
        for (size_t i = 0; i < working.size(); ++i)
            if (screen (working[i].x, working[i].y).getDistanceFrom (p) < 9.0f) return (int) i;
        return -1;
    }
    int segmentAt (float x) const
    {
        for (size_t i = 1; i < working.size(); ++i)
            if (x >= working[i - 1].x && x < working[i].x) return (int) i - 1;
        return -1;
    }
    void changed() { if (set) set (working); repaint(); }
    void insert (juce::Point<float> v)
    {
        if (working.size() >= 64) return;
        size_t at = 1;
        while (at < working.size() - 1 && working[at].x <= v.x) ++at;
        working.insert (working.begin() + (std::ptrdiff_t) at, { juce::jlimit (working[at - 1].x, working[at].x, v.x), v.y, 0 });
        moving = (int) at;
    }
    bool remove (int i)
    {
        if (i <= 0 || i >= (int) working.size() - 1) return false;     // the two ends stay
        working.erase (working.begin() + i);
        return true;
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        working = get();
        moving = bending = -1;
        if (working.size() < 2) return;
        dragging = true;
        moving = pointAt (e.position);
        if (e.mods.isPopupMenu()) { if (remove (moving)) changed(); moving = -1; return; }
        if (moving >= 0) return;
        const auto v = value (e.position);
        const int seg = segmentAt (v.x);
        if (seg >= 0 && std::abs (screen (v.x, gremlin::pointValue (working, v.x)).y - e.position.y) < 8.0f && ! snap)
        {
            bending = seg;
            startCurve = working[(size_t) seg].curve;
        }
        else { insert (v); if (live) changed(); }
        repaint();
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (moving >= 0)
        {
            const auto v = value (e.position);
            auto& p = working[(size_t) moving];
            p.y = v.y;
            if (moving > 0 && moving < (int) working.size() - 1) p.x = juce::jlimit (working[(size_t) moving - 1].x, working[(size_t) moving + 1].x, v.x);
        }
        else if (bending >= 0)
        {
            const bool rising = working[(size_t) bending + 1].y >= working[(size_t) bending].y;
            const float drag = (float) e.getDistanceFromDragStartY() / 80.0f;
            working[(size_t) bending].curve = juce::jlimit (-1.0f, 1.0f, startCurve + (rising ? drag : -drag));
        }
        else return;
        if (live) changed(); else repaint();
    }
    void mouseUp (const juce::MouseEvent&) override
    {
        if (moving >= 0 || bending >= 0) changed();
        dragging = false;
        moving = bending = -1;
        repaint();
    }
    void mouseDoubleClick (const juce::MouseEvent& e) override
    {
        working = get();
        const int i = pointAt (e.position);
        if (i >= 0) { if (remove (i)) changed(); }
        else if (working.size() >= 2) { insert (value (e.position)); changed(); }
        moving = -1;
    }

    gremlin::Points working;
    bool dragging = false;
    int moving = -1, bending = -1;
    float startCurve = 0;
};
} // namespace ui
