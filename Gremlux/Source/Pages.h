// The five tabs.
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

// Holds controls that are created from parameter indices.
struct Page : juce::Component
{
    explicit Page (GremlinProcessor& p) : processor (p) {}

    Knob* knob (int index, const juce::String& text, int x, int y, int w = 62, int h = 82)
    {
        auto* k = new Knob (processor, index, text);
        owned.add (k); addAndMakeVisible (k); k->setBounds (x, y, w, h);
        return k;
    }
    void choice (int index, int x, int y, int w) { auto* c = new Choice (processor, index); owned.add (c); addAndMakeVisible (c); c->setBounds (x, y, w, 22); }
    void toggle (int index, const juce::String& text, int x, int y, int w) { auto* t = new Toggle (processor, index, text); owned.add (t); addAndMakeVisible (t); t->setBounds (x, y, w, 22); }
    juce::TextButton* button (const juce::String& text, int x, int y, int w, std::function<void()> action)
    {
        auto* b = new juce::TextButton (text);
        owned.add (b); addAndMakeVisible (b); b->setBounds (x, y, w, 24); b->onClick = std::move (action);
        return b;
    }
    virtual void refresh() {}

    GremlinProcessor& processor;
    juce::OwnedArray<juce::Component> owned;
};

// Stacked frames of the current wavetable, with the playing position highlighted.
inline void drawWavetable (juce::Graphics& g, juce::Rectangle<float> r, const Wavetable& t, float position)
{
    g.setColour (deep);
    g.fillRoundedRectangle (r, 6);
    auto draw = [&] (float framePos, float depth, juce::Colour colour, float thickness)
    {
        juce::Path p;
        const float w = r.getWidth() * 0.72f, x0 = r.getX() + 10 + depth * (r.getWidth() - w - 20);
        const float y0 = r.getBottom() - r.getHeight() * 0.28f - depth * r.getHeight() * 0.44f, amp = r.getHeight() * 0.23f;
        for (int i = 0; i <= 160; ++i)
        {
            const float v = t.read (std::min (i / 160.0, 0.99999), framePos, 0);
            const juce::Point<float> pt (x0 + w * (float) i / 160.0f, y0 - v * amp);
            if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
        }
        g.setColour (colour);
        g.strokePath (p, juce::PathStrokeType (thickness));
    };
    const int shown = std::min (t.numFrames(), 12);
    for (int i = shown - 1; i >= 0; --i)
    {
        const float f = shown > 1 ? (float) i / (float) (shown - 1) : 0.0f;
        draw (f, f, background.withAlpha (0.8f), 1.0f);
    }
    draw (position, position, white, 2.2f);
}

struct SynthPage : Page
{
    explicit SynthPage (GremlinProcessor& p) : Page (p)
    {
        auto g = [] (int k) { return globalStart + k; };
        choice (sTable, 120, 6, 150);
        choice (sWarpType, 370, 6, 140);
        const int osc[] = { sPos, sWarp, sUnison, sDetune, sFm, sRatio, sNoise, sTune };
        for (int i = 0; i < 8; ++i) knob (osc[i], soundDefs()[(size_t) osc[i]].name, 10 + i * 63, 196, 62);
        choice (sFilter, 880, 6, 140);
        const int filt[] = { sCutoff, sReso, sDrive, sCrush, sLevel, sPan, sSendDelay, sSendReverb };
        for (int i = 0; i < 8; ++i) knob (filt[i], soundDefs()[(size_t) filt[i]].name, 526 + i * 63, 196, 62);
        const int env[] = { sAttack, sDecay, sSustain, sRelease, sPitchEnv, sPitchDecay };
        for (int i = 0; i < 6; ++i) knob (env[i], soundDefs()[(size_t) env[i]].name, 14 + i * 80, 318, 78);

        knob (g (gChaos), "Chaos", 530, 318, 72);
        knob (g (gChaosSeed), "Seed", 604, 318, 72);
        choice (g (gChaosRate), 690, 328, 90);
        button ("New seed", 690, 362, 90, [this] { processor.setParam (globalStart + gChaosSeed, (float) juce::Random::getSystemRandom().nextInt (10000)); });
        const char* names[] = { "Pitch", "Wave", "FM", "Filter" };
        for (int i = 0; i < 4; ++i) toggle (g (gChaosPitch + i), names[i], 790 + (i / 2) * 68, 328 + (i % 2) * 34, 68);

        const char* lock[] = { "Osc", "Filter", "Env", "FX" };
        for (int i = 0; i < 4; ++i)
        {
            auto* b = button (lock[i], 934 + (i % 2) * 44, 318 + (i / 2) * 26, 42, [] {});
            b->setClickingTogglesState (true);
            b->setToggleState (i < 2, juce::dontSendNotification);
            groups[i] = b;
        }
        button ("MUTATE", 934, 374, 86, [this]
        {
            int mask = 0;
            for (int i = 0; i < 3; ++i) mask |= groups[i]->getToggleState() ? 1 << i : 0;
            processor.mutate (0, mask);
            if (groups[3]->getToggleState()) processor.mutateFx();
        });
    }

