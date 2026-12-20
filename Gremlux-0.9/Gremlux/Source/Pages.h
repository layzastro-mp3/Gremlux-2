// The sound view, the tabs and the pop-up editors.
#pragma once
#include "Widgets.h"

namespace ui
{
using namespace gremlin;

inline void section (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& title)
{
    g.setColour (panel);
    g.fillRoundedRectangle (r.toFloat(), 8);
    g.setColour (accent);
    g.setFont (font (13.0f));
    g.drawText (title, r.reduced (10, 6).removeFromTop (16), juce::Justification::centredLeft);
}

inline void warn (const juce::String& message)
{
    juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Gremlux", message);
}

// Holds controls that are created from parameter indices.
// A small screen showing one number, like Serum's pitch boxes. Drag up and down to change; double-click resets.
struct NumberBox : juce::Slider, juce::DragAndDropTarget
{
    NumberBox (GremlinProcessor& p, int paramIndex, std::function<juce::String (double)> format)
        : juce::Slider (juce::Slider::LinearBarVertical, juce::Slider::NoTextBox), processor (p), index (paramIndex)
    {
        const auto& d = gremlin::defOf (index);
        setDoubleClickReturnValue (true, d.def);
        setSliderSnapsToMousePosition (false);
        setVelocityBasedMode (d.kind == 0);
        setMouseDragSensitivity (d.kind == 1 ? 80 : 160);
        attachment = std::make_unique<APVTS::SliderAttachment> (p.state, gremlin::paramId (index), *this);
        textFromValueFunction = std::move (format);       // after the attachment, which sets its own
        setTooltip (tipFor (index) + "  Drag up or down to change. Drop an LFO or envelope on it to modulate; drag the coloured bar to set the amount.");
    }

    std::vector<int> slots() const
    {
        std::vector<int> s;
        const auto b = processor.bank();
        for (int i = 0; i < (int) b->mods.size(); ++i) if (b->mods[(size_t) i].dest == index) s.push_back (i);
        return s;
    }
    // The coloured bars along the bottom edge are the modulation depth. Returns the mod slot under the pointer.
    int barAt (juce::Point<float> p) const
    {
        const auto s = slots();
        for (int j = 0; j < (int) s.size() && j < 3; ++j)
            if (std::abs (p.y - ((float) getHeight() - 3.0f - 4.0f * (float) j)) <= 2.5f) return s[(size_t) j];
        return -1;
    }
    void setDepth (int slot, float depth)
    {
        processor.editBank ([=] (gremlin::Bank& b) { if (slot < (int) b.mods.size()) b.mods[(size_t) slot].depth = depth; });
    }
    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();
        g.setColour (deep);
        g.fillRoundedRectangle (r, 5);
        g.setColour (hovering ? white : soft);
        g.drawRoundedRectangle (r.reduced (0.5f), 5, hovering ? 2.0f : 1.0f);
        g.setColour (white);
        g.setFont (font (15.0f));
        g.drawText (getTextFromValue (getValue()), getLocalBounds(), juce::Justification::centred);
        const auto b = processor.bank();
        const float value = (float) valueToProportionOfLength (getValue());
        const auto s = slots();
        for (int j = 0; j < (int) s.size() && j < 3; ++j)
        {
            const auto& m = b->mods[(size_t) s[(size_t) j]];
            const float lo = juce::jlimit (0.0f, 1.0f, gremlin::isBipolar (m.source) ? value - std::abs (m.depth) : value);
            const float hi = juce::jlimit (0.0f, 1.0f, value + (gremlin::isBipolar (m.source) ? std::abs (m.depth) : m.depth));
            g.setColour (juce::Colour (0xff7df2ff));
            g.fillRect (juce::Rectangle<float> (r.getX() + 6 + lo * (r.getWidth() - 12), r.getBottom() - 4.5f - 4.0f * (float) j, std::max (2.0f, (hi - lo) * (r.getWidth() - 12)), 3.0f));
        }
        if (dragging >= 0)
        {
            g.setColour (juce::Colour (0xff7df2ff));
            g.setFont (font (11.0f));
            g.drawText (juce::String (juce::roundToInt (shown * 100)) + "%", getLocalBounds().removeFromTop (14), juce::Justification::centred);
        }
    }
    void mouseMove (const juce::MouseEvent& e) override
    {
        setMouseCursor (barAt (e.position) >= 0 ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::NormalCursor);
        juce::Slider::mouseMove (e);
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu()) { menu(); return; }
        dragging = barAt (e.position);
        if (dragging >= 0)
        {
            start = processor.bank()->mods[(size_t) dragging].depth;
            if (e.getNumberOfClicks() > 1) { setDepth (dragging, 0.25f); dragging = -1; }
            return;
        }
        juce::Slider::mouseDown (e);
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu()) return;
        if (dragging >= 0)
        {
            shown = juce::jlimit (-1.0f, 1.0f, start + (float) e.getDistanceFromDragStartX() / ((float) getWidth() * 0.5f));
            setDepth (dragging, shown);
            repaint();
            return;
        }
        juce::Slider::mouseDrag (e);
    }
    void mouseUp (const juce::MouseEvent& e) override
    {
        if (dragging >= 0) { dragging = -1; repaint(); return; }
        juce::Slider::mouseUp (e);
    }
    void menu()
    {
        juce::PopupMenu m, assign;
        juce::Component::SafePointer<NumberBox> safe (this);
        for (int s = 0; s < gremlin::numSources; ++s)
            assign.addItem (gremlin::sourceName (s), [safe, s] { if (safe) safe->processor.addMod (s, safe->index); });
        m.addSubMenu ("Modulate with", assign);
        const auto b = processor.bank();
        for (int i = 0; i < (int) b->mods.size(); ++i)
        {
            if (b->mods[(size_t) i].dest != index) continue;
            juce::PopupMenu sub;
            for (int d : { 100, 75, 50, 25, 10, -10, -25, -50, -75, -100 })
                sub.addItem (juce::String (d) + "%", [safe, i, d] { if (safe) safe->setDepth (i, (float) d / 100.0f); });
            sub.addItem ("Remove", [safe, i] { if (safe) safe->processor.editBank ([=] (gremlin::Bank& k) { if (i < (int) k.mods.size()) k.mods.erase (k.mods.begin() + i); }); });
            m.addSubMenu (juce::String (gremlin::sourceName (b->mods[(size_t) i].source)) + "  " + juce::String (juce::roundToInt (b->mods[(size_t) i].depth * 100)) + "%", sub);
        }
        m.addSeparator();
        m.addItem ("Reset", [safe] { if (safe) safe->processor.setParam (safe->index, gremlin::defOf (safe->index).def); });
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this));
    }
    bool isInterestedInDragSource (const SourceDetails& d) override { return d.description.toString().startsWith ("mod:"); }
    void itemDragEnter (const SourceDetails&) override { hovering = true; repaint(); }
    void itemDragExit (const SourceDetails&) override { hovering = false; repaint(); }
    void itemDropped (const SourceDetails& d) override
    {
        hovering = false;
        processor.addMod (d.description.toString().substring (4).getIntValue(), index);
        repaint();
    }

    GremlinProcessor& processor;
    int index, dragging = -1;
    bool hovering = false;
    float start = 0, shown = 0;
    std::unique_ptr<APVTS::SliderAttachment> attachment;
};

