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
struct Page : juce::Component
{
    explicit Page (GremlinProcessor& p) : processor (p) {}

    template <typename T> T* add (T* c, int x, int y, int w, int h) { owned.add (c); addAndMakeVisible (c); c->setBounds (x, y, w, h); return c; }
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
        g.setColour (colour);
        g.strokePath (p, juce::PathStrokeType (thickness));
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
        toggle (base + k.on, osc == 0 ? "OSC A" : "OSC B", 6, 5, 76);
        choice (base + k.mode, 84, 5, 104);
        table = choice (base + k.table, 192, 5, 160);
        load = button ("Load audio...", 192, 5, 160, [this]
        {
            choose ("Samples", "*.wav;*.aif;*.aiff;*.flac;*.ogg", false, [this] (juce::File f) { use (f); });
        });
        previous = button ("<", 356, 5, 24, [this] { step (-1); });
        next = button (">", 382, 5, 24, [this] { step (1); });
        pencil = button (juce::String::charToString (0x270e), 374, 36, 28, [this] { edit (sound, osc); });

        const int y1 = 146, y2 = 226, w = 66;
        knob (base + k.unison, "Unison", 8, y1, w);
        knob (base + k.detune, "Detune", 8 + w, y1, w);
        knob (base + k.blend, "Blend", 8 + 2 * w, y1, w);
        phase = knob (base + k.phase, "Phase", 8 + 3 * w, y1, w);
        random = knob (base + k.rand, "Rand", 8 + 4 * w, y1, w);
        knob (base + k.tune, "Tune", 8 + 5 * w, y1, w);
        grain = knob (base + k.grain, "Size", 8 + 3 * w, y1, w);
        density = knob (base + k.density, "Density", 8 + 4 * w, y1, w);

        position = knob (base + k.pos, "Wave", 8, y2, w);
        warp = knob (base + k.warp, "Warp", 8 + w, y2, w);
        spray = knob (base + k.spray, "Spray", 8 + w, y2, w);
        warpType = choice (base + k.warpType, 8 + 2 * w + 2, y2 + 28, w + 8);
        loop = toggle (base + k.loop, "Loop", 8 + 2 * w + 8, y2 + 28, w);
        knob (base + k.fine, "Fine", 8 + 3 * w + 10, y2, w);
        knob (base + k.pan, "Pan", 8 + 4 * w + 6, y2, w);
        knob (base + k.level, "Level", 8 + 5 * w, y2, w);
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
        if (! processor.loadSample (f, base + k.sample)) warn ("Couldn't read that audio file.");
        update();
    }
    bool isInterestedInFileDrag (const juce::StringArray& files) override { return files.size() > 0 && isAudioFile (files[0]); }
    void filesDropped (const juce::StringArray& files, int, int) override { use (juce::File (files[0])); }

    void paint (juce::Graphics& g) override
    {
        g.setColour (panel);
        g.fillRoundedRectangle (getLocalBounds().toFloat(), 8);
        const juce::Rectangle<float> screen (8, 32, 396, 110);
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
                    g.drawVerticalLine ((int) screen.getX() + x, screen.getCentreY() - peak * 50, screen.getCentreY() + peak * 50 + 1);
                }
                g.setColour (white);
                g.drawVerticalLine ((int) (screen.getX() + screen.getWidth() * processor.getParam (base + k.pos)), screen.getY(), screen.getBottom());
                g.drawText (juce::String (s->name), screen.reduced (8, 4), juce::Justification::bottomLeft);
            }
        }
    }
    void refresh() override { if (shownMode != mode()) update(); repaint (0, 30, getWidth(), 115); }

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
        choice (base + sNoiseType, 10, 26, 176);
        knob (base + sNoise, "Level", 66, 54);
        load = button ("Load noise...", 30, 136, 136, [this]
        {
            choose ("Samples", "*.wav;*.aif;*.aiff;*.flac;*.ogg", false, [this] (juce::File f) { use (f); });
        });
        knob (base + sFm, "FM", 30, 178);
        knob (base + sRatio, "Ratio", 104, 178);
        choice (base + sFmSource, 30, 260, 136);
    }
    void use (const juce::File& f)
    {
        processor.setParam (base + sNoiseType, 4);
        if (processor.getParam (base + sNoise) <= 0.0f) processor.setParam (base + sNoise, 0.5f);
        if (! processor.loadSample (f, base + sNoiseSample)) warn ("Couldn't read that audio file.");
        repaint();
    }
    bool isInterestedInFileDrag (const juce::StringArray& files) override { return files.size() > 0 && isAudioFile (files[0]); }
    void filesDropped (const juce::StringArray& files, int, int) override { use (juce::File (files[0])); }
    void paint (juce::Graphics& g) override
    {
        section (g, getLocalBounds(), "NOISE");
        if ((int) processor.getParam (base + sNoiseType) == 4)
        {
            const auto bank = processor.bank();
            const auto& s = bank->samples[(size_t) processor.getParam (base + sNoiseSample)];
            g.setColour (white);
            g.setFont (font (11.0f, false));
            g.drawText (s == nullptr ? juce::String ("or drop a file here") : juce::String (s->name), 8, 158, 180, 16, juce::Justification::centred);
        }
        g.setColour (soft);
        g.fillRect (12, 174, 172, 1);
    }
    void refresh() override { load->setVisible ((int) processor.getParam (base + sNoiseType) == 4); repaint (0, 155, getWidth(), 22); }

    int sound, base;
    juce::TextButton* load;
};