    void paint (juce::Graphics& g) override
    {
        section (g, { 4, 2, 510, 284 }, "OSCILLATOR");
        section (g, { 520, 2, 516, 284 }, "FILTER + OUTPUT");
        section (g, { 4, 292, 510, 144 }, "ENVELOPE");
        section (g, { 520, 292, 516, 144 }, "CHAOS                                                                                           MUTATE (lit = change)");
        g.setColour (white);
        g.setFont (font (12.0f));
        g.drawText ("Warp", 310, 6, 55, 22, juce::Justification::centredRight);

        const auto bank = processor.bank();
        const int table = (int) processor.getParam (sTable);
        drawWavetable (g, { 12, 34, 494, 156 }, bank->table (table), processor.wavePosition.load());
        drawFilter (g, { 528, 34, 500, 90 }, *bank);
        drawScope (g, { 528, 130, 500, 60 });
    }

    // Measured response: run an impulse through the real filter, then FFT it.
    void drawFilter (juce::Graphics& g, juce::Rectangle<float> r, const Bank& bank)
    {
        g.setColour (deep);
        g.fillRoundedRectangle (r, 6);
        constexpr int n = 4096;
        constexpr float sr = 48000.0f;
        probe.reset();
        probe.set ((int) processor.getParam (sFilter), processor.getParam (sCutoff), processor.getParam (sReso), sr, bank);
        std::vector<std::complex<float>> d (n);
        for (int i = 0; i < n; ++i) d[(size_t) i] = probe.tick (i == 0 ? 0.25f : 0.0f) * 4.0f;
        fft (d.data(), n, false);
        juce::Path p;
        for (int x = 0; x <= 200; ++x)
        {
            const float hz = 20.0f * std::pow (1000.0f, (float) x / 200.0f);
            const float db = juce::Decibels::gainToDecibels (std::abs (d[(size_t) juce::jlimit (1, n / 2, juce::roundToInt (hz / sr * n))]), -48.0f);
            const juce::Point<float> pt (r.getX() + r.getWidth() * (float) x / 200.0f, juce::jmap (juce::jlimit (-36.0f, 18.0f, db), -36.0f, 18.0f, r.getBottom() - 2, r.getY() + 2));
            if (x == 0) p.startNewSubPath (pt); else p.lineTo (pt);
        }
        g.setColour (accent);
        g.strokePath (p, juce::PathStrokeType (2.0f));
    }

    void drawScope (juce::Graphics& g, juce::Rectangle<float> r)
    {
        g.setColour (deep);
        g.fillRoundedRectangle (r, 6);
        const int size = (int) processor.scope.size(), start = processor.scopeWrite.load();
        juce::Path p;
        for (int i = 0; i < size; i += 2)
        {
            const float v = juce::jlimit (-1.0f, 1.0f, processor.scope[(size_t) ((start + i) % size)].load());
            const juce::Point<float> pt (r.getX() + r.getWidth() * (float) i / (float) size, r.getCentreY() - v * r.getHeight() * 0.47f);
            if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
        }
        g.setColour (soft);
        g.strokePath (p, juce::PathStrokeType (1.2f));
    }

    void refresh() override { repaint (0, 0, getWidth(), 194); }