struct Page : juce::Component
{
    explicit Page (GremlinProcessor& p) : processor (p) {}

    template <typename T> T* add (T* c, int x, int y, int w, int h) { owned.add (c); addAndMakeVisible (c); c->setBounds (x, y, w, h); return c; }
    NumberBox* numberBox (int index, const juce::String& text, int x, int y, int w, std::function<juce::String (double)> format)
    {
        auto* name = add (new juce::Label ({}, text), x, y, w, 14);
        name->setFont (font (12.0f));
        name->setJustificationType (juce::Justification::centred);
        name->setInterceptsMouseClicks (false, false);
        return add (new NumberBox (processor, index, std::move (format)), x + 2, y + 16, w - 4, 30);
    }
    Knob* knob (int index, const juce::String& text, int x, int y, int w = 62, int h = 78) { return add (new Knob (processor, index, text), x, y, w, h); }
    Choice* choice (int index, int x, int y, int w) { return add (new Choice (processor, index), x, y, w, 22); }
    Toggle* toggle (int index, const juce::String& text, int x, int y, int w) { return add (new Toggle (processor, index, text), x, y, w, 22); }
    juce::TextButton* button (const juce::String& text, int x, int y, int w, std::function<void()> action, int h = 22)
    {
        auto* b = add (new juce::TextButton (text), x, y, w, h);
        b->onClick = std::move (action);
        return b;
    }
    void choose (const char* folderName, const char* pattern, bool save, std::function<void (juce::File)> done)
    {
        chooser = std::make_unique<juce::FileChooser> (save ? "Save" : "Open", GremlinProcessor::folder (folderName), pattern);
        const int mode = save ? juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting
                              : juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles;
        juce::Component::SafePointer<Page> safe (this);
        chooser->launchAsync (mode, [safe, done] (const juce::FileChooser& c) { if (safe != nullptr && c.getResult() != juce::File()) done (c.getResult()); });
    }
    virtual void refresh() {}

    GremlinProcessor& processor;
    juce::OwnedArray<juce::Component> owned;
    std::unique_ptr<juce::FileChooser> chooser;
};

inline bool isAudioFile (const juce::String& path) { return juce::File (path).hasFileExtension ("wav;aif;aiff;flac;ogg"); }

// Stacked frames of a wavetable, with the playing position highlighted.
inline void drawWavetable (juce::Graphics& g, juce::Rectangle<float> r, const Wavetable& t, float position)
{
    auto draw = [&] (float framePos, float depth, juce::Colour colour, float thickness)
    {
        juce::Path p;
        const float w = r.getWidth() * 0.74f, x0 = r.getX() + 8 + depth * (r.getWidth() - w - 16);
        const float y0 = r.getBottom() - r.getHeight() * 0.3f - depth * r.getHeight() * 0.4f, amp = r.getHeight() * 0.25f;
        for (int i = 0; i <= 128; ++i)
        {
            const float v = t.read (std::min (i / 128.0, 0.99999), framePos, 0);
            const juce::Point<float> pt (x0 + w * (float) i / 128.0f, y0 - v * amp);
            if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
        }
        glowPath (g, p, colour, thickness);
    };
    const int shown = std::min (t.numFrames(), 10);
    for (int i = shown - 1; i >= 0; --i)
    {
        const float f = shown > 1 ? (float) i / (float) (shown - 1) : 0.0f;
        draw (f, f, background.withAlpha (0.7f), 1.0f);
    }
    draw (position, position, white, 2.0f);
}

struct OscPanel : Page, juce::FileDragAndDropTarget
{
    OscPanel (GremlinProcessor& p, int soundIndex, int oscIndex, std::function<void (int, int)> openWave)
        : Page (p), sound (soundIndex), osc (oscIndex), base (soundStart (soundIndex)), k (oscKeys (oscIndex)), edit (std::move (openWave))
    {
        toggle (base + k.on, osc == 0 ? "OSC A" : "OSC B", 6, 6, 80);
        table = choice (base + k.table, 92, 6, 240);
        load = button ("Load audio...", 92, 6, 240, [this]
        {
            choose ("Samples", "*.wav;*.aif;*.aiff;*.flac;*.ogg", false, [this] (juce::File f) { use (f); });
        });
        previous = button ("<", 338, 6, 24, [this] { step (-1); });
        next = button (">", 364, 6, 24, [this] { step (1); });

        auto signedText = [] (double v, const char* unit, int places) { return (v > 0 ? "+" : "") + juce::String (v, places) + unit; };
        numberBox (base + k.oct, "Octave", 10, 36, 92, [=] (double v) { return signedText (v, " oct", 0); });
        numberBox (base + k.semi, "Semitone", 104, 36, 92, [=] (double v) { return signedText (v, " st", 0); });
        numberBox (base + k.fine, "Fine", 198, 36, 92, [=] (double v) { return signedText (v, " ct", 0); });
        numberBox (base + k.tune, "Coarse", 292, 36, 92, [=] (double v) { return signedText (v, " st", 1); });

        choice (base + k.mode, 8, 104, 150);
        warpType = choice (base + k.warpType, 238, 104, 150);
        loop = toggle (base + k.loop, "Loop", 310, 104, 76);
        pencil = button (juce::String::charToString (0x270e), 356, 134, 28, [this] { edit (sound, osc); });

        const int y1 = 240, y2 = 320, w = 76;
        knob (base + k.unison, "Unison", 8, y1, w);
        knob (base + k.detune, "Detune", 8 + w, y1, w);
        knob (base + k.blend, "Blend", 8 + 2 * w, y1, w);
        phase = knob (base + k.phase, "Phase", 8 + 3 * w, y1, w);
        random = knob (base + k.rand, "Rand", 8 + 4 * w, y1, w);
        grain = knob (base + k.grain, "Size", 8 + 3 * w, y1, w);
        density = knob (base + k.density, "Density", 8 + 4 * w, y1, w);

        position = knob (base + k.pos, "Wave", 8, y2, w);
        warp = knob (base + k.warp, "Warp", 8 + w, y2, w);
        spray = knob (base + k.spray, "Spray", 8 + w, y2, w);
        knob (base + k.pan, "Pan", 8 + 3 * w, y2, w);
        knob (base + k.level, "Level", 8 + 4 * w, y2, w);
        update();
    }