struct FilterPanel : Page
{
    FilterPanel (GremlinProcessor& p, int soundIndex, std::function<void (int)> openFilter) : Page (p), base (soundStart (soundIndex)), edit (std::move (openFilter))
    {
        choice (base + sFilter, 66, 4, 112);
        button (juce::String::charToString (0x270e), 182, 4, 28, [this] { edit (base / numSound); });
        const int keys[] = { sCutoff, sReso, sDrive, sCrush, sPan, sLevel };
        const char* names[] = { "Cutoff", "Reso", "Drive", "Crush", "Out Pan", "Out Level" };
        for (int i = 0; i < 6; ++i) knob (base + keys[i], names[i], 216 + i * 49, 30, 49, 82);
    }
    juce::Rectangle<float> screen() const { return { 8, 32, 202, 82 }; }

    // Drag across the graph: left-right is cutoff, up-down is resonance.
    void mouseDown (const juce::MouseEvent& e) override { dragging = screen().contains (e.position); mouseDrag (e); }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (! dragging) return;
        const auto r = screen();
        const float x = juce::jlimit (0.0f, 1.0f, (e.position.x - r.getX()) / r.getWidth());
        processor.setParam (base + sCutoff, 20.0f * std::pow (1000.0f, x));
        processor.setParam (base + sReso, juce::jlimit (0.0f, 1.0f, 1.0f - (e.position.y - r.getY()) / r.getHeight()));
        repaint();
    }

    // Measured response: run an impulse through the real filter, then FFT it.
    void paint (juce::Graphics& g) override
    {
        section (g, getLocalBounds(), "FILTER");
        const auto r = screen();
        g.setColour (deep);
        g.fillRoundedRectangle (r, 6);
        constexpr int n = 4096;
        constexpr float sr = 48000.0f;
        const auto bank = processor.bank();
        probe.reset();
        probe.set ((int) processor.getParam (base + sFilter), processor.getParam (base + sCutoff), processor.getParam (base + sReso), sr, *bank);
        std::vector<std::complex<float>> d (n);
        for (int i = 0; i < n; ++i) d[(size_t) i] = probe.tick (i == 0 ? 0.25f : 0.0f) * 4.0f;
        fft (d.data(), n, false);
        juce::Path path;
        for (int x = 0; x <= 100; ++x)
        {
            const float hz = 20.0f * std::pow (1000.0f, (float) x / 100.0f);
            const float db = juce::Decibels::gainToDecibels (std::abs (d[(size_t) juce::jlimit (1, n / 2, juce::roundToInt (hz / sr * n))]), -48.0f);
            const juce::Point<float> pt (r.getX() + r.getWidth() * (float) x / 100.0f, juce::jmap (juce::jlimit (-36.0f, 18.0f, db), -36.0f, 18.0f, r.getBottom() - 2, r.getY() + 2));
            if (x == 0) path.startNewSubPath (pt); else path.lineTo (pt);
        }
        g.setColour (accent);
        g.strokePath (path, juce::PathStrokeType (2.0f));
        g.setColour (white);
        const float cx = r.getX() + r.getWidth() * std::log (processor.getParam (base + sCutoff) / 20.0f) / std::log (1000.0f);
        g.fillEllipse (juce::Rectangle<float> (8, 8).withCentre ({ cx, r.getBottom() - processor.getParam (base + sReso) * r.getHeight() }));
    }
    void refresh() override { repaint (screen().toNearestInt()); }

    int base;
    bool dragging = false;
    std::function<void (int)> edit;
    Filter probe;
};

