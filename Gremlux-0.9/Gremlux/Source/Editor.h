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
            glowPath (g, line, accent, 2.0f);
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
        shape.setBounds (412, 38, 436, 160);
        chaos.setBounds (412, 38, 436, 160);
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
            c->labelFn = [this, i] { const auto n = processor.bank()->macroNames[(size_t) i]; return n.empty() ? juce::String ("Macro ") + juce::String (i + 1) : juce::String (n); };
            c->onRightClick = [this, i] { renameMacro (i); };
            c->setTooltipText ("Macro " + juce::String (i + 1) + ": drag onto any knob. Right-click the name to rename it.");
            auto* d = chips.add (new SourceChip (extra[i]));
            addAndMakeVisible (d);
            const int left[] = { 962, 1028, 1096, 1210 }, wide[] = { 62, 64, 110, 54 };
            d->setBounds (left[i], 98, wide[i], 22);
        }
        {
            const int more[] = { srcModWheel, srcAftertouch, srcBend, srcEnv3 }, left[] = { 962, 1040, 1128, 1202 }, wide[] = { 74, 84, 70, 62 };
            for (int i = 0; i < 4; ++i)
            {
                auto* c = chips.add (new SourceChip (more[i]));
                addAndMakeVisible (c);
                c->setBounds (left[i], 122, wide[i], 22);
            }
        }
        choice (globalStart + gMode, 962, 148, 148);
        choice (globalStart + gVoiceMode, 1116, 148, 148);
        choice (globalStart + gKey, 962, 174, 70);
        choice (globalStart + gScale, 1036, 174, 130);
        auto* hint = add (new juce::Label ({}, "key lock"), 1170, 174, 94, 22);
        hint->setFont (font (12.0f));
        knob (globalStart + gGlide, "Glide", 970, 198, 90, 64);
        knob (globalStart + gCharacter, "Character", 1068, 198, 90, 64);
        knob (globalStart + gMaster, "Master", 1166, 198, 90, 64);
        setSound (0);
        select (0);
    }

    // Type over a macro chip to name it ("Wobble", "Riser"...). Enter keeps the name, Escape cancels.
    void renameMacro (int i)
    {
        renameDone = false;
        rename = std::make_unique<juce::TextEditor>();
        addAndMakeVisible (*rename);
        rename->setBounds (962 + i * 76, 6, 74, 22);
        rename->setInputRestrictions (14);
        rename->setText (juce::String (processor.bank()->macroNames[(size_t) i]), false);
        rename->selectAll();
        juce::Component::SafePointer<Bottom> safe (this);
        auto finish = [this, i, safe] (bool keep)
        {
            if (rename == nullptr || renameDone) return;
            renameDone = true;
            const auto text = rename->getText().trim().toStdString();
            juce::MessageManager::callAsync ([safe] { if (safe != nullptr) safe->rename.reset(); });
            if (keep) processor.editBank ([=] (Bank& b) { b.macroNames[(size_t) i] = text; });
        };
        rename->onReturnKey = [finish] { finish (true); };
        rename->onEscapeKey = [finish] { finish (false); };
        rename->onFocusLost = [finish] { finish (true); };
        rename->grabKeyboardFocus();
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
        rate = put (new Knob (processor, globalStart + gLfo1Rate + i, "Hz"), 864, 62, 70, 66);
        put (new Toggle (processor, globalStart + gLfo1Trig + i, "Retrig"), 858, 166, 88, 22);
        put (new Choice (processor, globalStart + gLfo1Kind + i), 854, 190, 94, 22);
        put (new Toggle (processor, globalStart + gLfo1RandPh + i, "Random ph."), 858, 214, 94, 22);
        for (int n = 0; n < 2; ++n)
        {
            auto* k = static_cast<Knob*> (put (new Knob (processor, globalStart + (n == 0 ? gLfo1Delay : gLfo1Fade) + i, n == 0 ? "Delay" : "Fade in"), 412 + n * 222, 202, 214, 22));
            k->compact = true; k->label.setVisible (false);
            k->dial.setSliderStyle (juce::Slider::LinearBar);
            k->dial.setDoubleClickReturnValue (true, 0.0);
            const juce::String name = n == 0 ? "Delay" : "Fade in";
            k->dial.textFromValueFunction = [name] (double v) { return name + "  " + juce::String (v, 2) + " s"; };
            k->dial.updateText();
            k->resized();
        }
        {
            auto* fine = static_cast<Knob*> (put (new Knob (processor, globalStart + gLfo1Fine + i, "Fine (cents)"), 858, 128, 88, 36));
            fine->dial.setSliderStyle (juce::Slider::LinearBar);
            fine->dial.setDoubleClickReturnValue (true, 0.0);
            fineKnob = fine;
        }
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
            const char* names[] = { "Sine", "Tri", "Saw", "Square" };
            for (int n = 0; n < 4; ++n)
            {
                auto* b = buttons.add (new juce::TextButton (names[n]));
                addAndMakeVisible (b);
                b->setBounds (412 + n * 56, 234, 52, 22);
                b->onClick = [this, n] { const int at = lfo; processor.editBank ([=] (Bank& bank) { bank.setLfo (at, lfoPreset (n)); }); };
            }
            auto* more = buttons.add (new juce::TextButton ("More shapes " + juce::String::charToString (0x25be)));
            addAndMakeVisible (more);
            more->setBounds (640, 234, 146, 22);
            more->onClick = [this, more]
            {
                juce::PopupMenu m;
                for (int n = 0; n < numLfoShapes; ++n)
                    m.addItem (lfoShapeName (n), [this, n] { const int at = lfo; processor.editBank ([=] (Bank& bank) { bank.setLfo (at, lfoPreset (n)); }); });
                m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (more));
            };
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
        fineKnob->setEnabled (processor.getParam (globalStart + gLfo1Sync + lfo) < 0.5f);
        repaint();
    }
    void refresh() override
    {
        if (shownChaos != (processor.getParam (globalStart + gLfo1Mode + lfo) > 0.5f)) update();
        rate->setEnabled (processor.getParam (globalStart + gLfo1Sync + lfo) < 0.5f);
        fineKnob->setEnabled (processor.getParam (globalStart + gLfo1Sync + lfo) < 0.5f);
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
    std::unique_ptr<juce::TextEditor> rename;
    bool renameDone = false;
    juce::Component *rate = nullptr, *smooth = nullptr, *seed = nullptr, *newSeed = nullptr, *fineKnob = nullptr;
    bool shownChaos = false;
    int lfo = 0;
};