    int mode() const { return (int) processor.getParam (base + k.mode); }

    void update()
    {
        const int m = mode();
        shownMode = m;
        table->setVisible (m == 0);
        previous->setVisible (m == 0); next->setVisible (m == 0);
        pencil->setVisible (m == 0);
        load->setVisible (m != 0);
        phase->setVisible (m != 2); random->setVisible (m != 2);
        grain->setVisible (m == 2); density->setVisible (m == 2); spray->setVisible (m == 2);
        warp->setVisible (m != 2); warp->setEnabled (m == 0);
        warpType->setVisible (m == 0);
        loop->setVisible (m == 1);
        position->label.setText (m == 0 ? "Wave" : m == 1 ? "Start" : "Position", juce::dontSendNotification);
        repaint();
    }

    void step (int by)
    {
        const int n = (int) processor.getParam (base + k.table);
        processor.setParam (base + k.table, (float) ((n + by + numTables) % numTables));
    }
    void use (const juce::File& f)
    {
        if (mode() == 0) processor.setParam (base + k.mode, 1);
        processor.setParam (base + k.on, 1);
        if (! processor.loadSample (f, base + k.sample)) warn ("Gremlux couldn't read \"" + f.getFileName() + "\" as audio. It can open wav, aiff, flac, ogg and mp3 files.");
        update();
    }
    // Any file is accepted so a drop from another program never gets ignored; unreadable ones say why.
    bool isInterestedInFileDrag (const juce::StringArray& files) override { return files.size() > 0; }
    void fileDragEnter (const juce::StringArray&, int, int) override { dropHover = true; repaint(); }
    void fileDragExit (const juce::StringArray&) override { dropHover = false; repaint(); }
    void filesDropped (const juce::StringArray& files, int, int) override { dropHover = false; repaint(); use (juce::File (files[0])); }
    bool dropHover = false;

    void paintOverChildren (juce::Graphics& g) override
    {
        if (! dropHover) return;
        g.setColour (white);
        g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (2), 8, 3);
        g.setColour (deep.withAlpha (0.55f));
        g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (3), 8);
        g.setColour (white);
        g.setFont (font (16.0f));
        g.drawText ("Drop to load into " + juce::String (osc == 0 ? "Osc A" : "Osc B"), getLocalBounds(), juce::Justification::centred);
    }
    void paint (juce::Graphics& g) override
    {
        g.setColour (panel);
        g.fillRoundedRectangle (getLocalBounds().toFloat(), 8);
        const juce::Rectangle<float> screen (8, 130, 380, 106);
        g.setColour (deep);
        g.fillRoundedRectangle (screen, 6);
        const auto bank = processor.bank();
        const float pos = osc == 0 ? processor.wavePosition.load() : processor.wavePositionB.load();
        const float at = sound == 0 ? pos : processor.getParam (base + k.pos);

        if (mode() == 0)
            drawWavetable (g, screen, bank->table ((int) processor.getParam (base + k.table)), at);
        else
        {
            const auto& s = bank->samples[(size_t) processor.getParam (base + k.sample)];
            g.setColour (accent);
            g.setFont (font (13.0f));
            if (s == nullptr)
                g.drawText ("Drop an audio file here", screen, juce::Justification::centred);
            else
            {
                const int w = (int) screen.getWidth();
                for (int x = 0; x < w; ++x)
                {
                    const size_t a = (size_t) x * s->data.size() / (size_t) w, b = std::max (a + 1, (size_t) (x + 1) * s->data.size() / (size_t) w);
                    float peak = 0;
                    for (size_t i = a; i < b && i < s->data.size(); i += 1 + (b - a) / 64) peak = std::max (peak, std::abs (s->data[i]));
                    g.drawVerticalLine ((int) screen.getX() + x, screen.getCentreY() - peak * 48, screen.getCentreY() + peak * 48 + 1);
                }
                g.setColour (white);
                g.drawVerticalLine ((int) (screen.getX() + screen.getWidth() * processor.getParam (base + k.pos)), screen.getY(), screen.getBottom());
                g.drawText (juce::String (s->name), screen.reduced (8, 4), juce::Justification::bottomLeft);
            }
        }
    }
    void refresh() override { if (shownMode != mode()) update(); repaint (0, 128, getWidth(), 110); }

    int sound, osc, base, shownMode = -1;
    const OscKeys& k;
    std::function<void (int, int)> edit;
    Choice* table; Choice* warpType;
    juce::TextButton *load, *previous, *next, *pencil;
    Knob *phase, *random, *grain, *density, *position, *warp, *spray;
    Toggle* loop;
};

struct NoisePanel : Page, juce::FileDragAndDropTarget
{
    NoisePanel (GremlinProcessor& p, int soundIndex) : Page (p), sound (soundIndex), base (soundStart (soundIndex))
    {
        choice (base + sNoiseType, 8, 28, 134);
        knob (base + sNoise, "Level", 40, 60, 70, 82);
        load = button ("Load noise...", 14, 148, 122, [this]
        {
            choose ("Samples", "*.wav;*.aif;*.aiff;*.flac;*.ogg", false, [this] (juce::File f) { use (f); });
        });
        knob (base + sFm, "FM to A", 40, 202, 70, 78);
        knob (base + sRatio, "FM Ratio", 40, 284, 70, 78);
        choice (base + sFmSource, 8, 368, 134);
    }
    void use (const juce::File& f)
    {
        processor.setParam (base + sNoiseType, 4);
        if (processor.getParam (base + sNoise) <= 0.0f) processor.setParam (base + sNoise, 0.5f);
        if (! processor.loadSample (f, base + sNoiseSample)) warn ("Gremlux couldn't read \"" + f.getFileName() + "\" as audio. It can open wav, aiff, flac, ogg and mp3 files.");
        repaint();
    }
    bool isInterestedInFileDrag (const juce::StringArray& files) override { return files.size() > 0; }
    void fileDragEnter (const juce::StringArray&, int, int) override { dropHover = true; repaint(); }
    void fileDragExit (const juce::StringArray&) override { dropHover = false; repaint(); }
    void filesDropped (const juce::StringArray& files, int, int) override { dropHover = false; repaint(); use (juce::File (files[0])); }
    bool dropHover = false;
    void paintOverChildren (juce::Graphics& g) override
    {
        if (! dropHover) return;
        g.setColour (white);
        g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (2), 8, 3);
    }
    void paint (juce::Graphics& g) override
    {
        section (g, getLocalBounds(), "NOISE");
        if ((int) processor.getParam (base + sNoiseType) == 4)
        {
            const auto bank = processor.bank();
            const auto& s = bank->samples[(size_t) processor.getParam (base + sNoiseSample)];
            g.setColour (white);
            g.setFont (font (11.0f, false));
            g.drawText (s == nullptr ? juce::String ("or drop a file") : juce::String (s->name), 6, 172, 138, 16, juce::Justification::centred);
        }
        g.setColour (soft);
        g.fillRect (12, 194, 126, 1);
    }
    void refresh() override { load->setVisible ((int) processor.getParam (base + sNoiseType) == 4); repaint (0, 170, getWidth(), 22); }

    int sound, base;
    juce::TextButton* load;
};