struct EnvPanel : Page
{
    EnvPanel (GremlinProcessor& p, int soundIndex) : Page (p), base (soundStart (soundIndex))
    {
        const int keys[] = { sAttack, sDecay, sSustain, sRelease };
        for (int i = 0; i < 4; ++i) basic.add (knob (base + keys[i], soundDefs()[(size_t) keys[i]].name, 210 + i * 70, 30, 70, 82));
        const int extra[] = { sPitchEnv, sPitchDecay, sSendDelay, sSendReverb };
        for (int i = 0; i < 4; ++i) more.add (knob (base + extra[i], soundDefs()[(size_t) extra[i]].name, 210 + i * 62, 30, 62, 82));
        more.add (choice (base + sChoke, 456, 72, 50));
        toggleButton = button ("More", 430, 4, 76, [this] { showMore = ! showMore; update(); });
        update();
    }
    void update()
    {
        for (auto* c : basic) c->setVisible (! showMore);
        for (auto* c : more) c->setVisible (showMore);
        toggleButton->setButtonText (showMore ? "Back" : "More");
        repaint();
    }
    void paint (juce::Graphics& g) override
    {
        section (g, getLocalBounds(), "ENVELOPE");
        const juce::Rectangle<float> r (8, 32, 196, 82);
        g.setColour (deep);
        g.fillRoundedRectangle (r, 6);
        const float a = std::sqrt (processor.getParam (base + sAttack)), d = std::sqrt (processor.getParam (base + sDecay)),
                    s = processor.getParam (base + sSustain), rel = std::sqrt (processor.getParam (base + sRelease)), hold = 0.6f;
        const float scale = (r.getWidth() - 8) / (a + d + hold + rel), bottom = r.getBottom() - 4, top = r.getY() + 4;
        const float sy = bottom - s * (bottom - top);
        juce::Path p;
        float x = r.getX() + 4;
        p.startNewSubPath (x, bottom);
        x += a * scale; p.lineTo (x, top);
        p.quadraticTo (x + d * scale * 0.2f, sy, x + d * scale, sy); x += d * scale;
        x += hold * scale; p.lineTo (x, sy);
        p.quadraticTo (x + rel * scale * 0.2f, bottom, x + rel * scale, bottom);
        g.setColour (accent);
        g.strokePath (p, juce::PathStrokeType (2.0f));
        if (showMore)
        {
            g.setColour (white);
            g.setFont (font (12.0f));
            g.drawText ("Choke", 456, 52, 50, 16, juce::Justification::centred);
        }
    }
    void refresh() override { repaint (8, 32, 196, 82); }

    int base;
    bool showMore = false;
    juce::Array<juce::Component*> basic, more;
    juce::TextButton* toggleButton;
};

// Everything that makes one sound, laid out on 1036 x 440.
struct SoundView : Page
{
    SoundView (GremlinProcessor& p, int soundIndex, std::function<void (int, int)> openWave, std::function<void (int)> openFilter) : Page (p)
    {
        parts.add (add (new OscPanel (p, soundIndex, 0, openWave), 4, 2, 412, 310));
        parts.add (add (new OscPanel (p, soundIndex, 1, openWave), 420, 2, 412, 310));
        parts.add (add (new NoisePanel (p, soundIndex), 836, 2, 196, 310));
        parts.add (add (new FilterPanel (p, soundIndex, openFilter), 4, 318, 512, 118));
        parts.add (add (new EnvPanel (p, soundIndex), 520, 318, 512, 118));
    }
    void refresh() override { for (auto* c : parts) c->refresh(); }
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
        view->setTransform (juce::AffineTransform::scale (0.793f).translated (213, 2));
        view->setBounds (0, 0, 1036, 440);
        repaint();
    }
    void refresh() override { if (view != nullptr) view->refresh(); }
    void paint (juce::Graphics& g) override
    {
        section (g, { 4, 2, 208, 434 }, "PADS  (Mode: Drums)");
        g.setColour (white);
        g.setFont (font (13.0f));
        g.drawText ("Editing pad " + juce::String (processor.selectedPad.load() + 1), 214, 356, 300, 20, juce::Justification::centredLeft);
        g.setFont (font (12.0f, false));
        g.drawFittedText ("Hold in the piano roll to glitch the kit:\nC2 Stutter\nC#2 Melt\nD2 Shred\nD#2 Freeze\nE2 Robot\nF2 Monster",
                          12, 280, 192, 150, juce::Justification::topLeft, 7);
    }

    std::function<void (int, int)> openWave;
    std::function<void (int)> openFilter;
    juce::OwnedArray<Pad> pads;
    std::unique_ptr<SoundView> view;
};

