// Window: top bar, tabs, pop-ups, and the LFO / macro strip that is always visible.
#pragma once
#include "Pages.h"

namespace ui
{
// The LFO editor, macros, envelope 2 and global knobs.
struct Bottom : Page
{
    // The LFO's chaos pattern drawn over eight cycles.
    struct ChaosView : juce::Component
    {
        explicit ChaosView (Bottom& o) : owner (o) {}
        void paint (juce::Graphics& g) override
        {
            const auto r = getLocalBounds().toFloat();
            g.setColour (deep);
            g.fillRoundedRectangle (r, 6);
            auto& p = owner.processor;
            const int i = owner.lfo;
            const int mode = (int) p.getParam (globalStart + gLfo1Mode + i), seed = (int) p.getParam (globalStart + gLfo1Seed + i);
            const float smooth = p.getParam (globalStart + gLfo1Smooth + i);
            juce::Path line;
            for (int step = 0; step < 8; ++step)
            {
                const float now = chaosValue (seed, step, i), before = chaosValue (seed, step - 1, i);
                const float x = r.getWidth() * (float) step / 8, w = r.getWidth() / 8;
                auto y = [&] (float v) { return r.getCentreY() - v * r.getHeight() * 0.45f; };
                float level = now;
                if (mode == 2) { static constexpr float notes[] = { -12, -7, -5, 0, 3, 7, 12 }; level = notes[std::min ((int) ((now + 1.0f) * 3.5f), 6)] / 12.0f; }
                if (step == 0) line.startNewSubPath (x, y (mode == 1 && smooth > 0 ? before : level));
                if (mode == 1 && smooth > 0) line.lineTo (x + w * smooth, y (level)); else line.lineTo (x, y (level));
                line.lineTo (x + w, y (level));
            }
            g.setColour (accent);
            g.strokePath (line, juce::PathStrokeType (2.0f));
        }
        Bottom& owner;
    };

    explicit Bottom (GremlinProcessor& p) : Page (p), chaos (*this)
    {
        for (int i = 0; i < numLfos; ++i)
        {
            auto* c = chips.add (new SourceChip (srcLfo1 + i));
            addAndMakeVisible (c);
            c->setBounds (10 + i * 74, 8, 72, 24);
            c->onClick = [this, i] { select (i); };
        }
        addAndMakeVisible (shape);
        addChildComponent (chaos);
        shape.setBounds (10, 38, 400, 128);
        chaos.setBounds (10, 38, 400, 128);
        shape.live = true;
        shape.get = [this] { return processor.bank()->lfoNodes[(size_t) lfo]; };
        shape.set = [this] (const Points& points) { const int i = lfo; processor.editBank ([&] (Bank& b) { b.setLfo (i, points); }); };
        // Only shown while a note is sounding.
        shape.playhead = [this] { return processor.lfoPhase[(size_t) lfo].load(); };

        const int sources[] = { srcMacro1, srcMacro2, srcMacro3, srcMacro4 };
        for (int i = 0; i < 4; ++i)
        {
            knob (globalStart + gMacro1 + i, {}, 522 + i * 72, 26, 70, 72);
            auto* c = chips.add (new SourceChip (sources[i]));
            addAndMakeVisible (c);
            c->setBounds (522 + i * 72, 6, 70, 22);
        }
        const int extra[] = { srcEnv2, srcVelocity, srcRandom };
        for (int i = 0; i < 3; ++i)
        {
            auto* c = chips.add (new SourceChip (extra[i]));
            addAndMakeVisible (c);
            c->setBounds (522, 102 + i * 28, 70, 22);
        }
        const char* adsr[] = { "A", "D", "S", "R" };
        for (int i = 0; i < 4; ++i) knob (globalStart + gEnvA + i, adsr[i], 598 + i * 54, 104, 52, 80);

        choice (globalStart + gMode, 830, 12, 190);
        knob (globalStart + gCharacter, "Character", 836, 46, 90, 110);
        knob (globalStart + gMaster, "Master", 930, 46, 80, 110);
        select (0);
    }