struct FilterPanel : Page
{
    FilterPanel (GremlinProcessor& p, int soundIndex, int which, std::function<void (int)> openFilter)
        : Page (p), base (soundStart (soundIndex)), index (which), edit (std::move (openFilter))
    {
        choice (base + typeKey(), 8, 5, 190);
        button (juce::String::charToString (0x270e), 202, 5, 28, [this] { edit (base / numSound * 2 + index); });
        if (index == 1) toggle (base + sSeries, "Series", 236, 5, 76);
        knob (base + cutoffKey(), "Cutoff", 14, 196, 90, 86);
        knob (base + resoKey(), "Reso", 114, 196, 90, 86);
        knob (base + (index == 0 ? sKey1 : sKey2), "Key Trk", 214, 196, 90, 86);
        const int routes[2][3] = { { sF1A, sF1B, sF1N }, { sF2A, sF2B, sF2N } };
        const char* names[] = { "A", "B", "N" };
        for (int i = 0; i < 3; ++i)
        {
            auto* route = add (new juce::TextButton (names[i]), 70 + i * 60, 322, 56, 30);
            route->setClickingTogglesState (true);
            attachments.add (new APVTS::ButtonAttachment (p.state, paramId (base + routes[index][i]), *route));
        }
        auto* label = add (new juce::Label ({}, "This filter processes:"), 40, 296, 240, 18);
        label->setFont (font (12.0f));
        label->setJustificationType (juce::Justification::centred);
    }
    ~FilterPanel() override { attachments.clear(); }
    int typeKey() const { return index == 0 ? sFilter : sF2Type; }
    int cutoffKey() const { return index == 0 ? sCutoff : sF2Cutoff; }
    int resoKey() const { return index == 0 ? sReso : sF2Reso; }
    juce::Rectangle<float> screen() const { return { 8, 34, 302, 150 }; }

    // Drag across the graph: left-right is cutoff, up-down is resonance.
    void mouseDown (const juce::MouseEvent& e) override { dragging = screen().contains (e.position); mouseDrag (e); }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (! dragging) return;
        const auto r = screen();
        const float x = juce::jlimit (0.0f, 1.0f, (e.position.x - r.getX()) / r.getWidth());
        processor.setParam (base + cutoffKey(), 20.0f * std::pow (1000.0f, x));
        processor.setParam (base + resoKey(), juce::jlimit (0.0f, 1.0f, 1.0f - (e.position.y - r.getY()) / r.getHeight()));
        repaint();
    }

    // Blend neighbouring bins so the low end draws as a smooth line.
    static float magnitude (const std::vector<std::complex<float>>& d, float bin)
    {
        const int i = juce::jlimit (1, (int) d.size() / 2 - 1, (int) bin);
        const float t = juce::jlimit (0.0f, 1.0f, bin - (float) i);
        return std::abs (d[(size_t) i]) * (1.0f - t) + std::abs (d[(size_t) i + 1]) * t;
    }

    // Measured response: run an impulse through the real filter, then FFT it.
    void paint (juce::Graphics& g) override
    {
        section (g, getLocalBounds(), {});
        const auto r = screen();
        g.setColour (deep);
        g.fillRoundedRectangle (r, 6);
        constexpr int n = 4096;
        constexpr float sr = 48000.0f;
        const auto bank = processor.bank();
        probe.reset();
        probe.set ((int) processor.getParam (base + typeKey()), processor.getParam (base + cutoffKey()), processor.getParam (base + resoKey()), sr, *bank);
        std::vector<std::complex<float>> d (n);
        for (int i = 0; i < n; ++i) d[(size_t) i] = probe.tick (i == 0 ? 0.25f : 0.0f) * 4.0f;
        fft (d.data(), n, false);
        juce::Path path;
        for (int x = 0; x <= 150; ++x)
        {
            const float hz = 20.0f * std::pow (1000.0f, (float) x / 150.0f);
            const float db = juce::Decibels::gainToDecibels (magnitude (d, hz / sr * n), -48.0f);
            const juce::Point<float> pt (r.getX() + r.getWidth() * (float) x / 150.0f, juce::jmap (juce::jlimit (-36.0f, 18.0f, db), -36.0f, 18.0f, r.getBottom() - 2, r.getY() + 2));
            if (x == 0) path.startNewSubPath (pt); else path.lineTo (pt);
        }
        glowPath (g, path, accent, 2.0f);
        g.setColour (white);
        const float cx = r.getX() + r.getWidth() * std::log (processor.getParam (base + cutoffKey()) / 20.0f) / std::log (1000.0f);
        g.fillEllipse (juce::Rectangle<float> (8, 8).withCentre ({ cx, r.getBottom() - processor.getParam (base + resoKey()) * r.getHeight() }));
    }
    void refresh() override { repaint (screen().toNearestInt()); }

    int base, index;
    bool dragging = false;
    std::function<void (int)> edit;
    Filter probe;
    juce::OwnedArray<APVTS::ButtonAttachment> attachments;
};