    juce::TextButton* groups[4] {};
    Filter probe;
};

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
            g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (2), 8);
            g.setColour (on ? deep : white);
            g.setFont (font (13.0f));
            g.drawText (names[number], getLocalBounds().translated (0, -8), juce::Justification::centred);
            g.setFont (font (11.0f, false));
            g.drawText (juce::MidiMessage::getMidiNoteName (firstPadNote + number, true, true, 5), getLocalBounds().translated (0, 12), juce::Justification::centred);
        }
        // Clicking selects the pad and plays it (play needs Drums mode).
        void mouseDown (const juce::MouseEvent&) override { owner.select (number); owner.processor.keyboard.noteOn (1, firstPadNote + number, 0.9f); }
        void mouseUp (const juce::MouseEvent&) override { owner.processor.keyboard.noteOff (1, firstPadNote + number, 0.0f); }
        DrumsPage& owner;
        int number;
    };

    juce::OwnedArray<Pad> pads;

    explicit DrumsPage (GremlinProcessor& p) : Page (p)
    {
        for (int i = 0; i < numPads; ++i)
        {
            auto* pad = pads.add (new Pad (*this, i));
            addAndMakeVisible (pad);
            pad->setBounds (10 + (i % 4) * 70, 30 + (3 - i / 4) * 70, 70, 70);
        }
        select (processor.selectedPad.load());
    }

    void select (int n)
    {
        processor.selectedPad = n;
        owned.clear();
        const int base = soundStart (n + 1);
        choice (base + sTable, 310, 30, 120);
        choice (base + sFilter, 440, 30, 120);
        choice (base + sWarpType, 570, 30, 100);
        choice (base + sChoke, 730, 30, 80);
        button ("Mutate pad", 830, 29, 100, [this] { processor.mutate (processor.selectedPad.load() + 1, 7); });
        const int keys[] = { sPos, sWarp, sTune, sNoise, sFm, sRatio, sUnison, sDetune,
                             sCutoff, sReso, sDrive, sCrush, sAttack, sDecay, sPitchEnv, sPitchDecay,
                             sLevel, sPan, sSendDelay, sSendReverb };
        for (int i = 0; i < 20; ++i)
            knob (base + keys[i], soundDefs()[(size_t) keys[i]].name, 310 + (i % 8) * 90, 64 + (i / 8) * 96, 84, 90);
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        section (g, { 4, 2, 296, 434 }, "PADS  (set Mode to Drums)");
        section (g, { 304, 2, 732, 434 }, "PAD " + juce::String (processor.selectedPad.load() + 1));
        g.setColour (white);
        g.setFont (font (12.0f));
        g.drawText ("Choke", 675, 30, 50, 22, juce::Justification::centredRight);
        g.drawFittedText ("Hold these notes in the piano roll to glitch the whole kit:\n"
                          "C2 Stutter   C#2 Melt   D2 Shred\nD#2 Freeze   E2 Robot   F2 Monster", 12, 326, 280, 80, juce::Justification::centredLeft, 3);
    }
};

