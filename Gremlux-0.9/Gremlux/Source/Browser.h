// Preset browser and the save form.
#pragma once
#include "Pages.h"

namespace ui
{
inline const juce::StringArray& categories()
{
    static const juce::StringArray c { "Synth", "Bass", "Lead", "Pluck", "Pad", "Keys", "Arp", "Vocal", "Atmosphere", "Orchestral", "Hyperpop", "Drums", "FX" };
    return c;
}

struct PresetEntry
{
    juce::String name, category, author, description;
    int factory = -1;
    juce::File file;
};

inline std::vector<PresetEntry> allPresets()
{
    std::vector<PresetEntry> list;
    for (int i = 0; i < (int) factoryNames().size(); ++i)
        list.push_back ({ factoryNames()[(size_t) i], factoryInfo (i).category, "Gremlux", factoryInfo (i).description, i, {} });

    juce::Array<juce::File> roots { GremlinProcessor::folder ("Presets") };
    for (const auto& path : GremlinProcessor::extraFolders())
        if (juce::File (path).isDirectory()) roots.add (juce::File (path));

    for (const auto& root : roots)
    {
        auto files = root.findChildFiles (juce::File::findFiles, true, "*.gremlux");
        files.sort();
        for (const auto& f : files)
        {
            // The folder a preset sits in is its category, unless the preset says otherwise.
            const auto parent = f.getParentDirectory();
            PresetEntry e { f.getFileNameWithoutExtension(), parent == root ? juce::String ("Synth") : parent.getFileName(), {}, {}, -1, f };
            juce::XmlDocument doc (f);
            if (auto xml = doc.getDocumentElement (true))        // only the opening tag, which holds the info
            {
                if (xml->hasAttribute ("category")) e.category = xml->getStringAttribute ("category");
                e.author = xml->getStringAttribute ("author");
                e.description = xml->getStringAttribute ("description");
            }
            list.push_back (std::move (e));
        }
    }
    return list;
}

// The built-in categories first, then any the user has made.
inline juce::StringArray allCategories (const std::vector<PresetEntry>& presets)
{
    auto names = categories();
    for (const auto& e : presets)
        if (e.category.isNotEmpty() && ! names.contains (e.category, true)) names.add (e.category);
    return names;
}

inline void loadPresetEntry (GremlinProcessor& p, const PresetEntry& e)
{
    if (e.factory >= 0) p.loadFactory (e.factory);
    else if (! p.loadPreset (e.file)) warn ("Couldn't open that preset.");
    p.checkpoint();
}

struct Browser : Popup, juce::ListBoxModel
{
    explicit Browser (GremlinProcessor& p) : Popup (p, { 140, 20, 1000, 600 }, "PRESETS")
    {
        all = allPresets();
        for (int i = 0; i < maxFilters; ++i)
        {
            auto* b = button ({}, 156, 60, 130, [this, i] { filter = filters[i]->getButtonText(); update(); }, 28);
            filters.add (b);
        }
        search.setTextToShowWhenEmpty ("Search...", soft);
        search.onTextChange = [this] { update(); };
        addAndMakeVisible (search);
        search.setBounds (300, 60, 420, 28);
        list.setModel (this);
        list.setRowHeight (28);
        list.setColour (juce::ListBox::backgroundColourId, deep);
        addAndMakeVisible (list);
        list.setBounds (300, 96, 420, 508);
        button ("Folders...", 736, 500, 388, [this] { folderMenu(); }, 28);
        button ("Favourite", 736, 540, 186, [this]
        {
            GremlinProcessor::toggleFavourite (processor.presetName);
            update();
        }, 28);
        button ("Open a file...", 936, 540, 188, [this] { choose ("Presets", "*.gremlux", false, [this] (juce::File f)
        {
            loadPresetEntry (processor, { f.getFileNameWithoutExtension(), {}, {}, {}, -1, f });
            repaint();
        }); }, 28);
        update();
    }

    void folderMenu()
    {
        juce::PopupMenu m;
        juce::Component::SafePointer<Browser> safe (this);
        m.addItem ("Open my presets folder", [] { GremlinProcessor::folder ("Presets").revealToUser(); });
        m.addItem ("Add another folder...", [safe]
        {
            if (safe == nullptr) return;
            safe->chooser = std::make_unique<juce::FileChooser> ("Choose a folder with presets", GremlinProcessor::folder ("Presets"));
            safe->chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [safe] (const juce::FileChooser& c)
            {
                if (safe == nullptr || c.getResult() == juce::File()) return;
                auto folders = GremlinProcessor::extraFolders();
                folders.addIfNotAlreadyThere (c.getResult().getFullPathName());
                GremlinProcessor::setExtraFolders (folders);
                safe->reload();
            });
        });
        const auto folders = GremlinProcessor::extraFolders();
        if (! folders.isEmpty()) m.addSeparator();
        for (const auto& path : folders)
            m.addItem ("Remove: " + path, [safe, path]
            {
                if (safe == nullptr) return;
                auto f = GremlinProcessor::extraFolders();
                f.removeString (path);
                GremlinProcessor::setExtraFolders (f);
                safe->reload();
            });
        m.showMenuAsync (juce::PopupMenu::Options());
    }
    void reload() { all = allPresets(); update(); }