// Amp envelope and output, envelope 2, and the less used pitch and send knobs.
struct EnvPanel : Page
{
    EnvPanel (GremlinProcessor& p, int soundIndex) : Page (p), base (soundStart (soundIndex))
    {
        const int keys[] = { sAttack, sDecay, sSustain, sRelease }, out[] = { sDrive, sCrush, sPan, sLevel };
        const char* outNames[] = { "Drive", "Crush", "Out Pan", "Out Level" };
        const char* adsr[] = { "Attack", "Decay", "Sustain", "Release" };
        for (int i = 0; i < 4; ++i)
        {
            pages[0].add (knob (base + keys[i], adsr[i], 10 + i * 94, 104, 90, 76));
            pages[0].add (knob (base + out[i], outNames[i], 10 + i * 94, 180, 90, 76));
            pages[1].add (knob (globalStart + gEnvA + i, adsr[i], 10 + i * 94, 104, 90, 76));
            pages[2].add (knob (globalStart + gEnv3A + i, adsr[i], 10 + i * 94, 104, 90, 76));
        }
        pages[1].add (add (new SourceChip (srcEnv2), 130, 196, 130, 26));
        pages[2].add (add (new SourceChip (srcEnv3), 130, 196, 130, 26));
        const int extra[] = { sPitchEnv, sPitchDecay, sSendDelay, sSendReverb };
        for (int i = 0; i < 4; ++i) pages[3].add (knob (base + extra[i], soundDefs()[(size_t) extra[i]].name, 10 + i * 94, 70, 90, 80));
        auto* label = add (new juce::Label ({}, "Choke group"), 100, 176, 100, 22);
        pages[3].add (label);
        pages[3].add (choice (base + sChoke, 204, 176, 70));
        const char* tabs[] = { "Amp", "Env 2", "Env 3", "More" };
        for (int i = 0; i < 4; ++i) buttons.add (button (tabs[i], 150 + i * 58, 4, 54, [this, i] { show (i); }));
        show (0);
    }
    void show (int which)
    {
        tab = which;
        for (int i = 0; i < 4; ++i)
        {
            for (auto* c : pages[i]) c->setVisible (i == which);
            buttons[i]->setToggleState (i == which, juce::dontSendNotification);
        }
        repaint();
    }
    void paint (juce::Graphics& g) override
    {
        section (g, getLocalBounds(), "ENVELOPE");
        if (tab == 3) return;
        const juce::Rectangle<float> r (8, 30, 380, 70);
        g.setColour (deep);
        g.fillRoundedRectangle (r, 6);
        const int first = tab == 0 ? base + sAttack : tab == 1 ? globalStart + gEnvA : globalStart + gEnv3A;
        const float a = std::sqrt (processor.getParam (first)), d = std::sqrt (processor.getParam (first + (tab == 0 ? sDecay - sAttack : 1))),
                    s = processor.getParam (first + (tab == 0 ? sSustain - sAttack : 2)), rel = std::sqrt (processor.getParam (first + (tab == 0 ? sRelease - sAttack : 3))), hold = 0.6f;
        const float scale = (r.getWidth() - 8) / (a + d + hold + rel), bottom = r.getBottom() - 4, top = r.getY() + 4;
        const float sy = bottom - s * (bottom - top);
        juce::Path p;
        float x = r.getX() + 4;
        p.startNewSubPath (x, bottom);
        x += a * scale; p.lineTo (x, top);
        p.quadraticTo (x + d * scale * 0.2f, sy, x + d * scale, sy); x += d * scale;
        x += hold * scale; p.lineTo (x, sy);
        p.quadraticTo (x + rel * scale * 0.2f, bottom, x + rel * scale, bottom);
        glowPath (g, p, accent, 2.0f);
    }
    void refresh() override { repaint (8, 30, 380, 70); }

    int base, tab = 0;
    juce::Array<juce::Component*> pages[4];
    juce::Array<juce::TextButton*> buttons;
};

// Oscillators, noise and filters for one sound, laid out on 1280 x 400.
struct SoundView : Page
{
    SoundView (GremlinProcessor& p, int soundIndex, std::function<void (int, int)> openWave, std::function<void (int)> openFilter) : Page (p)
    {
        parts.add (add (new OscPanel (p, soundIndex, 0, openWave), 4, 0, 396, 400));
        parts.add (add (new OscPanel (p, soundIndex, 1, openWave), 404, 0, 396, 400));
        parts.add (add (new NoisePanel (p, soundIndex), 804, 0, 150, 400));
        parts.add (add (new FilterPanel (p, soundIndex, 0, openFilter), 958, 32, 318, 368));
        parts.add (add (new FilterPanel (p, soundIndex, 1, openFilter), 958, 32, 318, 368));
        for (int i = 0; i < 2; ++i)
            tabs.add (button (i == 0 ? "FILTER 1" : "FILTER 2", 962 + i * 158, 2, 154, [this, i] { showFilter (i); }, 28));
        showFilter (0);
    }
    void showFilter (int which)
    {
        parts[3]->setVisible (which == 0);
        parts[4]->setVisible (which == 1);
        tabs[0]->setToggleState (which == 0, juce::dontSendNotification);
        tabs[1]->setToggleState (which == 1, juce::dontSendNotification);
    }
    juce::Array<juce::TextButton*> tabs;
    void refresh() override { for (auto* c : parts) if (c->isVisible()) c->refresh(); }
    juce::Array<Page*> parts;
};

inline void mutateMenu (GremlinProcessor& processor, int sound, juce::Component* target)
{
    juce::PopupMenu m;
    auto* p = &processor;
    m.addItem ("Everything", [p, sound] { p->mutate (sound, 7); });
    m.addItem ("Just the oscillators", [p, sound] { p->mutate (sound, 1); });
    m.addItem ("Just the filter", [p, sound] { p->mutate (sound, 2); });
    m.addItem ("Just the envelope", [p, sound] { p->mutate (sound, 4); });
    m.addItem ("Just the effects", [p] { p->mutateFx(); });
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (target));
}