struct FxPage : Page
{
    explicit FxPage (GremlinProcessor& p) : Page (p)
    {
        const int starts[] = { xDistOn, xCrushOn, xRobotOn, xStutOn, xShredOn, xMeltOn, xOttOn, xChorOn, xMonOn, xDelOn, xFrzOn, xRevOn, numFx };
        const char* titles[] = { "Distortion", "Bitcrush", "Robot Throat", "Stutter", "Shred", "Melt", "OTT", "Chorus", "Feedback Monster", "Delay", "Spectral Freeze", "Reverb" };
        for (int e = 0; e < 12; ++e)
        {
            const int x = 4 + (e % 4) * 259, y = 2 + (e / 4) * 145;
            toggle (fxStart + starts[e], titles[e], x + 6, y + 6, 200);
            const int count = starts[e + 1] - starts[e] - 1;
            const int w = count > 3 ? 62 : 80;
            int column = 0;
            for (int i = starts[e] + 1; i < starts[e + 1]; ++i, ++column)
            {
                const auto& d = fxDefs()[(size_t) i];
                const int cx = x + 3 + column * (count > 3 ? 62 : 82);
                if (choicesFor (d.id).isEmpty())
                    knob (fxStart + i, d.name, cx, y + 40, w, 90);
                else
                {
                    auto* name = add (new juce::Label ({}, d.name), cx, y + 40, w, 15);
                    name->setFont (font (12.0f));
                    name->setJustificationType (juce::Justification::centred);
                    choice (fxStart + i, cx + 2, y + 66, w - 4);
                }
            }
        }
    }
    void paint (juce::Graphics& g) override
    {
        for (int e = 0; e < 12; ++e) section (g, { 4 + (e % 4) * 259, 2 + (e / 4) * 145, 254, 140 }, {});
    }
};

struct ModPage : Page
{
    explicit ModPage (GremlinProcessor& p) : Page (p)
    {
        view.setViewedComponent (&list, false);
        view.setScrollBarsShown (true, false);
        addAndMakeVisible (view);
        view.setBounds (10, 34, 1020, 396);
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
        section (g, { 4, 2, 1032, 434 }, "MODULATION  (depth in %)");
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
    }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (deep.withAlpha (0.75f));
        section (g, box, title);
        g.setColour (soft);
        g.drawRoundedRectangle (box.toFloat(), 8, 2);
    }
    void mouseDown (const juce::MouseEvent& e) override { if (! box.contains (e.getPosition()) && close) close(); }
    juce::Rectangle<int> box;
    juce::String title;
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
    FilterEditor (GremlinProcessor& p, int sound) : Popup (p, { 220, 30, 600, 370 }, "FILTER SHAPE"), base (soundStart (sound))
    {
        const int type = (int) processor.getParam (base + sFilter);
        slot = type >= fUser1 ? type - fUser1 : 0;
        processor.setParam (base + sFilter, (float) (fUser1 + slot));
        for (int i = 0; i < numUserFilters; ++i) slots.addItem ("User " + juce::String (i + 1), i + 1);
        slots.setSelectedId (slot + 1, juce::dontSendNotification);
        slots.onChange = [this] { slot = juce::jmax (0, slots.getSelectedId() - 1); processor.setParam (base + sFilter, (float) (fUser1 + slot)); nodesValid = false; repaint(); };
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

    int base, slot = 0, seen = -1;
    juce::ComboBox slots;
    CurveEditor curve;
    Points nodes;
    bool nodesValid = false;
};
} // namespace ui