    void select (int i)
    {
        lfo = i;
        for (int c = 0; c < numLfos; ++c) { chips[c]->selected = c == i; chips[c]->repaint(); }
        controls.clear();
        auto put = [this] (juce::Component* c, int x, int y, int w, int h) { controls.add (c); addAndMakeVisible (c); c->setBounds (x, y, w, h); return c; };
        put (new Choice (processor, globalStart + gLfo1Mode + i), 310, 9, 100, 22);
        put (new Choice (processor, globalStart + gLfo1Sync + i), 416, 38, 92, 22);
        rate = put (new Knob (processor, globalStart + gLfo1Rate + i, "Hz"), 427, 62, 70, 74);
        put (new Toggle (processor, globalStart + gLfo1Trig + i, "Retrig"), 418, 142, 90, 22);
        smooth = put (new Knob (processor, globalStart + gLfo1Smooth + i, "Smooth"), 14, 166, 60, 34);
        seed = put (new Knob (processor, globalStart + gLfo1Seed + i, "Seed"), 80, 166, 60, 34);
        auto* fresh = new juce::TextButton ("New seed");
        fresh->onClick = [this] { processor.setParam (globalStart + gLfo1Seed + lfo, (float) juce::Random::getSystemRandom().nextInt (10000)); };
        newSeed = put (fresh, 150, 172, 90, 22);
        // These two are compact horizontal sliders so they fit under the display.
        for (auto* c : { smooth, seed })
        {
            auto* k = static_cast<Knob*> (c);
            k->dial.setSliderStyle (juce::Slider::LinearBar);
        }
        if (buttons.isEmpty())
        {
            const char* names[] = { "Sine", "Tri", "Saw", "Square", "Steps" };
            for (int n = 0; n < 5; ++n)
            {
                auto* b = buttons.add (new juce::TextButton (names[n]));
                addAndMakeVisible (b);
                b->setBounds (10 + n * 68, 172, 64, 22);
                b->onClick = [this, n] { const int at = lfo; processor.editBank ([=] (Bank& bank) { bank.setLfo (at, lfoPreset (n)); }); };
            }
            auto* snap = buttons.add (new juce::TextButton ("Snap"));
            addAndMakeVisible (snap);
            snap->setBounds (354, 172, 56, 22);
            snap->setClickingTogglesState (true);
            snap->onClick = [this, snap] { shape.snap = snap->getToggleState(); };
        }
        update();
    }

    void update()
    {
        const bool isChaos = processor.getParam (globalStart + gLfo1Mode + lfo) > 0.5f;
        shownChaos = isChaos;
        shape.setVisible (! isChaos);
        chaos.setVisible (isChaos);
        for (auto* b : buttons) b->setVisible (! isChaos);
        for (auto* c : { smooth, seed, newSeed }) c->setVisible (isChaos);
        rate->setEnabled (processor.getParam (globalStart + gLfo1Sync + lfo) < 0.5f);
        repaint();
    }
    void refresh() override
    {
        if (shownChaos != (processor.getParam (globalStart + gLfo1Mode + lfo) > 0.5f)) update();
        rate->setEnabled (processor.getParam (globalStart + gLfo1Sync + lfo) < 0.5f);
        shape.repaint();
        if (chaos.isVisible()) chaos.repaint();
    }
    void paint (juce::Graphics& g) override
    {
        section (g, { 4, 2, 510, 198 }, {});
        section (g, { 518, 2, 300, 198 }, {});
        section (g, { 822, 2, 214, 198 }, {});
        g.setColour (soft);
        g.setFont (font (11.0f, false));
        g.drawFittedText ("Drag a + chip onto a knob", 830, 162, 200, 30, juce::Justification::centred, 2);
    }

    juce::OwnedArray<SourceChip> chips;
    juce::OwnedArray<juce::Component> controls;
    juce::OwnedArray<juce::TextButton> buttons;
    CurveEditor shape;
    ChaosView chaos;
    juce::Component *rate = nullptr, *smooth = nullptr, *seed = nullptr, *newSeed = nullptr;
    bool shownChaos = false;
    int lfo = 0;
};

// Everything is laid out at 1040 x 700, then scaled to the window.
struct Main : juce::Component, juce::DragAndDropContainer, juce::Timer
{
    struct Logo : juce::Component
    {
        Logo() { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
        void paint (juce::Graphics& g) override
        {
            g.setColour (white);
            g.setFont (font (24.0f));
            g.drawText ("GREMLUX", getLocalBounds().withTrimmedRight (12), juce::Justification::centredLeft);
            juce::Path arrow;
            const float x = (float) getWidth() - 10, y = (float) getHeight() * 0.5f;
            arrow.addTriangle (x - 4, y - 2, x + 4, y - 2, x, y + 4);
            g.fillPath (arrow);
        }
        void mouseDown (const juce::MouseEvent&) override { if (onClick) onClick(); }
        std::function<void()> onClick;
    };