struct DrumsPage : Page
{
    struct Pad : juce::Component
    {
        Pad (DrumsPage& o, int n) : owner (o), number (n) {}
        void paint (juce::Graphics& g) override
        {
            static const char* names[] = { "Kick", "Snare", "Clap", "Cl Hat", "Op Hat", "Lo Tom", "Hi Tom", "Rim",
                                           "Bell", "Zap", "Glitch", "Sub", "Crash", "Perc", "Riser", "Vox" };
            const bool on = owner.processor.selectedPad.load() == number;
            g.setColour (on ? accent : deep);
            g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (2), 6);
            g.setColour (on ? deep : white);
            g.setFont (font (11.0f));
            g.drawText (names[number], getLocalBounds().translated (0, -7), juce::Justification::centred);
            g.setFont (font (10.0f, false));
            g.drawText (juce::MidiMessage::getMidiNoteName (firstPadNote + number, true, true, 5), getLocalBounds().translated (0, 9), juce::Justification::centred);
        }
        // Clicking selects the pad and plays it (playing needs Drums mode).
        void mouseDown (const juce::MouseEvent&) override
        {
            owner.processor.keyboard.noteOn (1, firstPadNote + number, 0.9f);
            owner.select (number);
        }
        void mouseUp (const juce::MouseEvent&) override { owner.processor.keyboard.noteOff (1, firstPadNote + number, 0.0f); }
        DrumsPage& owner;
        int number;
    };

    DrumsPage (GremlinProcessor& p, std::function<void (int, int)> w, std::function<void (int)> f) : Page (p), openWave (std::move (w)), openFilter (std::move (f))
    {
        for (int i = 0; i < numPads; ++i)
        {
            auto* pad = pads.add (new Pad (*this, i));
            addAndMakeVisible (pad);
            pad->setBounds (8 + (i % 4) * 50, 28 + (3 - i / 4) * 52, 50, 52);
        }
        auto* m = button ("Mutate pad", 40, 246, 130, [] {}, 24);
        m->onClick = [this, m] { mutateMenu (processor, processor.selectedPad.load() + 1, m); };
        select (processor.selectedPad.load());
    }

    void select (int n)
    {
        processor.selectedPad = n;
        view = std::make_unique<SoundView> (processor, n + 1, openWave, openFilter);
        addAndMakeVisible (*view);
        view->setTransform (juce::AffineTransform::scale (0.838f).translated (206, 0));
        view->setBounds (0, 0, 1276, 400);
        if (onSelect) onSelect (n + 1);
        repaint();
    }
    void refresh() override { if (view != nullptr) view->refresh(); }
    void paint (juce::Graphics& g) override
    {
        section (g, { 4, 0, 208, 400 }, "PADS  (Mode: Drums)");
        g.setColour (white);
        g.setFont (font (13.0f));
        g.drawText ("Editing pad " + juce::String (processor.selectedPad.load() + 1) + "  (envelope is below)", 214, 344, 400, 20, juce::Justification::centredLeft);
        g.setFont (font (12.0f, false));
        g.drawFittedText ("Hold in the piano roll to glitch the kit:\nC2 Stutter\nC#2 Melt\nD2 Shred\nD#2 Freeze\nE2 Robot\nF2 Monster",
                          12, 276, 192, 122, juce::Justification::topLeft, 7);
    }

    std::function<void (int, int)> openWave;
    std::function<void (int)> openFilter;
    std::function<void (int)> onSelect;
    juce::OwnedArray<Pad> pads;
    std::unique_ptr<SoundView> view;
};

struct ModPage : Page
{
    explicit ModPage (GremlinProcessor& p) : Page (p)
    {
        view.setViewedComponent (&list, false);
        view.setScrollBarsShown (true, false);
        addAndMakeVisible (view);
        view.setBounds (14, 34, 1250, 356);
    }
    void rebuild()
    {
        rows.clear();
        const auto bank = processor.bank();
        list.setSize (1000, juce::jmax (1, (int) bank->mods.size()) * 30);
        for (int i = 0; i < (int) bank->mods.size(); ++i)
        {
            const auto m = bank->mods[(size_t) i];
            auto* name = new juce::Label ({}, juce::String (sourceName (m.source)) + "   >   " + processor.params[(size_t) m.dest]->getName (64));
            auto* depth = new juce::Slider (juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight);
            depth->setRange (-100, 100, 1);
            depth->setValue (m.depth * 100, juce::dontSendNotification);
            depth->onValueChange = [this, i, depth] { const float d = (float) depth->getValue() / 100.0f;
                processor.editBank ([=] (Bank& b) { if (i < (int) b.mods.size()) b.mods[(size_t) i].depth = d; });
                seen = processor.bankVersion.load(); };
            auto* remove = new juce::TextButton ("Remove");
            remove->onClick = [this, i] { processor.editBank ([=] (Bank& b) { if (i < (int) b.mods.size()) b.mods.erase (b.mods.begin() + i); }); };
            for (auto* c : std::initializer_list<juce::Component*> { name, depth, remove }) { rows.add (c); list.addAndMakeVisible (c); }
            name->setBounds (0, i * 30, 330, 26);
            depth->setBounds (340, i * 30, 540, 26);
            remove->setBounds (900, i * 30, 90, 26);
        }
        count = (int) bank->mods.size();
        repaint();
    }
    void refresh() override
    {
        if (seen == processor.bankVersion.load()) return;
        seen = processor.bankVersion.load();
        rebuild();
    }
    void paint (juce::Graphics& g) override
    {
        section (g, { 4, 0, 1272, 398 }, "MODULATION  (depth in %)");
        if (count == 0)
        {
            g.setColour (white);
            g.setFont (font (16.0f));
            g.drawFittedText ("Nothing here yet.\nDrag a + chip onto a knob, or right-click a knob and pick Modulate with.",
                              getLocalBounds(), juce::Justification::centred, 3);
        }
    }
    juce::Viewport view;
    juce::Component list;
    juce::OwnedArray<juce::Component> rows;
    int seen = -1, count = 0;
};

// A pop-up that covers the tab area. Click the X or outside the box to close it.
struct Popup : Page
{
    Popup (GremlinProcessor& p, juce::Rectangle<int> boxArea, juce::String heading) : Page (p), box (boxArea), title (std::move (heading))
    {
        button ("X", box.getRight() - 32, box.getY() + 6, 24, [this] { if (close) close(); });
        setPaintingIsUnclipped (true);
    }
    void paint (juce::Graphics& g) override
    {
        g.setColour (deep.withAlpha (0.75f));
        g.fillRect (-dim, 0, getWidth() + 2 * dim, getHeight());
        section (g, box, title);
        g.setColour (soft);
        g.drawRoundedRectangle (box.toFloat(), 8, 2);
    }
    void mouseDown (const juce::MouseEvent& e) override { if (! box.contains (e.getPosition()) && close) close(); }
    juce::Rectangle<int> box;
    juce::String title;
    int dim = 0;
    std::function<void()> close;
};