// Pick a theme or build your own, and set how much the pictures glow.
struct ThemePopup : Popup, juce::ChangeListener
{
    ThemePopup (GremlinProcessor& p, std::function<void()> applyTheme)
        : Popup (p, { 80, 40, 880, 540 }, "Themes and glow"), apply (std::move (applyTheme))
    {
        currentColours (work);
        int i = 0;
        for (const auto& t : themes())
        {
            const juce::String name (t.name);
            button (name, 100, 90 + i * 36, 210, [this, name] { GremlinProcessor::setThemeName (name); if (apply) apply(); }, 30);
            ++i;
        }
        picker = std::make_unique<juce::ColourSelector> (juce::ColourSelector::showSliders | juce::ColourSelector::showColourspace, 4, 4);
        picker->setCurrentColour (juce::Colour (work[slot]), juce::dontSendNotification);
        picker->addChangeListener (this);
        addAndMakeVisible (*picker);
        picker->setBounds (560, 90, 380 - 20, 300);
        button ("Use my colours", 100, 492, 150, [this]
        {
            GremlinProcessor::setCustomTheme (colourString (work));
            GremlinProcessor::setThemeName ("Custom");
            if (apply) apply();
        }, 30);
        button ("Start from current", 260, 492, 150, [this] { currentColours (work); picker->setCurrentColour (juce::Colour (work[slot]), juce::dontSendNotification); repaint(); }, 30);
        auto* label = add (new juce::Label ({}, "Glow on pictures"), 100, 456, 140, 22);
        label->setFont (font (13.0f));
        glow = add (new juce::Slider (juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight), 240, 456, 290, 22);
        glow->setRange (0.0, 1.0, 0.01);
        glow->setValue (glowAmount, juce::dontSendNotification);
        glow->onValueChange = [this] { glowAmount = (float) glow->getValue(); };
        glow->onDragEnd = [this] { GremlinProcessor::setGlow (glowAmount); };
    }
    ~ThemePopup() override { picker->removeChangeListener (this); }
    void changeListenerCallback (juce::ChangeBroadcaster*) override { work[slot] = picker->getCurrentColour().getARGB(); repaint(); }