    void update()
    {
        // One button per category, squeezed to fit.
        names = juce::StringArray { "All", "Favourites" };
        names.addArray (allCategories (all));
        const int count = juce::jmin (names.size(), (int) maxFilters);
        const int step = juce::jmin (34, 520 / juce::jmax (1, count));
        for (int i = 0; i < maxFilters; ++i)
        {
            filters[i]->setVisible (i < count);
            if (i < count) { filters[i]->setButtonText (names[i]); filters[i]->setBounds (156, 60 + i * step, 130, step - 4); }
        }
        shown.clear();
        const auto favourites = GremlinProcessor::favourites();
        const auto text = search.getText();
        for (int i = 0; i < (int) all.size(); ++i)
        {
            const auto& e = all[(size_t) i];
            const bool inside = filter == "All" || (filter == "Favourites" ? favourites.contains (e.name) : e.category == filter);
            if (inside && (text.isEmpty() || (e.name + " " + e.author + " " + e.description).containsIgnoreCase (text))) shown.push_back (i);
        }
        for (auto* b : filters) b->setToggleState (b->isVisible() && b->getButtonText() == filter, juce::dontSendNotification);
        list.updateContent();
        repaint();
    }

    int getNumRows() override { return (int) shown.size(); }
    void paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool) override
    {
        if (row < 0 || row >= (int) shown.size()) return;
        const auto& e = all[(size_t) shown[(size_t) row]];
        const bool current = e.name == processor.presetName;
        if (current) g.fillAll (accent);
        g.setColour (current ? deep : white);
        g.setFont (font (14.0f, current));
        const bool favourite = GremlinProcessor::favourites().contains (e.name);
        g.drawText ((favourite ? juce::String::charToString (0x2605) + " " : juce::String()) + e.name, 10, 0, w - 90, h, juce::Justification::centredLeft);
        g.setFont (font (11.0f, false));
        g.drawText (e.category, w - 80, 0, 70, h, juce::Justification::centredRight);
    }
    void listBoxItemClicked (int row, const juce::MouseEvent&) override
    {
        if (row < 0 || row >= (int) shown.size()) return;
        loadPresetEntry (processor, all[(size_t) shown[(size_t) row]]);
        list.repaint();
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        Popup::paint (g);
        g.setColour (white);
        g.setFont (font (22.0f));
        g.drawFittedText (processor.presetName, 736, 60, 388, 60, juce::Justification::topLeft, 2);
        g.setColour (accent);
        g.setFont (font (13.0f));
        g.drawText (processor.category + (processor.author.isEmpty() ? juce::String() : "  |  by " + processor.author), 736, 124, 388, 20, juce::Justification::centredLeft);
        g.setColour (white);
        g.setFont (font (14.0f, false));
        g.drawFittedText (processor.description, 736, 152, 388, 370, juce::Justification::topLeft, 18);
    }
    void refresh() override {}

    static constexpr int maxFilters = 24;
    juce::StringArray names;
    std::vector<PresetEntry> all;
    std::vector<int> shown;
    juce::String filter { "All" };
    juce::Array<juce::TextButton*> filters;
    juce::TextEditor search;
    juce::ListBox list;
};

struct SaveForm : Popup
{
    explicit SaveForm (GremlinProcessor& p) : Popup (p, { 390, 40, 500, 400 }, "SAVE PRESET")
    {
        for (auto* e : { &name, &author, &description }) addAndMakeVisible (e);
        addAndMakeVisible (category);
        name.setBounds (520, 90, 350, 28);
        author.setBounds (520, 126, 350, 28);
        category.setBounds (520, 162, 350, 28);
        description.setMultiLine (true);
        description.setReturnKeyStartsNewLine (true);
        description.setBounds (520, 198, 350, 150);
        category.setEditableText (true);
        category.addItemList (allCategories (allPresets()), 1);

        const bool own = processor.author != "Gremlux" && processor.author.isNotEmpty();
        name.setText (processor.presetName, false);
        author.setText (own ? processor.author : GremlinProcessor::userName(), false);
        category.setText (processor.category.isEmpty() ? juce::String ("Synth") : processor.category, juce::dontSendNotification);
        description.setText (processor.description, false);
        name.onTextChange = [this] { confirm = false; save->setButtonText ("Save"); };
        save = button ("Save", 620, 378, 140, [this] { write(); }, 30);
    }
    void write()
    {
        const auto file = juce::File::createLegalFileName (name.getText().trim());
        if (file.isEmpty()) return warn ("Give the preset a name first.");
        const auto chosen = category.getText().trim().isEmpty() ? juce::String ("Synth") : category.getText().trim();
        const auto target = GremlinProcessor::folder ("Presets").getChildFile (juce::File::createLegalFileName (chosen)).getChildFile (file + ".gremlux");
        if (target.existsAsFile() && ! confirm) { confirm = true; save->setButtonText ("Replace it?"); return; }
        target.getParentDirectory().createDirectory();
        processor.author = author.getText().trim();
        processor.category = chosen;
        processor.description = description.getText();
        GremlinProcessor::setUserName (processor.author);
        if (! processor.savePreset (target)) return warn ("Couldn't save there.");
        if (close) close();
    }
    void paint (juce::Graphics& g) override
    {
        Popup::paint (g);
        g.setColour (white);
        g.setFont (font (13.0f));
        const char* labels[] = { "Name", "Author", "Category", "Description" };
        for (int i = 0; i < 4; ++i) g.drawText (labels[i], 400, 90 + i * 36, 110, 28, juce::Justification::centredRight);
    }
    juce::TextEditor name, author, description;
    juce::ComboBox category;
    juce::TextButton* save = nullptr;
    bool confirm = false;
};
} // namespace ui