struct WaveEditor : Popup
{
    WaveEditor (GremlinProcessor& p, int sound, int osc)
        : Popup (p, { 120, 6, 800, 430 }, "WAVETABLE EDITOR"), base (soundStart (sound)), k (oscKeys (osc))
    {
        openSlot();
        for (int i = 0; i < numUserTables; ++i) slots.addItem (tableName (numFactoryTables + i), i + 1);
        for (int i = 0; i < numTables; ++i) copyFrom.addItem (tableName (i), i + 1);
        copyFrom.setTextWhenNothingSelected ("Start from...");
        for (auto* c : std::initializer_list<juce::Component*> { &slots, &copyFrom, &frame, &wave, &harmonics }) addAndMakeVisible (c);
        slots.setSelectedId (slot + 1, juce::dontSendNotification);
        slots.setBounds (300, 10, 100, 22);
        copyFrom.setBounds (408, 10, 120, 22);
        frame.setSliderStyle (juce::Slider::LinearHorizontal);
        frame.setTextBoxStyle (juce::Slider::TextBoxRight, false, 36, 20);
        frame.setBounds (590, 10, 270, 22);
        wave.setBounds (132, 40, 776, 236);
        harmonics.setBounds (132, 296, 776, 76);

        slots.onChange = [this] { slot = juce::jmax (0, slots.getSelectedId() - 1); useIt(); frame.setValue (1); changedExternally(); };
        copyFrom.onChange = [this]
        {
            const int from = copyFrom.getSelectedId() - 1;
            if (from < 0) return;
            const auto copy = std::make_shared<const Wavetable> (processor.bank()->table (from));
            const int to = slot;
            processor.editBank ([=] (Bank& b) { b.userTables[(size_t) to] = copy; });
            copyFrom.setSelectedId (0, juce::dontSendNotification);
            useIt(); changedExternally();
        };
        frame.onValueChange = [this] { nodesValid = false; repaint(); };

        wave.get = [this]
        {
            if (! nodesValid)
            {
                const auto f = current();
                std::array<float, 512> v {};
                for (int i = 0; i < 512; ++i) v[(size_t) i] = 0.5f + 0.47f * f[(size_t) (i * 4)];
                nodes = pointsFromSamples (v.data(), 512, 0.012f);
                nodesValid = true;
            }
            return nodes;
        };
        wave.set = [this] (const Points& points)
        {
            nodes = points;
            nodesValid = true;
            Wavetable::Frame f (Wavetable::size);
            renderPoints (points, f.data(), Wavetable::size);
            for (float& v : f) v = (v - 0.5f) / 0.47f;
            write (f);
        };

        // The bars are the first 48 harmonics; editing them keeps each one's phase.
        harmonics.get = [this]
        {
            const auto s = spectrum();
            std::vector<float> v (48);
            for (int h = 0; h < 48; ++h) v[(size_t) h] = juce::jlimit (0.0f, 1.0f, std::sqrt (std::abs (s[(size_t) h + 1]) * 2.0f / Wavetable::size));
            return v;
        };
        harmonics.set = [this] (const std::vector<float>& v)
        {
            auto s = spectrum();
            for (int h = 1; h <= 48; ++h)
            {
                const float level = v[(size_t) h - 1] * v[(size_t) h - 1] * Wavetable::size / 2.0f;
                const float angle = std::abs (s[(size_t) h]) > 1.0e-3f ? std::arg (s[(size_t) h]) : (float) -pi / 2;
                s[(size_t) h] = std::polar (level, angle);
                s[(size_t) (Wavetable::size - h)] = std::conj (s[(size_t) h]);
            }
            fft (s.data(), Wavetable::size, true);
            Wavetable::Frame f (Wavetable::size);
            for (int i = 0; i < Wavetable::size; ++i) f[(size_t) i] = s[(size_t) i].real() / Wavetable::size;
            replaceFrame (f);
        };

        const char* shapes[] = { "Sine", "Tri", "Saw", "Square" };
        for (int i = 0; i < 4; ++i)
            button (shapes[i], 132 + i * 62, 378, 58, [this, i] { replaceFrame (factoryTable (0)->frames()[(size_t) i]); });
        snapButton = button ("Snap", 384, 378, 56, [this] { wave.snap = snapButton->getToggleState(); });
        snapButton->setClickingTogglesState (true);
        button ("Smooth", 446, 378, 64, [this]
        {
            const auto f = current();
            auto out = f;
            float sum = 0;
            const int n = Wavetable::size, w = 24;
            for (int i = -w; i <= w; ++i) sum += f[(size_t) ((i + n) % n)];
            for (int i = 0; i < n; ++i) { out[(size_t) i] = sum / (2 * w + 1); sum += f[(size_t) ((i + w + 1) % n)] - f[(size_t) ((i - w + n) % n)]; }
            replaceFrame (out);
        });
        button ("Surprise me", 516, 378, 96, [this]
        {
            auto& r = juce::Random::getSystemRandom();
            replaceFrame (additive ([&] (int h) { return (r.nextFloat() * 2 - 1) / (float) h; }, 32));
        });
        button ("+ Frame", 132, 404, 76, [this] { auto fr = frames(); if ((int) fr.size() < Wavetable::maxFrames) { fr.insert (fr.begin() + frameIndex() + 1, current()); commit (fr); frame.setValue (frame.getValue() + 1); nodesValid = false; } });
        button ("- Frame", 212, 404, 76, [this] { auto fr = frames(); if (fr.size() > 1) { fr.erase (fr.begin() + frameIndex()); commit (fr); changedExternally(); } });
        button ("Import WAV", 300, 404, 100, [this] { choose ("Wavetables", "*.wav;*.aif;*.aiff", false, [this] (juce::File f)
        {
            std::vector<float> s; double rate = 0;
            if (! GremlinProcessor::readAudio (f, s, rate)) return warn ("Couldn't read that audio file.");
            const auto t = tableFromSamples (s);
            const int to = slot;
            processor.editBank ([=] (Bank& b) { b.userTables[(size_t) to] = t; });
            useIt(); frame.setValue (1); changedExternally();
        }); });
        button ("Save WAV", 406, 404, 100, [this] { choose ("Wavetables", "*.wav", true, [this] (juce::File f)
        {
            std::vector<float> s;
            for (const auto& fr : frames()) s.insert (s.end(), fr.begin(), fr.end());
            if (! GremlinProcessor::writeWav (f.withFileExtension ("wav"), s)) warn ("Couldn't save there.");
        }); });
        updateRange();
    }

    // Edit the oscillator's own user table, or copy its factory table into a spare one.
    void openSlot()
    {
        const int table = (int) processor.getParam (base + k.table);
        if (table >= numFactoryTables) { slot = table - numFactoryTables; return; }
        const auto bank = processor.bank();
        slot = 0;
        for (int s = 0; s < numUserTables; ++s)
        {
            bool used = false;
            for (int sound = 0; sound <= numPads; ++sound)
                for (int o = 0; o < 2; ++o)
                    used = used || (int) processor.getParam (soundStart (sound) + oscKeys (o).table) == numFactoryTables + s;
            if (! used) { slot = s; break; }
        }
        const auto copy = std::make_shared<const Wavetable> (bank->table (table));
        const int to = slot;
        processor.editBank ([=] (Bank& b) { b.userTables[(size_t) to] = copy; });
        useIt();
    }