    explicit Main (GremlinProcessor& p) : processor (p), bottom (p)
    {
        addAndMakeVisible (logo);
        logo.setBounds (12, 8, 128, 36);
        logo.onClick = [this] { sizeMenu(); };

        const char* names[] = { "SYNTH", "DRUMS", "FX", "MOD" };
        const int widths[] = { 64, 68, 42, 52 };
        int x = 146;
        for (int i = 0; i < 4; ++i)
        {
            auto* t = tabs.add (new juce::TextButton (names[i]));
            addAndMakeVisible (t);
            t->setBounds (x, 12, widths[i], 28);
            x += widths[i] + 4;
            t->onClick = [this, i] { show (i); };
        }
        for (auto* c : std::initializer_list<juce::Component*> { &undo, &redo, &ab, &presets, &previous, &next, &favourite, &save, &load, &bottom })
            addAndMakeVisible (c);
        undo.setBounds (396, 14, 48, 24);
        redo.setBounds (446, 14, 48, 24);
        ab.setBounds (496, 14, 34, 24);
        previous.setBounds (540, 14, 26, 24);
        presets.setBounds (570, 14, 240, 24);
        next.setBounds (814, 14, 26, 24);
        favourite.setBounds (844, 14, 40, 24);
        save.setBounds (892, 14, 62, 24);
        load.setBounds (960, 14, 70, 24);
        bottom.setBounds (0, 494, 1040, 206);

        undo.onClick = [this] { processor.stepHistory (-1); rebuild(); };
        redo.onClick = [this] { processor.stepHistory (1); rebuild(); };
        ab.onClick = [this] { processor.switchAB(); ab.setButtonText (processor.abIndex == 0 ? "A" : "B"); rebuild(); };
        ab.setButtonText (processor.abIndex == 0 ? "A" : "B");
        favourite.onClick = [this] { GremlinProcessor::toggleFavourite (processor.presetName); fillPresets(); };
        previous.onClick = [this] { step (-1); };
        next.onClick = [this] { step (1); };
        presets.onChange = [this]
        {
            const int i = presets.getSelectedId() - 1;
            if (i >= 0 && i < (int) choices.size()) loadEntry (choices[(size_t) i]);
        };
        save.onClick = [this] { choose (true); };
        load.onClick = [this] { choose (false); };
        fillPresets();
        show (0);
        setSize (1040, 700);
        processor.checkpoint();
        startTimerHz (30);
    }

    void sizeMenu()
    {
        juce::PopupMenu m;
        m.addSectionHeader ("Window size");
        juce::Component::SafePointer<Main> safe (this);
        for (int percent : { 50, 60, 75, 90, 100, 125, 150 })
        {
            const int width = 1040 * percent / 100;
            m.addItem (juce::String (percent) + "%", true, std::abs (processor.editorWidth.load() - width) < 3,
                       [safe, width] { if (safe && safe->resize) safe->resize (width); });
        }
        m.addSeparator();
        m.addItem ("Make this size my default", [safe] { if (safe) GremlinProcessor::setDefaultWidth (safe->processor.editorWidth.load()); });
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&logo));
    }

    // Entries: 0.. are built in; after that they are the user's files.
    void loadEntry (int entry)
    {
        const int factory = (int) factoryNames().size();
        if (entry < factory) processor.loadFactory (entry);
        else if (entry - factory < files.size()) processor.loadPreset (files[entry - factory]);
        processor.checkpoint();
        showName();
        rebuild();
    }
    juce::String entryName (int entry) const
    {
        const int factory = (int) factoryNames().size();
        return entry < factory ? juce::String (factoryNames()[(size_t) entry]) : files[entry - factory].getFileNameWithoutExtension();
    }
    void fillPresets()
    {
        presets.clear (juce::dontSendNotification);
        choices.clear();
        files = GremlinProcessor::folder ("Presets").findChildFiles (juce::File::findFiles, true, "*.gremlux");
        files.sort();
        const int factory = (int) factoryNames().size(), total = factory + files.size();
        const auto favourites = GremlinProcessor::favourites();
        auto addEntry = [this] (int entry) { choices.push_back (entry); presets.addItem (entryName (entry), (int) choices.size()); };

        bool heading = false;
        for (int i = 0; i < total; ++i)
            if (favourites.contains (entryName (i)))
            {
                if (! heading) presets.addSectionHeading ("Favourites");
                heading = true;
                addEntry (i);
            }
        presets.addSectionHeading ("Built in");
        for (int i = 0; i < factory; ++i) addEntry (i);
        if (! files.isEmpty()) presets.addSectionHeading ("Yours");
        for (int i = factory; i < total; ++i) addEntry (i);
        showName();
    }
    void showName()
    {
        current = processor.presetName;
        presets.setText (current, juce::dontSendNotification);
        const bool isFavourite = GremlinProcessor::favourites().contains (current);
        favourite.setButtonText (juce::String::charToString (isFavourite ? 0x2605 : 0x2606));
    }
    void step (int by)
    {
        const int total = (int) factoryNames().size() + files.size();
        int at = 0;
        for (int i = 0; i < total; ++i)
            if (entryName (i) == processor.presetName) at = i;
        loadEntry ((at + by + total) % total);
    }
    void choose (bool saving)
    {
        chooser = std::make_unique<juce::FileChooser> (saving ? "Save preset" : "Load preset", GremlinProcessor::folder ("Presets"), "*.gremlux");
        const int mode = saving ? juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting
                                : juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles;
        juce::Component::SafePointer<Main> safe (this);
        chooser->launchAsync (mode, [safe, saving] (const juce::FileChooser& c)
        {
            auto f = c.getResult();
            if (safe == nullptr || f == juce::File()) return;
            const bool ok = saving ? safe->processor.savePreset (f.withFileExtension ("gremlux")) : safe->processor.loadPreset (f);
            if (! ok) warn ("That didn't work. Check the file and folder.");
            safe->fillPresets();
            safe->rebuild();
        });
    }

