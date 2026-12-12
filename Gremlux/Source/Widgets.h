// Colours, knobs, drag sources and drawable displays.
#pragma once
#include "Processor.h"

namespace ui
{
const juce::Colour background { 0xff6669a0 }, panel { 0xff4d5084 }, deep { 0xff0e0e1f },
                   accent { 0xffd7d9f6 }, soft { 0xffa9acd8 }, white { 0xffffffff };

inline juce::Font font (float h, bool bold = true) { return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain)); }

struct Look : juce::LookAndFeel_V4
{
    Look()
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
        for (int i = 0; i < (int) b->mods.size(); ++i)
        {
            const auto mod = b->mods[(size_t) i];
            if (mod.dest != index) continue;
            juce::PopupMenu sub;
            for (int d : { 100, 75, 50, 25, 10, -10, -25, -50, -75, -100 })
                sub.addItem (juce::String (d) + "%", [safe, i, d] { if (safe) safe->processor.editBank ([=] (gremlin::Bank& k) { if (i < (int) k.mods.size()) k.mods[(size_t) i].depth = (float) d / 100.0f; }); });
            sub.addItem ("Remove", [safe, i] { if (safe) safe->processor.editBank ([=] (gremlin::Bank& k) { if (i < (int) k.mods.size()) k.mods.erase (k.mods.begin() + i); }); });
            m.addSubMenu (juce::String (gremlin::sourceName (mod.source)) + "  " + juce::String (juce::roundToInt (mod.depth * 100)) + "%", sub);
        }
        m.addItem ("Reset knob", [safe] { if (safe) safe->processor.setParam (safe->index, gremlin::defOf (safe->index).def); });
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this));
    }

    bool isInterestedInDragSource (const SourceDetails& d) override
    {
        if (! canModulate (index) || ! d.description.toString().startsWith ("mod:")) return false;
        const int s = d.description.toString().substring (4).getIntValue();
        // Effects are shared by all notes, so only LFOs and macros can move them.
        return index < gremlin::fxStart || s <= gremlin::srcLfo4 || (s >= gremlin::srcMacro1 && s <= gremlin::srcMacro4);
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
        addItemList (choicesFor (gremlin::paramId (index)), 1);
        attachment = std::make_unique<APVTS::ComboBoxAttachment> (p.state, gremlin::paramId (index), *this);
    }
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

// A display you can draw on with the mouse. Values run from 0 (bottom) to 1 (top).
struct DrawPad : juce::Component
{
    std::function<std::vector<float>()> get;
    std::function<void (const std::vector<float>&)> set;
    std::function<float()> playhead;
    bool bars = false;

    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();
        g.setColour (deep);
        g.fillRoundedRectangle (r, 6);
        g.setColour (panel);
        for (int i = 1; i < 8; ++i) g.drawVerticalLine (juce::roundToInt (r.getWidth() * (float) i / 8), 2, r.getHeight() - 2);
        g.drawHorizontalLine (juce::roundToInt (r.getHeight() * 0.5f), 2, r.getWidth() - 2);

        const auto v = dragging ? working : get();
        const int n = (int) v.size();
        if (n < 2) return;
        g.setColour (accent);
        if (bars)
            for (int i = 0; i < n; ++i)
                g.fillRect (r.getWidth() * (float) i / (float) n + 1.0f, r.getHeight() * (1 - v[(size_t) i]), r.getWidth() / (float) n - 2.0f, r.getHeight() * v[(size_t) i]);
        else
        {
            juce::Path p;
            for (int i = 0; i < n; ++i)
            {
                const juce::Point<float> pt (r.getWidth() * (float) i / (float) (n - 1), 3 + (r.getHeight() - 6) * (1 - v[(size_t) i]));
                if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
            }
            g.strokePath (p, juce::PathStrokeType (2.0f));
        }
        if (playhead)
        {
            g.setColour (white);
            g.drawVerticalLine (juce::roundToInt (playhead() * r.getWidth()), 0, r.getHeight());
        }
    }

    void mouseDown (const juce::MouseEvent& e) override { working = get(); dragging = true; last = -1; mouseDrag (e); }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        const int n = (int) working.size();
        if (n == 0) return;
        const int i = juce::jlimit (0, n - 1, (int) ((float) e.x / (float) getWidth() * (float) n));
        const float v = juce::jlimit (0.0f, 1.0f, 1.0f - (float) e.y / (float) getHeight());
        if (last < 0) { last = i; lastValue = v; }
        for (int j = std::min (i, last); j <= std::max (i, last); ++j)   // join fast strokes
            working[(size_t) j] = i == last ? v : lastValue + (v - lastValue) * (float) (j - last) / (float) (i - last);
        last = i; lastValue = v;
        repaint();
    }
    void mouseUp (const juce::MouseEvent&) override { dragging = false; set (working); repaint(); }

    std::vector<float> working;
    bool dragging = false;
    int last = -1;
    float lastValue = 0;
};
} // namespace ui
