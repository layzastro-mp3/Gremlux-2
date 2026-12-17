// Window: top bar, tabs, pop-ups, and the LFO / macro strip that is always visible.
#pragma once
#include "Browser.h"
#include "Rack.h"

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

    // The LFO area starts at x = 400 and the settings at x = 954; the envelope sits to the left.
    explicit Bottom (GremlinProcessor& p) : Page (p), chaos (*this)
    {
        for (int i = 0; i < numLfos; ++i)
        {
            auto* c = chips.add (new SourceChip (srcLfo1 + i));
            addAndMakeVisible (c);
            c->setBounds (412 + i * 80, 8, 76, 24);
            c->onClick = [this, i] { select (i); };
        }
        addAndMakeVisible (shape);
        addChildComponent (chaos);
        shape.setBounds (412, 38, 436, 190);
        chaos.setBounds (412, 38, 436, 190);
        shape.live = true;
        shape.get = [this] { return processor.bank()->lfoNodes[(size_t) lfo]; };
        shape.set = [this] (const Points& points) { const int i = lfo; processor.editBank ([&] (Bank& b) { b.setLfo (i, points); }); };
        // Only shown while a note is sounding.
        shape.playhead = [this] { return processor.lfoPhase[(size_t) lfo].load(); };

        const int sources[] = { srcMacro1, srcMacro2, srcMacro3, srcMacro4 };
        const int extra[] = { srcEnv2, srcVelocity, srcRandom, srcKey };
        for (int i = 0; i < 4; ++i)
        {
            knob (globalStart + gMacro1 + i, {}, 962 + i * 76, 28, 74, 66);
            auto* c = chips.add (new SourceChip (sources[i]));
            addAndMakeVisible (c);
            c->setBounds (962 + i * 76, 6, 74, 22);
            auto* d = chips.add (new SourceChip (extra[i]));
            addAndMakeVisible (d);
            const int left[] = { 962, 1028, 1096, 1210 }, wide[] = { 62, 64, 110, 54 };
            d->setBounds (left[i], 98, wide[i], 22);
        }
        choice (globalStart + gMode, 962, 124, 148);
        choice (globalStart + gVoiceMode, 1116, 124, 148);
        choice (globalStart + gKey, 962, 150, 70);
        choice (globalStart + gScale, 1036, 150, 130);
        auto* hint = add (new juce::Label ({}, "key lock"), 1170, 150, 94, 22);
        hint->setFont (font (12.0f));
        knob (globalStart + gGlide, "Glide", 970, 176, 90, 82);
        knob (globalStart + gCharacter, "Character", 1068, 176, 90, 82);
        knob (globalStart + gMaster, "Master", 1166, 176, 90, 82);
        setSound (0);
        select (0);
    }
    // The envelope panel follows the synth patch or the selected drum pad.
    void setSound (int sound)
    {
        envelope = std::make_unique<EnvPanel> (processor, sound);
        addAndMakeVisible (*envelope);
        envelope->setBounds (4, 2, 396, 262);
    }

    void select (int i)
    {
        lfo = i;
        for (int c = 0; c < numLfos; ++c) { chips[c]->selected = c == i; chips[c]->repaint(); }
        controls.clear();
        auto put = [this] (juce::Component* c, int x, int y, int w, int h) { controls.add (c); addAndMakeVisible (c); c->setBounds (x, y, w, h); return c; };
        put (new Choice (processor, globalStart + gLfo1Mode + i), 740, 9, 108, 22);
        put (new Choice (processor, globalStart + gLfo1Sync + i), 854, 38, 90, 22);
        rate = put (new Knob (processor, globalStart + gLfo1Rate + i, "Hz"), 864, 66, 70, 80);
        put (new Toggle (processor, globalStart + gLfo1Trig + i, "Retrig"), 858, 154, 88, 22);
        smooth = put (new Knob (processor, globalStart + gLfo1Smooth + i, "Smooth"), 416, 228, 80, 34);
        seed = put (new Knob (processor, globalStart + gLfo1Seed + i, "Seed"), 504, 228, 80, 34);
        auto* fresh = new juce::TextButton ("New seed");
        fresh->onClick = [this] { processor.setParam (globalStart + gLfo1Seed + lfo, (float) juce::Random::getSystemRandom().nextInt (10000)); };
        newSeed = put (fresh, 594, 234, 90, 22);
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
                b->setBounds (412 + n * 74, 234, 70, 22);
                b->onClick = [this, n] { const int at = lfo; processor.editBank ([=] (Bank& bank) { bank.setLfo (at, lfoPreset (n)); }); };
            }
            auto* snap = buttons.add (new juce::TextButton ("Snap"));
            addAndMakeVisible (snap);
            snap->setBounds (792, 234, 56, 22);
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
        if (envelope != nullptr) envelope->refresh();
    }
    void paint (juce::Graphics& g) override
    {
        section (g, { 404, 2, 550, 262 }, {});
        section (g, { 958, 2, 318, 262 }, {});
    }

    std::unique_ptr<EnvPanel> envelope;
    juce::OwnedArray<SourceChip> chips;
    juce::OwnedArray<juce::Component> controls;
    juce::OwnedArray<juce::TextButton> buttons;
    CurveEditor shape;
    ChaosView chaos;
    juce::Component *rate = nullptr, *smooth = nullptr, *seed = nullptr, *newSeed = nullptr;
    bool shownChaos = false;
    int lfo = 0;
};