    void openPopup (std::unique_ptr<Popup> p)
    {
        popup = std::move (p);
        addAndMakeVisible (*popup);
        popup->setBounds (0, 52, 1040, 440);
        // Closing from inside the pop-up's own button must wait until the click is over.
        popup->close = [this] { juce::Component::SafePointer<Main> safe (this); juce::MessageManager::callAsync ([safe] { if (safe) safe->popup.reset(); }); };
    }
    void openWave (int sound, int osc) { openPopup (std::make_unique<WaveEditor> (processor, sound, osc)); }
    void openFilter (int sound) { openPopup (std::make_unique<FilterEditor> (processor, sound)); }

    void show (int tab)
    {
        currentTab = tab;
        popup.reset();
        page.reset();
        auto wave = [this] (int s, int o) { openWave (s, o); };
        auto filter = [this] (int s) { openFilter (s); };
        if (tab == 0) page = std::make_unique<SoundView> (processor, 0, wave, filter);
        else if (tab == 1) page = std::make_unique<DrumsPage> (processor, wave, filter);
        else if (tab == 2) page = std::make_unique<FxPage> (processor);
        else page = std::make_unique<ModPage> (processor);
        addAndMakeVisible (*page);
        page->setBounds (0, 52, 1040, 440);
        page->refresh();
        for (int i = 0; i < tabs.size(); ++i) tabs[i]->setToggleState (i == tab, juce::dontSendNotification);
    }
    // After undo or a new preset, redraw everything from the new values.
    void rebuild() { popup.reset(); bottom.update(); if (page != nullptr) page->refresh(); repaint(); }

    void timerCallback() override
    {
        if (current != processor.presetName) showName();
        if (popup != nullptr) popup->refresh();
        else if (page != nullptr) page->refresh();
        bottom.refresh();
        if (seen != processor.bankVersion.load()) { seen = processor.bankVersion.load(); repaint(); }
        // One undo step per gesture: record once the mouse is let go.
        if (++ticks % 8 == 0 && ! juce::ModifierKeys::currentModifiers.isAnyMouseButtonDown()) processor.checkpoint();
    }

    void paint (juce::Graphics& g) override { g.fillAll (background); }

    GremlinProcessor& processor;
    Logo logo;
    juce::OwnedArray<juce::TextButton> tabs;
    std::unique_ptr<Page> page;
    std::unique_ptr<Popup> popup;
    juce::ComboBox presets;
    juce::TextButton undo { "Undo" }, redo { "Redo" }, ab { "A" }, previous { "<" }, next { ">" }, favourite, save { "Save" }, load { "Open" };
    Bottom bottom;
    juce::Array<juce::File> files;
    std::vector<int> choices;
    juce::String current;
    std::unique_ptr<juce::FileChooser> chooser;
    std::function<void (int)> resize;
    int seen = -1, currentTab = 0, ticks = 0;
};
} // namespace ui

class GremlinEditor : public juce::AudioProcessorEditor
{
public:
    explicit GremlinEditor (GremlinProcessor& p) : AudioProcessorEditor (p), processor (p)
    {
        setLookAndFeel (&look);
        // Read the wanted size first: setting limits below already resizes the window.
        const int width = p.editorWidth.load() > 0 ? p.editorWidth.load() : GremlinProcessor::defaultWidth();
        main = std::make_unique<ui::Main> (p);
        addAndMakeVisible (*main);
        main->resize = [this] (int w) { setSize (w, juce::roundToInt ((float) w * 700.0f / 1040.0f)); };
        setResizable (true, true);
        setResizeLimits (520, 350, 1560, 1050);
        getConstrainer()->setFixedAspectRatio (1040.0 / 700.0);
        main->resize (juce::jlimit (520, 1560, width));
        ready = true;
        resized();
    }
    ~GremlinEditor() override { main.reset(); setLookAndFeel (nullptr); }
    void resized() override
    {
        if (main != nullptr) main->setTransform (juce::AffineTransform::scale ((float) getWidth() / 1040.0f));
        if (ready) processor.editorWidth = getWidth();
    }

private:
    GremlinProcessor& processor;
    ui::Look look;
    std::unique_ptr<ui::Main> main;
    bool ready = false;
};
