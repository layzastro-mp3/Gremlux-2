// Window: top bar, tabs, and the LFO / macro strip that is always visible.
#pragma once
#include "Pages.h"

namespace ui
{
// Everything is laid out at 1040 x 700, then scaled to the window.
struct Main : juce::Component, juce::DragAndDropContainer, juce::Timer
{
    explicit Main (GremlinProcessor& p) : processor (p), bottom (p)
    {
        const char* names[] = { "SYNTH", "DRUMS", "WAVE + FILTER", "FX", "MOD" };
        const int widths[] = { 70, 70, 120, 50, 60 };
        int x = 140;
        for (int i = 0; i < 5; ++i)
        {
            auto* t = tabs.add (new juce::TextButton (names[i]));
            addAndMakeVisible (t);
            t->setBounds (x, 12, widths[i], 28);
            x += widths[i] + 4;
            t->onClick = [this, i] { show (i); };
        }
        for (auto* c : std::initializer_list<juce::Component*> { &presets, &previous, &next, &save, &load, &bottom })
            addAndMakeVisible (c);
        previous.setBounds (548, 14, 28, 24);
        presets.setBounds (580, 14, 250, 24);
        next.setBounds (834, 14, 28, 24);
        save.setBounds (870, 14, 74, 24);
        load.setBounds (950, 14, 80, 24);
        bottom.setBounds (0, 494, 1040, 206);

        previous.onClick = [this] { step (-1); };
        next.onClick = [this] { step (1); };
        presets.onChange = [this]
        {
            const int id = presets.getSelectedId();
            const int factory = (int) factoryNames().size();
            if (id >= 1 && id <= factory) processor.loadFactory (id - 1);
            else if (id > factory && id - factory - 1 < files.size()) processor.loadPreset (files[id - factory - 1]);
            showName();
        };
        save.onClick = [this] { choose (true); };
        load.onClick = [this] { choose (false); };
        fillPresets();
        show (0);
        setSize (1040, 700);
        startTimerHz (30);
    }