    void paint (juce::Graphics& g) override
    {
        Popup::paint (g);
        g.setColour (soft);
        g.setFont (font (13.0f));
        g.drawText ("Presets", 100, 62, 200, 20, juce::Justification::centredLeft);
        g.drawText ("Make your own: pick a part, then a colour", 340, 62, 360, 20, juce::Justification::centredLeft);
        static const char* names[] = { "Background", "Panels", "Displays", "Accent", "Soft accent", "Text" };
        for (int i = 0; i < 6; ++i)
        {
            auto row = juce::Rectangle<int> (340, 90 + i * 40, 200, 34);
            g.setColour (i == slot ? accent.withAlpha (0.35f) : deep);
            g.fillRoundedRectangle (row.toFloat(), 5);
            g.setColour (juce::Colour (work[i]));
            g.fillRoundedRectangle (row.removeFromLeft (44).reduced (4).toFloat(), 4);
            g.setColour (white);
            g.drawText (names[i], row.withTrimmedLeft (6), juce::Justification::centredLeft);
        }
        // A tiny preview of the result.
        const juce::Rectangle<int> preview (340, 336, 200, 104);
        g.setColour (juce::Colour (work[0])); g.fillRoundedRectangle (preview.toFloat(), 6);
        g.setColour (juce::Colour (work[1])); g.fillRoundedRectangle (preview.reduced (8).toFloat(), 5);
        g.setColour (juce::Colour (work[2])); g.fillRoundedRectangle (preview.reduced (16).withHeight (46).toFloat(), 4);
        g.setColour (juce::Colour (work[3])); g.drawLine ((float) preview.getX() + 24.0f, (float) preview.getY() + 46.0f, (float) preview.getX() + 80.0f, (float) preview.getY() + 28.0f, 2.5f);
        g.setColour (juce::Colour (work[4])); g.drawLine ((float) preview.getX() + 80.0f, (float) preview.getY() + 28.0f, (float) preview.getX() + 170.0f, (float) preview.getY() + 42.0f, 2.5f);
        g.setColour (juce::Colour (work[5])); g.setFont (font (12.0f)); g.drawText ("Aa  Text", preview.reduced (16).withTop (preview.getY() + 70), juce::Justification::centredLeft);
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        for (int i = 0; i < 6; ++i)
            if (juce::Rectangle<int> (340, 90 + i * 40, 200, 34).contains (e.getPosition()))
            {
                slot = i;
                picker->setCurrentColour (juce::Colour (work[slot]), juce::dontSendNotification);
                repaint();
                return;
            }
        Popup::mouseDown (e);
    }

    std::function<void()> apply;
    std::unique_ptr<juce::ColourSelector> picker;
    juce::Slider* glow = nullptr;
    juce::uint32 work[6] {};
    int slot = 3;
};

// Randomize with locks: switch a section off to keep it as it is.
struct RandomPopup : Popup
{
    inline static bool sections[7] = { true, true, true, true, true, false, false };
    inline static float amount = 0.6f;

    RandomPopup (GremlinProcessor& p, int soundIndex) : Popup (p, { 250, 100, 540, 420 }, soundIndex == 0 ? "Randomize the synth sound" : "Randomize this pad"), sound (soundIndex)
    {
        static const char* names[] = { "Oscillator A", "Oscillator B", "Filters", "Envelope", "FM, noise and crush", "Effects", "Modulation (LFOs and routing)" };
        for (int i = 0; i < 7; ++i)
        {
            auto* t = add (new juce::ToggleButton (names[i]), 280, 140 + i * 32, 300, 26);
            t->setToggleState (sections[i], juce::dontSendNotification);
            t->onClick = [t, i] { sections[i] = t->getToggleState(); };
        }
        auto* hint = add (new juce::Label ({}, "A section that is switched off stays locked."), 280, 366 - 4, 380, 20);
        hint->setFont (font (12.0f));
        auto* l = add (new juce::Label ({}, "How far"), 280, 392, 70, 22);
        l->setFont (font (13.0f));
        auto* s = add (new juce::Slider (juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight), 350, 392, 330, 22);
        s->setRange (0.05, 1.0, 0.01);
        s->setValue (amount, juce::dontSendNotification);
        s->onValueChange = [s] { amount = (float) s->getValue(); };
        button ("Randomize", 280, 440, 150, [this]
        {
            int mask = 0;
            for (int i = 0; i < 7; ++i) if (sections[i]) mask |= 1 << i;
            processor.randomize (sound, mask, amount);
        }, 34);
        button ("Close", 440, 440, 100, [this] { if (close) close(); }, 34);
    }
    int sound;
};