// Everything is laid out at 1280 x 720, then scaled to the window.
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
        logo.setBounds (14, 8, 132, 36);
        logo.onClick = [this] { sizeMenu(); };

        const char* names[] = { "SYNTH", "DRUMS", "FX", "MOD" };
        const int widths[] = { 64, 68, 42, 52 };
        int x = 170;
        for (int i = 0; i < 4; ++i)
        {
            auto* t = tabs.add (new juce::TextButton (names[i]));
            addAndMakeVisible (t);
            t->setBounds (x, 12, widths[i], 28);
            x += widths[i] + 4;
            t->onClick = [this, i] { show (i); };
        }
        for (auto* c : std::initializer_list<juce::Component*> { &undo, &redo, &ab, &presets, &previous, &next, &favourite, &save, &bottom })
            addAndMakeVisible (c);
        undo.setBounds (460, 14, 54, 24);
        redo.setBounds (518, 14, 54, 24);
        ab.setBounds (576, 14, 36, 24);
        previous.setBounds (700, 14, 28, 24);
        presets.setBounds (732, 14, 360, 24);
        next.setBounds (1096, 14, 28, 24);
        favourite.setBounds (1128, 14, 44, 24);
        save.setBounds (1180, 14, 86, 24);
        bottom.setBounds (0, 452, 1280, 268);

        undo.onClick = [this] { processor.stepHistory (-1); rebuild(); };
        redo.onClick = [this] { processor.stepHistory (1); rebuild(); };
        ab.onClick = [this] { processor.switchAB(); ab.setButtonText (processor.abIndex == 0 ? "A" : "B"); rebuild(); };
        ab.setButtonText (processor.abIndex == 0 ? "A" : "B");
        favourite.onClick = [this] { GremlinProcessor::toggleFavourite (processor.presetName); showName(); };
        previous.onClick = [this] { step (-1); };
        next.onClick = [this] { step (1); };
        presets.onClick = [this] { openPopup (std::make_unique<Browser> (processor), false); };
        save.onClick = [this] { openPopup (std::make_unique<SaveForm> (processor), false); };
        showName();
        show (0);
        piano.setAvailableRange (24, 108);
        piano.setKeyWidth (1276.0f / 49.0f);
        piano.setColour (juce::MidiKeyboardComponent::whiteNoteColourId, white);
        piano.setColour (juce::MidiKeyboardComponent::blackNoteColourId, deep);
        piano.setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId, soft);
        piano.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, accent.withAlpha (0.5f));
        piano.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, background.withAlpha (0.8f));
        piano.setColour (juce::MidiKeyboardComponent::textLabelColourId, soft);
        piano.setWantsKeyboardFocus (false);
        piano.setBounds (2, 722, 1276, 56);
        addAndMakeVisible (piano);
        setSize (1280, 780);
        processor.checkpoint();
        startTimerHz (30);
    }

    void sizeMenu()
    {
        juce::PopupMenu m;
        m.addSectionHeader ("Window size");
        juce::Component::SafePointer<Main> safe (this);
        for (int percent : { 50, 60, 75, 80, 90, 100, 125, 150 })
        {
            const int width = 1280 * percent / 100;
            m.addItem (juce::String (percent) + "%", true, std::abs (processor.editorWidth.load() - width) < 3,
                       [safe, width] { if (safe && safe->resize) safe->resize (width); });
        }
        m.addSeparator();
        m.addItem ("Make this size my default", [safe] { if (safe) GremlinProcessor::setDefaultWidth (safe->processor.editorWidth.load()); });
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&logo));
    }

    void showName()
    {
        current = processor.presetName;
        presets.setButtonText (current + "  " + juce::String::charToString (0x25be));
        const bool isFavourite = GremlinProcessor::favourites().contains (current);
        favourite.setButtonText (juce::String::charToString (isFavourite ? 0x2605 : 0x2606));
    }
    void step (int by)
    {
        const auto all = allPresets();
        const int total = (int) all.size();
        int at = 0;
        for (int i = 0; i < total; ++i)
            if (all[(size_t) i].name == processor.presetName) at = i;
        loadPresetEntry (processor, all[(size_t) ((at + by + total) % total)]);
        showName();
        rebuild();
    }

    // "narrow" pop-ups were drawn for a 1040 wide area, so shift them to the middle.
    void openPopup (std::unique_ptr<Popup> p, bool narrow)
    {
        popup = std::move (p);
        addAndMakeVisible (*popup);
        popup->dim = narrow ? 120 : 0;
        popup->setBounds (narrow ? 120 : 0, 52, narrow ? 1040 : 1280, 668);
        // Closing from inside the pop-up's own button must wait until the click is over.
        popup->close = [this] { juce::Component::SafePointer<Main> safe (this); juce::MessageManager::callAsync ([safe] { if (safe) safe->popup.reset(); }); };
    }
    void openWave (int sound, int osc) { openPopup (std::make_unique<WaveEditor> (processor, sound, osc), true); }
    void openFilter (int which) { openPopup (std::make_unique<FilterEditor> (processor, which), true); }

    void show (int tab)
    {
        currentTab = tab;
        popup.reset();
        page.reset();
        auto wave = [this] (int s, int o) { openWave (s, o); };
        auto filter = [this] (int s) { openFilter (s); };
        bottom.setSound (tab == 1 ? processor.selectedPad.load() + 1 : 0);
        if (tab == 0) page = std::make_unique<SoundView> (processor, 0, wave, filter);
        else if (tab == 1)
        {
            auto drums = std::make_unique<DrumsPage> (processor, wave, filter);
            drums->onSelect = [this] (int sound) { bottom.setSound (sound); };
            page = std::move (drums);
        }
        else if (tab == 2) page = std::make_unique<FxPage> (processor);
        else page = std::make_unique<ModPage> (processor);
        addAndMakeVisible (*page);
        page->setBounds (0, 52, 1280, 400);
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
    juce::TextButton undo { "Undo" }, redo { "Redo" }, ab { "A" }, previous { "<" }, next { ">" }, presets, favourite, save { "Save" };
    Bottom bottom;
    juce::MidiKeyboardComponent piano { processor.keyboard, juce::MidiKeyboardComponent::horizontalKeyboard };
    juce::String current;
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
        main->resize = [this] (int w) { setSize (w, juce::roundToInt ((float) w * 780.0f / 1280.0f)); };
        setResizable (true, true);
        setResizeLimits (640, 390, 1920, 1170);
        getConstrainer()->setFixedAspectRatio (1280.0 / 780.0);
        main->resize (juce::jlimit (640, 1920, width));
        ready = true;
        resized();
    }
    ~GremlinEditor() override { main.reset(); setLookAndFeel (nullptr); }
    void resized() override
    {
        if (main != nullptr) main->setTransform (juce::AffineTransform::scale ((float) getWidth() / 1280.0f));
        if (ready) processor.editorWidth = getWidth();
    }

private:
    GremlinProcessor& processor;
    ui::Look look;
    std::unique_ptr<ui::Main> main;
    bool ready = false;
};