    void fillPresets()
    {
        presets.clear (juce::dontSendNotification);
        int id = 1;
        presets.addSectionHeading ("Built in");
        for (auto* n : factoryNames()) presets.addItem (n, id++);
        files = GremlinProcessor::folder ("Presets").findChildFiles (juce::File::findFiles, true, "*.gremlux");
        files.sort();
        if (! files.isEmpty()) presets.addSectionHeading ("Yours");
        for (const auto& f : files) presets.addItem (f.getFileNameWithoutExtension(), id++);
        showName();
    }
    void showName() { presets.setText (processor.presetName, juce::dontSendNotification); current = processor.presetName; }
    void step (int by)
    {
        const int total = (int) factoryNames().size() + files.size();
        int at = 0;
        for (int i = 0; i < total; ++i)
        {
            const auto name = i < (int) factoryNames().size() ? juce::String (factoryNames()[(size_t) i]) : files[i - (int) factoryNames().size()].getFileNameWithoutExtension();
            if (name == processor.presetName) at = i;
        }
        presets.setSelectedId ((at + by + total) % total + 1, juce::sendNotificationSync);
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
            if (! ok) juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Gremlux", "That didn't work. Check the file and folder.");
            safe->fillPresets();
        });
    }

    void show (int tab)
    {
        page.reset();
        if (tab == 0) page = std::make_unique<SynthPage> (processor);
        else if (tab == 1) page = std::make_unique<DrumsPage> (processor);
        else if (tab == 2) page = std::make_unique<EditorsPage> (processor);
        else if (tab == 3) page = std::make_unique<FxPage> (processor);
        else page = std::make_unique<ModPage> (processor);
        addAndMakeVisible (*page);
        page->setBounds (0, 52, 1040, 440);
        page->refresh();
        for (int i = 0; i < tabs.size(); ++i) tabs[i]->setToggleState (i == tab, juce::dontSendNotification);
    }

    void timerCallback() override
    {
        if (current != processor.presetName) showName();
        if (page != nullptr) page->refresh();
        bottom.refresh();
        if (seen != processor.bankVersion.load()) { seen = processor.bankVersion.load(); repaint(); }
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (background);
        g.setColour (white);
        g.setFont (font (26.0f));
        g.drawText ("GREMLUX", 14, 8, 130, 36, juce::Justification::centredLeft);
    }

    struct Bottom : Page
    {
        explicit Bottom (GremlinProcessor& p) : Page (p)
        {
            for (int i = 0; i < numLfos; ++i)
            {
                auto* c = chips.add (new SourceChip (srcLfo1 + i));
                addAndMakeVisible (c);
                c->setBounds (10 + i * 84, 8, 80, 24);
                c->onClick = [this, i] { select (i); };
            }
            addAndMakeVisible (shape);
            shape.setBounds (10, 38, 400, 128);
            shape.get = [this] { const auto& s = processor.bank()->lfos[(size_t) lfo]; return std::vector<float> (s.begin(), s.end()); };
            shape.set = [this] (const std::vector<float>& v) { const int i = lfo; processor.editBank ([&] (Bank& b) { std::copy_n (v.begin(), lfoPoints, b.lfos[(size_t) i].begin()); }); };
            shape.playhead = [this] { return processor.lfoPhase[(size_t) lfo].load(); };

            const int sources[] = { srcMacro1, srcMacro2, srcMacro3, srcMacro4 };
            for (int i = 0; i < 4; ++i)
            {
                knob (globalStart + gMacro1 + i, {}, 522 + i * 72, 26, 70, 72);
                auto* c = chips.add (new SourceChip (sources[i]));
                addAndMakeVisible (c);
                c->setBounds (522 + i * 72, 6, 70, 22);
            }
            auto* env = chips.add (new SourceChip (srcEnv2));
            auto* vel = chips.add (new SourceChip (srcVelocity));
            auto* rnd = chips.add (new SourceChip (srcRandom));
            for (auto* c : { env, vel, rnd }) addAndMakeVisible (c);
            env->setBounds (522, 102, 70, 22);
            vel->setBounds (522, 130, 70, 22);
            rnd->setBounds (522, 158, 70, 22);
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
            auto* rate = controls.add (new Knob (processor, globalStart + gLfo1Rate + i, "Hz"));
            auto* sync = controls.add (new Choice (processor, globalStart + gLfo1Sync + i));
            auto* trig = controls.add (new Toggle (processor, globalStart + gLfo1Trig + i, "Retrig"));
            for (auto* c : controls) addAndMakeVisible (c);
            sync->setBounds (418, 38, 90, 22);
            rate->setBounds (428, 62, 70, 76);
            trig->setBounds (420, 142, 90, 22);
            const char* names[] = { "Sine", "Tri", "Saw", "Square", "Steps" };
            if (buttons.isEmpty())
                for (int k = 0; k < 5; ++k)
                {
                    auto* b = buttons.add (new juce::TextButton (names[k]));
                    addAndMakeVisible (b);
                    b->setBounds (10 + k * 80, 172, 76, 22);
                    b->onClick = [this, k] { const int n = lfo; processor.editBank ([=] (Bank& bank) { bank.lfos[(size_t) n] = basicLfo (k); }); };
                }
            repaint();
        }
        void refresh() override { shape.repaint(); }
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
        DrawPad shape;
        int lfo = 0;
    };

    GremlinProcessor& processor;
    juce::OwnedArray<juce::TextButton> tabs;
    std::unique_ptr<Page> page;
    juce::ComboBox presets;
    juce::TextButton previous { "<" }, next { ">" }, save { "Save" }, load { "Load file" };
    Bottom bottom;
    juce::Array<juce::File> files;
    juce::String current;
    std::unique_ptr<juce::FileChooser> chooser;
    int seen = -1;
};
} // namespace ui

class GremlinEditor : public juce::AudioProcessorEditor
{
public:
    explicit GremlinEditor (GremlinProcessor& p) : AudioProcessorEditor (p)
    {
        setLookAndFeel (&look);
        main = std::make_unique<ui::Main> (p);
        addAndMakeVisible (*main);
        setResizable (true, true);
        setResizeLimits (780, 525, 1560, 1050);
        getConstrainer()->setFixedAspectRatio (1040.0 / 700.0);
        setSize (1040, 700);
    }
    ~GremlinEditor() override { main.reset(); setLookAndFeel (nullptr); }
    void resized() override
    {
        if (main != nullptr) main->setTransform (juce::AffineTransform::scale ((float) getWidth() / 1040.0f));
    }

private:
    ui::Look look;
    std::unique_ptr<ui::Main> main;
};