struct EditorsPage : Page
{
    explicit EditorsPage (GremlinProcessor& p) : Page (p)
    {
        for (int i = 0; i < numUserTables; ++i) tableSlot.addItem (tableName (numFactoryTables + i), i + 1);
        for (int i = 0; i < numTables; ++i) copyFrom.addItem (tableName (i), i + 1);
        copyFrom.setTextWhenNothingSelected ("Copy from...");
        for (int i = 0; i < numUserFilters; ++i) curveSlot.addItem ("User " + juce::String (i + 1), i + 1);
        for (auto* c : std::initializer_list<juce::Component*> { &tableSlot, &copyFrom, &curveSlot, &frame, &wave, &harmonics, &curve })
            addAndMakeVisible (c);
        tableSlot.setSelectedId (1, juce::dontSendNotification);
        curveSlot.setSelectedId (1, juce::dontSendNotification);

        tableSlot.setBounds (110, 6, 100, 22);
        copyFrom.setBounds (218, 6, 120, 22);
        frame.setSliderStyle (juce::Slider::LinearHorizontal);
        frame.setTextBoxStyle (juce::Slider::TextBoxRight, false, 40, 20);
        frame.setBounds (420, 6, 230, 22);
        wave.setBounds (12, 34, 640, 220);
        harmonics.setBounds (12, 276, 640, 86);
        harmonics.bars = true;
        curveSlot.setBounds (900, 6, 128, 22);
        curve.setBounds (674, 34, 354, 328);

        tableSlot.onChange = [this] { frame.setValue (1); updateRange(); repaint(); };
        copyFrom.onChange = [this]
        {
            const int from = copyFrom.getSelectedId() - 1;
            if (from < 0) return;
            const auto copy = std::make_shared<const Wavetable> (processor.bank()->table (from));
            const int to = slot();
            processor.editBank ([=] (Bank& b) { b.userTables[(size_t) to] = copy; });
            copyFrom.setSelectedId (0, juce::dontSendNotification);
            useIt(); updateRange(); repaint();
        };
        frame.onValueChange = [this] { repaint(); };
        curveSlot.onChange = [this] { repaint(); };

        wave.get = [this]
        {
            const auto& f = current();
            std::vector<float> v (256);
            for (int i = 0; i < 256; ++i) v[(size_t) i] = 0.5f + 0.47f * f[(size_t) (i * 8)];
            return v;
        };
        wave.set = [this] (const std::vector<float>& v)
        {
            Wavetable::Frame f (Wavetable::size);
            for (int i = 0; i < Wavetable::size; ++i)
            {
                const float a = v[(size_t) (i / 8)], b = v[(size_t) ((i / 8 + 1) % 256)];
                f[(size_t) i] = (a + (b - a) * (float) (i % 8) / 8.0f - 0.5f) / 0.47f;
            }
            replaceFrame (f);
        };

        // The bars are the first 48 harmonics; editing them keeps each one's phase.
        harmonics.get = [this]
        {
            auto s = spectrum();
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

        curve.get = [this] { const auto& c = processor.bank()->curves[(size_t) curveIndex()]; return std::vector<float> (c.begin(), c.end()); };
        curve.set = [this] (const std::vector<float>& v)
        {
            const int c = curveIndex();
            processor.editBank ([&] (Bank& b) { std::copy_n (v.begin(), curvePoints, b.curves[(size_t) c].begin()); });
            processor.setParam (sFilter, (float) (fUser1 + c));
        };

        button ("Add frame", 12, 372, 90, [this] { auto fr = frames(); if ((int) fr.size() < Wavetable::maxFrames) { fr.insert (fr.begin() + frameIndex() + 1, current()); commit (fr); frame.setValue (frame.getValue() + 1); } });
        button ("Delete", 106, 372, 70, [this] { auto fr = frames(); if (fr.size() > 1) { fr.erase (fr.begin() + frameIndex()); commit (fr); } });
        button ("Smooth", 180, 372, 70, [this]
        {
            const auto f = current();
            auto out = f;
            float sum = 0;
            const int n = Wavetable::size, w = 24;
            for (int i = -w; i <= w; ++i) sum += f[(size_t) ((i + n) % n)];
            for (int i = 0; i < n; ++i) { out[(size_t) i] = sum / (2 * w + 1); sum += f[(size_t) ((i + w + 1) % n)] - f[(size_t) ((i - w + n) % n)]; }
            replaceFrame (out);
        });
        button ("Normalise", 254, 372, 86, [this] { auto f = current(); normalise (f); replaceFrame (f); });
        button ("Randomise", 344, 372, 86, [this]
        {
            auto& r = juce::Random::getSystemRandom();
            replaceFrame (additive ([&] (int h) { return (r.nextFloat() * 2 - 1) / (float) h; }, 32));
        });
        button ("Import WAV", 440, 372, 100, [this] { choose ("Wavetables", "*.wav;*.aif;*.aiff", false, [this] (juce::File f)
        {
            std::vector<float> s; double rate = 0;
            if (! GremlinProcessor::readAudio (f, s, rate)) return fail ("Couldn't read that audio file.");
            const auto t = tableFromSamples (s);
            const int to = slot();
            processor.editBank ([=] (Bank& b) { b.userTables[(size_t) to] = t; });
            useIt(); frame.setValue (1); updateRange(); repaint();
        }); });
        button ("Save WAV", 544, 372, 100, [this] { choose ("Wavetables", "*.wav", true, [this] (juce::File f)
        {
            std::vector<float> s;
            for (const auto& fr : frames()) s.insert (s.end(), fr.begin(), fr.end());
            if (! GremlinProcessor::writeWav (f.withFileExtension ("wav"), s)) fail ("Couldn't save there.");
        }); });

        button ("Import", 674, 372, 82, [this] { choose ("Filters", "*.gfilter;*.wav", false, [this] (juce::File f)
        {
            FilterCurve c {};
            if (f.hasFileExtension ("gfilter"))
            {
                juce::StringArray s;
                s.addTokens (f.loadFileAsString(), " \r\n", "");
                s.removeEmptyStrings();
                if (s.size() != curvePoints) return fail ("That isn't a Gremlux filter file.");
                for (int i = 0; i < curvePoints; ++i) c[(size_t) i] = juce::jlimit (0.0f, 1.0f, s[i].getFloatValue());
            }
            else
            {
                std::vector<float> s; double rate = 0;
                if (! GremlinProcessor::readAudio (f, s, rate)) return fail ("Couldn't read that audio file.");
                c = curveFromImpulse (s, rate);
            }
            curve.set (std::vector<float> (c.begin(), c.end()));
            repaint();
        }); });
        button ("Save", 760, 372, 82, [this] { choose ("Filters", "*.gfilter", true, [this] (juce::File f)
        {
            juce::StringArray s;
            for (float v : curve.get()) s.add (juce::String (v, 4));
            if (! f.withFileExtension ("gfilter").replaceWithText (s.joinIntoString (" "))) fail ("Couldn't save there.");
        }); });
        button ("Flat", 846, 372, 82, [this] { curve.set (std::vector<float> (curvePoints, 1.0f)); repaint(); });
        button ("Randomise", 932, 372, 96, [this]
        {
            auto& r = juce::Random::getSystemRandom();
            std::vector<float> v (curvePoints);
            float x = r.nextFloat();
            for (int i = 0; i < curvePoints; ++i) { if (i % 4 == 0) x = r.nextFloat(); v[(size_t) i] = x; }
            curve.set (v); repaint();
        });
        updateRange();
    }

    int slot() const { return juce::jmax (0, tableSlot.getSelectedId() - 1); }
    int curveIndex() const { return juce::jmax (0, curveSlot.getSelectedId() - 1); }
    const std::vector<Wavetable::Frame>& frames() const { return processor.bank()->userTables[(size_t) slot()]->frames(); }
    int frameIndex() const { return juce::jlimit (0, (int) frames().size() - 1, (int) frame.getValue() - 1); }
    Wavetable::Frame current() const { return frames()[(size_t) frameIndex()]; }
    std::vector<std::complex<float>> spectrum() const
    {
        const auto f = current();
        std::vector<std::complex<float>> s (f.begin(), f.end());
        fft (s.data(), Wavetable::size, false);
        return s;
    }
    // Switch the synth to the table being edited so you hear it.
    void useIt() { processor.setParam (sTable, (float) (numFactoryTables + slot())); }
    void commit (const std::vector<Wavetable::Frame>& fr)
    {
        const auto t = std::make_shared<const Wavetable> (fr);
        const int to = slot();
        processor.editBank ([=] (Bank& b) { b.userTables[(size_t) to] = t; });
        useIt(); updateRange(); repaint();
    }
    void replaceFrame (const Wavetable::Frame& f) { auto fr = frames(); fr[(size_t) frameIndex()] = f; commit (fr); }
    void updateRange()
    {
        const int n = (int) frames().size();
        frame.setRange (1, juce::jmax (2, n), 1);
        frame.setEnabled (n > 1);
        if (frame.getValue() > n) frame.setValue (n);
    }
    void refresh() override { if (seen != processor.bankVersion.load()) { seen = processor.bankVersion.load(); updateRange(); repaint(); } }

    void fail (const juce::String& message)
    {
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Gremlux", message);
    }
    void choose (const char* folderName, const char* pattern, bool save, std::function<void (juce::File)> done)
    {
        chooser = std::make_unique<juce::FileChooser> (save ? "Save" : "Import", GremlinProcessor::folder (folderName), pattern);
        const int mode = save ? juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting
                               : juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles;
        juce::Component::SafePointer<EditorsPage> safe (this);
        chooser->launchAsync (mode, [safe, done] (const juce::FileChooser& c) { if (safe != nullptr && c.getResult() != juce::File()) done (c.getResult()); });
    }

    void paint (juce::Graphics& g) override
    {
        section (g, { 4, 2, 656, 434 }, "WAVETABLE");
        section (g, { 666, 2, 370, 434 }, "FILTER SHAPE");
        g.setColour (white);
        g.setFont (font (12.0f));
        g.drawText ("Frame", 366, 6, 50, 22, juce::Justification::centredRight);
        g.drawText ("Draw the wave above. The bars below are its harmonics.", 12, 256, 640, 18, juce::Justification::centredLeft);
        g.drawText ("Draw which frequencies pass. The middle is the Cutoff.", 674, 398, 354, 18, juce::Justification::centredLeft);
        g.drawText ("Import takes .gfilter or a short impulse .wav", 674, 414, 354, 18, juce::Justification::centredLeft);
    }

    juce::ComboBox tableSlot, copyFrom, curveSlot;
    juce::Slider frame;
    DrawPad wave, harmonics, curve;
    std::unique_ptr<juce::FileChooser> chooser;
    int seen = -1;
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
                    auto* name = new juce::Label ({}, d.name);
                    owned.add (name); addAndMakeVisible (name);
                    name->setFont (font (12.0f)); name->setJustificationType (juce::Justification::centred);
                    name->setBounds (cx, y + 40, w, 15);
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
            g.drawFittedText ("Nothing here yet.\nDrag an LFO, Env 2, Velocity, Random or a Macro chip onto any knob.\n"
                              "Right-click a knob for depth, or Ctrl-drag it.", getLocalBounds(), juce::Justification::centred, 3);
        }
    }
    juce::Viewport view;
    juce::Component list;
    juce::OwnedArray<juce::Component> rows;
    int seen = -1, count = 0;
};
} // namespace ui