    const std::vector<Wavetable::Frame>& frames() const { return processor.bank()->userTables[(size_t) slot]->frames(); }
    int frameIndex() const { return juce::jlimit (0, (int) frames().size() - 1, (int) frame.getValue() - 1); }
    Wavetable::Frame current() const { return frames()[(size_t) frameIndex()]; }
    std::vector<std::complex<float>> spectrum() const
    {
        const auto f = current();
        std::vector<std::complex<float>> s (f.begin(), f.end());
        fft (s.data(), Wavetable::size, false);
        return s;
    }
    void useIt() { processor.setParam (base + k.table, (float) (numFactoryTables + slot)); }
    void commit (const std::vector<Wavetable::Frame>& fr)
    {
        const auto t = std::make_shared<const Wavetable> (fr);
        const int to = slot;
        processor.editBank ([=] (Bank& b) { b.userTables[(size_t) to] = t; });
        seen = processor.bankVersion.load();
        updateRange(); repaint();
    }
    void write (const Wavetable::Frame& f) { auto fr = frames(); fr[(size_t) frameIndex()] = f; commit (fr); }
    void replaceFrame (const Wavetable::Frame& f) { write (f); nodesValid = false; repaint(); }
    void changedExternally() { nodesValid = false; updateRange(); repaint(); }
    void updateRange()
    {
        const int n = (int) frames().size();
        frame.setRange (1, juce::jmax (2, n), 1);
        frame.setEnabled (n > 1);
        if (frame.getValue() > n) frame.setValue (n);
    }
    void refresh() override { if (seen != processor.bankVersion.load()) { seen = processor.bankVersion.load(); changedExternally(); } }

    void paint (juce::Graphics& g) override
    {
        Popup::paint (g);
        g.setColour (white);
        g.setFont (font (12.0f));
        g.drawText ("Frame", 536, 10, 50, 22, juce::Justification::centredRight);
        g.drawText ("Click to add a point, drag to move, drag a line to bend, double-click to delete. Bars = harmonics.",
                    132, 278, 776, 16, juce::Justification::centredLeft);
    }

    int base, slot = 0, seen = -1;
    const OscKeys& k;
    juce::ComboBox slots, copyFrom;
    juce::Slider frame;
    CurveEditor wave;
    BarPad harmonics;
    Points nodes;
    bool nodesValid = false;
    juce::TextButton* snapButton;
};

struct FilterEditor : Popup
{
    FilterEditor (GremlinProcessor& p, int which) : Popup (p, { 220, 30, 600, 370 }, "FILTER SHAPE"), base (soundStart (which / 2)), key (which % 2 == 0 ? sFilter : sF2Type)
    {
        const int type = (int) processor.getParam (base + key);
        slot = type == fUser2 ? 1 : 0;
        processor.setParam (base + key, (float) (fUser1 + slot));
        for (int i = 0; i < numUserFilters; ++i) slots.addItem ("User " + juce::String (i + 1), i + 1);
        slots.setSelectedId (slot + 1, juce::dontSendNotification);
        slots.onChange = [this] { slot = juce::jmax (0, slots.getSelectedId() - 1); processor.setParam (base + key, (float) (fUser1 + slot)); nodesValid = false; repaint(); };
        addAndMakeVisible (slots);
        addAndMakeVisible (curve);
        slots.setBounds (660, 38, 110, 22);
        curve.setBounds (232, 68, 576, 260);

        curve.get = [this]
        {
            if (! nodesValid)
            {
                const auto& c = processor.bank()->curves[(size_t) slot];
                nodes = pointsFromSamples (c.data(), curvePoints, 0.02f);
                nodesValid = true;
            }
            return nodes;
        };
        curve.set = [this] (const Points& points) { nodes = points; nodesValid = true; store (points); };

        button ("Import", 232, 356, 90, [this] { choose ("Filters", "*.gfilter;*.wav", false, [this] (juce::File f)
        {
            FilterCurve c {};
            if (f.hasFileExtension ("gfilter"))
            {
                juce::StringArray s;
                s.addTokens (f.loadFileAsString(), " \r\n", "");
                s.removeEmptyStrings();
                if (s.size() != curvePoints) return warn ("That isn't a Gremlux filter file.");
                for (int i = 0; i < curvePoints; ++i) c[(size_t) i] = juce::jlimit (0.0f, 1.0f, s[i].getFloatValue());
            }
            else
            {
                std::vector<float> s; double rate = 0;
                if (! GremlinProcessor::readAudio (f, s, rate)) return warn ("Couldn't read that audio file.");
                c = curveFromImpulse (s, rate);
            }
            const int to = slot;
            processor.editBank ([&] (Bank& b) { b.curves[(size_t) to] = c; });
            nodesValid = false; repaint();
        }); });
        button ("Save", 328, 356, 90, [this] { choose ("Filters", "*.gfilter", true, [this] (juce::File f)
        {
            juce::StringArray s;
            for (float v : processor.bank()->curves[(size_t) slot]) s.add (juce::String (v, 4));
            if (! f.withFileExtension ("gfilter").replaceWithText (s.joinIntoString (" "))) warn ("Couldn't save there.");
        }); });
        button ("Flat", 424, 356, 90, [this] { replace ({ { 0, 1, 0 }, { 1, 1, 0 } }); });
        button ("Surprise me", 520, 356, 110, [this]
        {
            auto& r = juce::Random::getSystemRandom();
            Points shape;
            for (int i = 0; i <= 8; ++i) shape.push_back ({ (float) i / 8, r.nextFloat(), 0 });
            replace (shape);
        });
    }
    void store (const Points& points)
    {
        FilterCurve c {};
        for (int i = 0; i < curvePoints; ++i) c[(size_t) i] = std::clamp (pointValue (points, (float) i / (curvePoints - 1)), 0.0f, 1.0f);
        const int to = slot;
        processor.editBank ([&] (Bank& b) { b.curves[(size_t) to] = c; });
        seen = processor.bankVersion.load();
    }
    void replace (const Points& p) { nodes = p; nodesValid = true; store (p); repaint(); }
    void refresh() override { if (seen != processor.bankVersion.load()) { seen = processor.bankVersion.load(); nodesValid = false; repaint(); } }
    void paint (juce::Graphics& g) override
    {
        Popup::paint (g);
        g.setColour (white);
        g.setFont (font (12.0f));
        g.drawText ("Draw which frequencies pass. The middle is the Cutoff.", 232, 334, 576, 18, juce::Justification::centredLeft);
    }

    int base, key, slot = 0, seen = -1;
    juce::ComboBox slots;
    CurveEditor curve;
    Points nodes;
    bool nodesValid = false;
};
} // namespace ui