// Everything is laid out at 1280 x 720, then scaled to the window.
struct Main : juce::Component, juce::DragAndDropContainer, juce::FileDragAndDropTarget, juce::Timer
{
    // A file dropped anywhere that is not a sample panel goes into oscillator A of what you are editing.
    bool isInterestedInFileDrag (const juce::StringArray& files) override { return files.size() > 0; }
    void filesDropped (const juce::StringArray& files, int, int) override
    {
        const juce::File f (files[0]);
        const int base = soundStart (currentTab == 1 ? processor.selectedPad.load() + 1 : 0);
        if (processor.loadSample (f, base + sSample)) { processor.setParam (base + sAMode, 1); processor.setParam (base + sAOn, 1); if (page != nullptr) page->refresh(); }
        else warn ("Gremlux couldn't read \"" + f.getFileName() + "\" as audio. It can open wav, aiff, flac, ogg and mp3 files.");
    }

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
        for (auto* c : std::initializer_list<juce::Component*> { &undo, &redo, &ab, &dice, &presets, &previous, &next, &favourite, &save, &bottom })
            addAndMakeVisible (c);
        undo.setTooltip ("Step back through your changes."); redo.setTooltip ("Step forward again.");
        ab.setTooltip ("Switch between two versions of the patch (A/B) to compare them.");
        dice.setTooltip ("Randomize the sound. Choose which sections and how much.");
        previous.setTooltip ("Previous preset."); next.setTooltip ("Next preset.");
        presets.setTooltip ("Browse and search presets."); favourite.setTooltip ("Mark this preset as a favourite.");
        save.setTooltip ("Save this sound as a preset with a name, category and description.");
        tabs[0]->setTooltip ("The synth: oscillators, filters, envelopes."); tabs[1]->setTooltip ("Drum machine: 16 pads, each with its own sound.");
        tabs[2]->setTooltip ("Effects rack: add, reorder and layer as many effects as you like."); tabs[3]->setTooltip ("Modulation list: every LFO, envelope and macro connection.");
        undo.setBounds (460, 14, 54, 24);
        redo.setBounds (518, 14, 54, 24);
        ab.setBounds (576, 14, 36, 24);
        dice.setBounds (618, 14, 76, 24);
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
        dice.onClick = [this] { openPopup (std::make_unique<RandomPopup> (processor, currentTab == 1 ? processor.selectedPad.load() + 1 : 0), true); };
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
        m.addItem ("Themes and glow...", [safe] { if (safe) safe->openPopup (std::make_unique<ThemePopup> (safe->processor, [safe] { if (safe && safe->onTheme) safe->onTheme(); }), true); });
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
    juce::TextButton undo { "Undo" }, redo { "Redo" }, ab { "A" }, dice { "Randomize" }, previous { "<" }, next { ">" }, presets, favourite, save { "Save" };
    Bottom bottom;
    juce::MidiKeyboardComponent piano { processor.keyboard, juce::MidiKeyboardComponent::horizontalKeyboard };
    juce::TooltipWindow tooltips { this, 450 };
    juce::String current;
    std::function<void (int)> resize;
    std::function<void()> onTheme;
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
        ui::loadTheme();
        look.refresh();
        build();
        setResizable (true, true);
        setResizeLimits (640, 390, 1920, 1170);
        getConstrainer()->setFixedAspectRatio (1280.0 / 780.0);
        main->resize (juce::jlimit (640, 1920, width));
        ready = true;
        resized();
    }
    ~GremlinEditor() override { main.reset(); setLookAndFeel (nullptr); }
    void build()
    {
        const int tab = main != nullptr ? main->currentTab : 0;
        main = std::make_unique<ui::Main> (processor);
        addAndMakeVisible (*main);
        main->resize = [this] (int w) { setSize (w, juce::roundToInt ((float) w * 780.0f / 1280.0f)); };
        main->onTheme = [this]
        {
            juce::Component::SafePointer<GremlinEditor> safe (this);
            juce::MessageManager::callAsync ([safe] { if (safe != nullptr) { ui::loadTheme(); safe->look.refresh(); safe->build(); safe->resized(); safe->sendLookAndFeelChange(); } });
        };
        if (tab != 0) main->show (tab);
        if (ready) resized();
    }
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
