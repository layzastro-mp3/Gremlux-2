// The plugin itself: parameters, MIDI, saving, loading and importing.
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Presets.h"

using APVTS = juce::AudioProcessorValueTreeState;

inline juce::StringArray choicesFor (std::string id)
{
    if (id.size() > 1 && id[0] == 'p' && id.find ('_') != std::string::npos) id = id.substr (id.find ('_') + 1);   // pad copies
    if (id.size() > 2 && id[id.size() - 2] == '_' && id.back() >= '2' && id.back() <= '8') id.resize (id.size() - 2);       // effect copies
    juce::StringArray s;
    if (id == "voiceMode")          s = { "Poly", "Mono", "Legato" };
    else if (id == "key")         s = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    else if (id == "scale")       for (int i = 0; i < gremlin::numScales; ++i) s.add (gremlin::scaleName (i));
    else if (id == "table" || id == "bTable")            for (int i = 0; i < gremlin::numTables; ++i) s.add (gremlin::tableName (i));
    else if (id == "warpType" || id == "bWarpType") for (int i = 0; i < 6; ++i) s.add (gremlin::warpName (i));
    else if (id == "filterType" || id == "filter2Type")  for (int i = 0; i < gremlin::numFilterTypes; ++i) s.add (gremlin::filterName (i));
    else if (id == "choke")       s = { "None", "1", "2", "3", "4" };
    else if (id == "mode")        s = { "Synth", "Drums", "Pad on keys" };
    else if (id == "aMode" || id == "bMode") s = { "Wavetable", "Sample", "Granular" };
    else if (id == "fmSource")    s = { "FM: Sine", "FM: Osc B" };
    else if (id == "noiseType")   s = { "White", "Pink", "Crackle", "Digital", "Sample" };
    else if (id.size() == 8 && id.rfind ("lfo", 0) == 0 && id.substr (4) == "Mode") s = { "Shape", "Chaos", "Chaos Notes" };
    else if (id.size() == 8 && id.rfind ("lfo", 0) == 0 && id.substr (4) == "Kind") for (int i = 0; i < 3; ++i) s.add (gremlin::lfoKindName (i));
    else if (id == "aUniMode" || id == "bUniMode") for (int i = 0; i < 3; ++i) s.add (gremlin::uniModeName (i));
    else if (id == "aChord" || id == "bChord")     for (int i = 0; i < gremlin::numChords; ++i) s.add (gremlin::chordName (i));
    else if (id == "route")       for (int i = 0; i < gremlin::numRoutes; ++i) s.add (gremlin::routeName (i));
    else if (id == "distType")    for (int i = 0; i < gremlin::numDistTypes; ++i) s.add (gremlin::distName (i));
    else if (id == "revType")     s = { "Hall", "Room", "Plate", "Spring", "Shimmer", "Reverse", "Gated", "Infinite", "Cathedral" };
    else if (id == "resChord")    s = { "Octaves", "Fifth", "Minor", "Major", "Sus4", "Diminished", "Inharmonic" };
    else if (id == "ottType")     s = { "Classic", "Soft" };
    else if (id == "fltType")     for (int i = 0; i < gremlin::numFilterTypes; ++i) s.add (gremlin::filterName (i));
    else if (id == "stutRate" || id == "monTime" || id == "delTime") s = { "1/4", "1/8D", "1/8", "1/16", "1/8T", "1/32" };
    else if (id.size() == 8 && id.rfind ("lfo", 0) == 0 && id.substr (4) == "Sync")
        s = { "Hz", "4 bars", "2 bars", "1 bar", "1/2", "1/4", "1/8", "1/16", "1/32", "1/8T",
              "1/64", "1/128", "1/4T", "1/16T", "1/8D", "1/4D", "1/2D", "6 beats", "8 bars", "16 bars", "1/16D", "1/32T" };
    return s;
}

inline APVTS::ParameterLayout createLayout()
{
    APVTS::ParameterLayout layout;
    for (int i = 0; i < gremlin::numParams; ++i)
    {
        const auto& d = gremlin::defOf (i);
        const auto id = gremlin::paramId (i);
        juce::String name (d.name);
        if (i >= gremlin::numSound && i < gremlin::fxStart) name = "Pad " + juce::String (i / gremlin::numSound) + " " + name;
        else if (i >= gremlin::fxStart && i < gremlin::globalStart)
            {
            const int copy = (i - gremlin::fxStart) / gremlin::numFx;
            name = juce::String (id).initialSectionContainingOnly ("abcdefghijklmnopqrstuvwxyz").toUpperCase()
                   + (copy > 0 ? " " + juce::String (copy + 1) : juce::String()) + " " + name;
        }

        const juce::ParameterID pid { id, 1 };
        const auto choices = choicesFor (id);
        if (! choices.isEmpty())
            layout.add (std::make_unique<juce::AudioParameterChoice> (pid, name, choices, (int) d.def));
        else if (d.kind == 2)
            layout.add (std::make_unique<juce::AudioParameterBool> (pid, name, d.def > 0.5f));
        else if (d.kind == 1)
            layout.add (std::make_unique<juce::AudioParameterInt> (pid, name, (int) d.lo, (int) d.hi, (int) d.def));
        else
        {
            juce::NormalisableRange<float> range (d.lo, d.hi);
            range.skew = gremlin::skewOf (d);
            layout.add (std::make_unique<juce::AudioParameterFloat> (pid, name, range, d.def));
        }
    }
    return layout;
}

// Builds wavetable packs in the background the first time a sound asks for one.
struct PackThread : juce::Thread
{
    PackThread() : juce::Thread ("Gremlux wavetables") {}
    void run() override { while (! threadShouldExit()) { gremlin::buildWantedPacks(); wait (20); } }
};

class GremlinProcessor : public juce::AudioProcessor
{
public:
    ~GremlinProcessor() override { packThread.stopThread (3000); }

    GremlinProcessor()
        : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
          state (*this, nullptr, "Gremlin", createLayout())
    {
        for (int i = 0; i < gremlin::numParams; ++i)
        {
            params[(size_t) i] = state.getParameter (gremlin::paramId (i));
            raw[(size_t) i] = state.getRawParameterValue (gremlin::paramId (i));
        }
        publish (std::make_shared<gremlin::Bank>());
        for (auto& c : ccMap) c = -1;
        packThread.startThread (juce::Thread::Priority::low);
    }

    // ---- audio ----
    void prepareToPlay (double sampleRate, int) override { synth.prepare (sampleRate); freePpq = 0.0; wasPlaying = false; }
    void releaseResources() override {}
    void reset() override { synth.reset(); }
    bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }

    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override
    {
        juce::ScopedNoDenormals noDenormals;
        buffer.clear();
        const int total = buffer.getNumSamples();
        keyboard.processNextMidiBuffer (midi, 0, total, true);      // adds clicks from the on-screen pads

        {
            const juce::SpinLock::ScopedTryLockType lock (bankLock);
            if (lock.isLocked()) audioBank = currentBank;
        }
        for (int i = 0; i < gremlin::numParams; ++i) values[i] = raw[(size_t) i]->load();
        synth.setSelectedPad (selectedPad.load());

        double bpm = 120.0, ppq = freePpq;
        bool playing = false;
        if (auto* host = getPlayHead())
            if (auto position = host->getPosition())
            {
                if (auto hostBpm = position->getBpm()) bpm = *hostBpm;
                // While the song plays, Chaos and synced LFOs follow the song position so exports match.
                playing = position->getIsPlaying();
                if (playing)
                    if (auto hostPpq = position->getPpqPosition()) ppq = *hostPpq;
            }

        if (wasPlaying && ! playing) synth.transportStopped();
        wasPlaying = playing;

        const double ppqPerSample = bpm / 60.0 / getSampleRate();
        auto* left = buffer.getWritePointer (0);
        auto* right = buffer.getWritePointer (1);
        int done = 0;
        auto renderTo = [&] (int end)
        {
            if (end > done)
            {
                synth.render (left + done, right + done, end - done, values, *audioBank, ppq + done * ppqPerSample, bpm);
                done = end;
            }
        };

        for (const auto metadata : midi)
        {
            renderTo (juce::jlimit (0, total, metadata.samplePosition));
            const auto m = metadata.getMessage();
            if (m.isController() && m.getControllerNumber() != 64 && m.getControllerNumber() < 120)
            {
                const int cc = m.getControllerNumber();
                if (cc == 1) synth.setModWheel ((float) m.getControllerValue() / 127.0f);
                const int target = learnTarget.load();
                if (target >= 0) { ccMap[(size_t) cc] = target; learnTarget = -1; }
                const int mapped = ccMap[(size_t) cc].load();
                if (mapped >= 0) params[(size_t) mapped]->setValueNotifyingHost ((float) m.getControllerValue() / 127.0f);
            }
            else if (m.isNoteOn())           synth.noteOn (m.getNoteNumber(), m.getFloatVelocity(), values);
            else if (m.isNoteOff())          synth.noteOff (m.getNoteNumber(), values);
            else if (m.isChannelPressure())  synth.setAftertouch ((float) m.getChannelPressureValue() / 127.0f);
            else if (m.isAftertouch())       synth.setAftertouch ((float) m.getAfterTouchValue() / 127.0f);
            else if (m.isPitchWheel())       synth.setPitchBend (2.0f * (float) (m.getPitchWheelValue() - 8192) / 8192.0f);
            else if (m.isSustainPedalOn())   synth.setSustainPedal (true);
            else if (m.isSustainPedalOff())  synth.setSustainPedal (false);
            else if (m.isAllSoundOff())      synth.reset();
            else if (m.isAllNotesOff())      synth.allNotesOff();
        }
        renderTo (total);
        freePpq = ppq + total * ppqPerSample;

        for (int i = 0; i < total; ++i)
        {
            const int w = scopeWrite.load (std::memory_order_relaxed);
            scope[(size_t) w].store (0.5f * (left[i] + right[i]), std::memory_order_relaxed);
            scopeWrite.store ((w + 1) % (int) scope.size(), std::memory_order_relaxed);
        }
        for (int i = 0; i < gremlin::numLfos; ++i) lfoPhase[(size_t) i] = synth.lfoPhaseOut[(size_t) i];
        wavePosition = synth.positionOut;
        wavePositionB = synth.positionOutB;
    }

    // ---- bank (tables, curves, LFO shapes, mod routing); message thread only ----
    std::shared_ptr<const gremlin::Bank> bank() const { return currentBank; }

    void publish (std::shared_ptr<const gremlin::Bank> next)
    {
        std::shared_ptr<const gremlin::Bank> old;
        {
            const juce::SpinLock::ScopedLockType lock (bankLock);
            old = currentBank;
            currentBank = std::move (next);
            if (audioBank == nullptr) audioBank = currentBank;
        }
        if (old != nullptr) retired.push_back (std::move (old));
        // Old copies are freed here, never on the audio thread.
        retired.erase (std::remove_if (retired.begin(), retired.end(), [] (const auto& b) { return b.use_count() == 1; }), retired.end());
        ++bankVersion;
    }

    template <typename Fn> void editBank (Fn change)
    {
        auto next = std::make_shared<gremlin::Bank> (*currentBank);
        change (*next);
        publish (std::move (next));
    }

    void addMod (int source, int dest)
    {
        editBank ([=] (gremlin::Bank& b)
        {
            for (auto& m : b.mods) if (m.source == source && m.dest == dest) return;
            if ((int) b.mods.size() < gremlin::maxMods) b.mods.push_back ({ source, dest, 0.25f });
        });
    }

    void setParam (int index, float plain)
    {
        auto* p = params[(size_t) index];
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (plain));
        p->endChangeGesture();
    }
    float getParam (int index) const { return raw[(size_t) index]->load(); }

    // ---- saving and presets ----
    std::unique_ptr<juce::XmlElement> toXml() const
    {
        auto root = std::make_unique<juce::XmlElement> ("Gremlin");
        for (int i = 0; i < gremlin::numParams; ++i)
        {
            auto* e = root->createNewChildElement ("PARAM");
            e->setAttribute ("id", juce::String (gremlin::paramId (i)));
            e->setAttribute ("value", (double) getParam (i));
        }
        const auto b = bank();
        for (int t = 0; t < gremlin::numUserTables; ++t)
        {
            const auto& table = b->userTables[(size_t) t];
            if (table == gremlin::factoryTable (0)) continue;
            juce::MemoryOutputStream out;
            for (const auto& frame : table->frames()) out.write (frame.data(), frame.size() * sizeof (float));
            auto* e = root->createNewChildElement ("TABLE");
            e->setAttribute ("slot", t);
            e->setAttribute ("data", out.getMemoryBlock().toBase64Encoding());
        }
        auto addList = [&] (const char* tag, int slot, const float* v, int n)
        {
            juce::StringArray s;
            for (int i = 0; i < n; ++i) s.add (juce::String (v[i], 4));
            auto* e = root->createNewChildElement (tag);
            e->setAttribute ("slot", slot);
            e->setAttribute ("data", s.joinIntoString (" "));
        };
        for (int c = 0; c < gremlin::numUserFilters; ++c) addList ("CURVE", c, b->curves[(size_t) c].data(), gremlin::curvePoints);
        for (int l = 0; l < gremlin::numLfos; ++l)
        {
            std::vector<float> flat;
            for (const auto& p : b->lfoNodes[(size_t) l]) flat.insert (flat.end(), { p.x, p.y, p.curve });
            addList ("NODES", l, flat.data(), (int) flat.size());
        }
        for (int s = 0; s < gremlin::numSampleSlots; ++s)
            if (const auto& sample = b->samples[(size_t) s])
            {
                std::vector<int16_t> pcm (sample->data.size());
                for (size_t i = 0; i < pcm.size(); ++i) pcm[i] = (int16_t) juce::roundToInt (juce::jlimit (-1.0f, 1.0f, sample->data[i]) * 32767.0f);
                auto* e = root->createNewChildElement ("SAMPLE");
                e->setAttribute ("slot", s);
                e->setAttribute ("name", juce::String (sample->name));
                e->setAttribute ("rate", sample->rate);
                e->setAttribute ("data", juce::MemoryBlock (pcm.data(), pcm.size() * sizeof (int16_t)).toBase64Encoding());
            }
        {
            juce::StringArray order;
            for (int k : b->rack) order.add (juce::String ((k / gremlin::numKinds) * 100 + k % gremlin::numKinds));
            auto* rack = root->createNewChildElement ("RACK");
            rack->setAttribute ("v", 2);                      // copy * 100 + effect, so adding effects never renumbers old saves
            rack->setAttribute ("order", order.joinIntoString (" "));
        }
        {
            auto* names = root->createNewChildElement ("MACRONAMES");
            for (int i = 0; i < 4; ++i) names->setAttribute ("n" + juce::String (i), juce::String (b->macroNames[(size_t) i]));
        }
        for (const auto& m : b->mods)
        {
            auto* e = root->createNewChildElement ("MOD");
            e->setAttribute ("source", m.source);
            e->setAttribute ("dest", juce::String (gremlin::paramId (m.dest)));
            e->setAttribute ("depth", (double) m.depth);
        }
        return root;
    }

    bool fromXml (const juce::XmlElement& xml)
    {
        if (! xml.hasTagName ("Gremlin")) return false;
        gremlin::ParamValues v;
        auto next = std::make_shared<gremlin::Bank>();

        auto readList = [] (const juce::XmlElement& e, float* dest, int n)
        {
            juce::StringArray s;
            s.addTokens (e.getStringAttribute ("data"), " ", "");
            for (int i = 0; i < std::min (n, s.size()); ++i) dest[i] = juce::jlimit (0.0f, 1.0f, s[i].getFloatValue());
        };

        for (auto* e : xml.getChildIterator())
        {
            const int slot = e->getIntAttribute ("slot");
            if (e->hasTagName ("PARAM"))
            {
                const int i = gremlin::indexOfParam (e->getStringAttribute ("id").toStdString());
                if (i >= 0) v[i] = (float) e->getDoubleAttribute ("value");
            }
            else if (e->hasTagName ("TABLE") && juce::isPositiveAndBelow (slot, gremlin::numUserTables))
            {
                juce::MemoryBlock data;
                if (data.fromBase64Encoding (e->getStringAttribute ("data")) && data.getSize() >= gremlin::Wavetable::size * sizeof (float))
                {
                    std::vector<float> samples (data.getSize() / sizeof (float));
                    std::memcpy (samples.data(), data.getData(), samples.size() * sizeof (float));
                    std::vector<gremlin::Wavetable::Frame> frames;
                    for (size_t at = 0; at + gremlin::Wavetable::size <= samples.size() && frames.size() < gremlin::Wavetable::maxFrames; at += gremlin::Wavetable::size)
                        frames.emplace_back (samples.begin() + (std::ptrdiff_t) at, samples.begin() + (std::ptrdiff_t) (at + gremlin::Wavetable::size));
                    next->userTables[(size_t) slot] = std::make_shared<const gremlin::Wavetable> (std::move (frames));
                }
            }
            else if (e->hasTagName ("CURVE") && juce::isPositiveAndBelow (slot, gremlin::numUserFilters))
                readList (*e, next->curves[(size_t) slot].data(), gremlin::curvePoints);
            else if (e->hasTagName ("LFO") && juce::isPositiveAndBelow (slot, gremlin::numLfos))     // version 0.2 shapes
            {
                gremlin::LfoShape old {};
                readList (*e, old.data(), gremlin::lfoPoints);
                next->setLfo (slot, gremlin::pointsFromSamples (old.data(), gremlin::lfoPoints, 0.02f));
            }
            else if (e->hasTagName ("NODES") && juce::isPositiveAndBelow (slot, gremlin::numLfos))
            {
                juce::StringArray s;
                s.addTokens (e->getStringAttribute ("data"), " ", "");
                gremlin::Points points;
                for (int i = 0; i + 2 < s.size() && points.size() < 64; i += 3)
                    points.push_back ({ juce::jlimit (0.0f, 1.0f, s[i].getFloatValue()), juce::jlimit (0.0f, 1.0f, s[i + 1].getFloatValue()),
                                        juce::jlimit (-1.0f, 1.0f, s[i + 2].getFloatValue()) });
                if (points.size() >= 2) next->setLfo (slot, points);
            }
            else if (e->hasTagName ("SAMPLE") && juce::isPositiveAndBelow (slot, gremlin::numSampleSlots))
            {
                juce::MemoryBlock data;
                if (data.fromBase64Encoding (e->getStringAttribute ("data")) && data.getSize() >= 64)
                {
                    auto sample = std::make_shared<gremlin::Sample>();
                    sample->name = e->getStringAttribute ("name").toStdString();
                    sample->rate = juce::jlimit (8000.0, 384000.0, e->getDoubleAttribute ("rate", 48000.0));
                    const size_t count = std::min<size_t> (data.getSize() / sizeof (int16_t), maxSampleLength);
                    sample->data.resize (count);
                    const auto* pcm = static_cast<const int16_t*> (data.getData());
                    for (size_t i = 0; i < count; ++i) sample->data[i] = (float) pcm[i] / 32767.0f;
                    next->samples[(size_t) slot] = sample;
                }
            }
            else if (e->hasTagName ("RACK"))
            {
                juce::StringArray order;
                order.addTokens (e->getStringAttribute ("order"), " ", "");
                const bool modern = e->getIntAttribute ("v") >= 2;
                for (const auto& k : order)
                {
                    const int n = k.getIntValue();
                    const int copy = modern ? n / 100 : n / 17, kind = modern ? n % 100 : n % 17;     // 0.7 and older used 17 effects
                    if (copy < gremlin::fxCopies && kind < gremlin::numKinds) next->rack.push_back (copy * gremlin::numKinds + kind);
                }
            }
            else if (e->hasTagName ("MACRONAMES"))
            {
                for (int i = 0; i < 4; ++i) next->macroNames[(size_t) i] = e->getStringAttribute ("n" + juce::String (i)).substring (0, 14).toStdString();
            }
            else if (e->hasTagName ("MOD"))
            {
                const int source = e->getIntAttribute ("source");
                const int dest = gremlin::indexOfParam (e->getStringAttribute ("dest").toStdString());
                if (dest >= 0 && juce::isPositiveAndBelow (source, (int) gremlin::numSources) && (int) next->mods.size() < gremlin::maxMods)
                    next->mods.push_back ({ source, dest, juce::jlimit (-1.0f, 1.0f, (float) e->getDoubleAttribute ("depth")) });
            }
        }
        convertOldChaos (xml, v, *next);
        next->rack = shownRack (v, *next);
        apply (v, std::move (next));
        return true;
    }

    // Projects from 0.1 and 0.2 had a separate Chaos panel; rebuild it with chaos LFOs.
    static void convertOldChaos (const juce::XmlElement& xml, gremlin::ParamValues& v, gremlin::Bank& bank)
    {
        using namespace gremlin;
        auto old = [&xml] (const char* id, double fallback)
        {
            for (auto* e : xml.getChildIterator())
                if (e->hasTagName ("PARAM") && e->getStringAttribute ("id") == id) return e->getDoubleAttribute ("value");
            return fallback;
        };
        const float amount = (float) old ("chaosAmount", 0.0);
        if (amount <= 0.0f) return;

        static constexpr int sync[] = { 5, 6, 7, 8, 9, 9 };
        auto lfo = [&] (int n, int mode)
        {
            v[globalStart + gLfo1Mode + n] = (float) mode;
            v[globalStart + gLfo1Sync + n] = (float) sync[juce::jlimit (0, 5, (int) old ("chaosRate", 2))];
            v[globalStart + gLfo1Seed + n] = (float) old ("chaosSeed", 1);
            v[globalStart + gLfo1Smooth + n] = 0.0f;
            v[globalStart + gLfo1Trig + n] = 0.0f;
        };
        lfo (3, 1);
        if (old ("chaosWave", 1) > 0.5) bank.mods.push_back ({ srcLfo4, sPos, amount });
        if (old ("chaosFm", 1) > 0.5) bank.mods.push_back ({ srcLfo4, sFm, amount });
        if (old ("chaosFilter", 1) > 0.5) bank.mods.push_back ({ srcLfo4, sCutoff, amount * 0.4f });
        if (old ("chaosPitch", 0) > 0.5) { lfo (2, 2); bank.mods.push_back ({ srcLfo3, sTune, 1.0f / 6.0f }); }
    }

    void apply (const gremlin::ParamValues& v, std::shared_ptr<const gremlin::Bank> next)
    {
        publish (std::move (next));
        for (int i = 0; i < gremlin::numParams; ++i)
            params[(size_t) i]->setValueNotifyingHost (params[(size_t) i]->convertTo0to1 (v[i]));
    }

    // The effects to list: the chosen ones, plus any that are switched on.
    static std::vector<int> shownRack (const gremlin::ParamValues& v, const gremlin::Bank& bank)
    {
        auto list = bank.rack;
        for (int slot = 0; slot < gremlin::numSlots; ++slot)
            if (v[gremlin::fxStart + gremlin::slotSwitch (slot)] > 0.5f && std::find (list.begin(), list.end(), slot) == list.end())
                list.push_back (slot);
        return list;
    }

    void loadFactory (int which)
    {
        auto patch = gremlin::factoryPatch (which);
        const auto& info = gremlin::factoryInfo (which);
        presetName = gremlin::factoryNames()[(size_t) which];
        category = info.category;
        description = info.description;
        author = "Gremlux";
        patch.bank.rack = shownRack (patch.values, patch.bank);
        apply (patch.values, std::make_shared<gremlin::Bank> (patch.bank));
    }

    // ---- samples ----
    static constexpr size_t maxSampleLength = 480000;      // about ten seconds

    // Loads a file for the sample parameter "index", picking a free slot so other sounds keep theirs.
    bool loadSample (const juce::File& file, int index)
    {
        using namespace gremlin;
        std::vector<float> data;
        double rate = 0;
        if (! readAudio (file, data, rate)) return false;
        auto sample = std::make_shared<Sample>();
        data.resize (std::min (data.size(), maxSampleLength));
        sample->data = std::move (data);
        sample->rate = rate;
        sample->name = file.getFileNameWithoutExtension().toStdString();

        std::array<bool, numSampleSlots> used {};
        for (int sound = 0; sound <= numPads; ++sound)
        {
            const int base = soundStart (sound);
            for (int o = 0; o < 2; ++o)
            {
                const auto& k = oscKeys (o);
                if (base + k.sample != index && getParam (base + k.mode) > 0.5f) used[(size_t) getParam (base + k.sample)] = true;
            }
            if (base + sNoiseSample != index && getParam (base + sNoiseType) > 3.5f) used[(size_t) getParam (base + sNoiseSample)] = true;
        }
        int slot = (int) getParam (index);
        if (used[(size_t) slot])
            for (int s = 0; s < numSampleSlots; ++s)
                if (! used[(size_t) s]) { slot = s; break; }

        editBank ([&] (Bank& b) { b.samples[(size_t) slot] = sample; });
        setParam (index, (float) slot);
        return true;
    }

    // ---- undo, redo and A/B (message thread) ----
    struct Snapshot { gremlin::ParamValues values; std::shared_ptr<const gremlin::Bank> bank; };

    Snapshot snapshot() const
    {
        Snapshot s;
        for (int i = 0; i < gremlin::numParams; ++i) s.values[i] = getParam (i);
        s.bank = currentBank;
        return s;
    }
    void restore (const Snapshot& s) { apply (s.values, s.bank); }

    void checkpoint()
    {
        auto now = snapshot();
        if (! history.empty() && history[historyAt].bank == now.bank && history[historyAt].values.v == now.values.v) return;
        if (! history.empty()) history.resize (historyAt + 1);
        history.push_back (std::move (now));
        if (history.size() > 60) history.erase (history.begin());
        historyAt = history.size() - 1;
    }
    void stepHistory (int by)
    {
        checkpoint();
        const auto next = (long) historyAt + by;
        if (next < 0 || next >= (long) history.size()) return;
        historyAt = (size_t) next;
        restore (history[historyAt]);
        history[historyAt] = snapshot();     // knobs may round, so remember what was really applied
    }

    void switchAB()
    {
        ab[(size_t) abIndex] = snapshot();
        abIndex ^= 1;
        if (ab[(size_t) abIndex].bank != nullptr) restore (ab[(size_t) abIndex]);
        checkpoint();
    }

    // ---- settings shared by every copy of the plugin ----
    static juce::File settingsFile() { return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Gremlux").getChildFile ("settings.xml"); }
    static std::unique_ptr<juce::XmlElement> readSettings()
    {
        auto xml = juce::parseXML (settingsFile());
        if (xml == nullptr) xml = std::make_unique<juce::XmlElement> ("SETTINGS");
        return xml;
    }
    static void writeSettings (const juce::XmlElement& xml) { settingsFile().getParentDirectory().createDirectory(); xml.writeTo (settingsFile()); }

    static int defaultWidth() { return juce::jlimit (640, 1920, readSettings()->getIntAttribute ("width", 1040)); }
    static void setDefaultWidth (int w) { auto s = readSettings(); s->setAttribute ("width", w); writeSettings (*s); }
    static juce::String userName() { return readSettings()->getStringAttribute ("author"); }
    static void setUserName (const juce::String& n) { auto s = readSettings(); s->setAttribute ("author", n); writeSettings (*s); }
    // Extra places to look for presets, on top of Documents\Gremlux\Presets.
    static juce::StringArray extraFolders() { return juce::StringArray::fromTokens (readSettings()->getStringAttribute ("presetFolders"), "|", ""); }
    static void setExtraFolders (const juce::StringArray& f) { auto s = readSettings(); s->setAttribute ("presetFolders", f.joinIntoString ("|")); writeSettings (*s); }
    static juce::String themeName() { return readSettings()->getStringAttribute ("theme", "Periwinkle"); }
    static void setThemeName (const juce::String& n) { auto s = readSettings(); s->setAttribute ("theme", n); writeSettings (*s); }
    static juce::String customTheme() { return readSettings()->getStringAttribute ("themeCustom"); }      // six hex colours, space separated
    static void setCustomTheme (const juce::String& n) { auto s = readSettings(); s->setAttribute ("themeCustom", n); writeSettings (*s); }
    static float glow() { return (float) readSettings()->getDoubleAttribute ("glow", 0.5); }
    static void setGlow (float g) { auto s = readSettings(); s->setAttribute ("glow", (double) g); writeSettings (*s); }
    static juce::StringArray favourites() { return juce::StringArray::fromTokens (readSettings()->getStringAttribute ("favourites"), "|", ""); }
    static void toggleFavourite (const juce::String& name)
    {
        auto f = favourites();
        if (f.contains (name)) f.removeString (name); else f.add (name);
        auto s = readSettings();
        s->setAttribute ("favourites", f.joinIntoString ("|"));
        writeSettings (*s);
    }

    static juce::File folder (const char* sub)
    {
        auto f = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Gremlux").getChildFile (sub);
        f.createDirectory();
        return f;
    }

    bool savePreset (const juce::File& file)
    {
        presetName = file.getFileNameWithoutExtension();
        auto xml = toXml();
        xml->setAttribute ("author", author);
        xml->setAttribute ("category", category);
        xml->setAttribute ("description", description);
        return xml->writeTo (file);
    }
    void readInfo (const juce::XmlElement& xml)
    {
        author = xml.getStringAttribute ("author");
        category = xml.getStringAttribute ("category", "Synth");
        description = xml.getStringAttribute ("description");
    }

    bool loadPreset (const juce::File& file)
    {
        auto xml = juce::parseXML (file);
        if (xml == nullptr || ! fromXml (*xml)) return false;
        presetName = file.getFileNameWithoutExtension();
        readInfo (*xml);
        return true;
    }

    static bool readAudio (const juce::File& file, std::vector<float>& out, double& rate)
    {
        juce::AudioFormatManager formats;
        formats.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));
        if (reader == nullptr || reader->lengthInSamples < 2) return false;
        const int n = (int) std::min<juce::int64> (reader->lengthInSamples, 2048 * gremlin::Wavetable::maxFrames * 4);
        juce::AudioBuffer<float> b (1, n);
        reader->read (&b, 0, n, 0, true, false);
        out.assign (b.getReadPointer (0), b.getReadPointer (0) + n);
        rate = reader->sampleRate;
        return true;
    }

    static bool writeWav (const juce::File& file, const std::vector<float>& samples)
    {
        file.deleteFile();
        std::unique_ptr<juce::OutputStream> stream = file.createOutputStream();
        if (stream == nullptr) return false;
        juce::WavAudioFormat wav;
        auto writer = wav.createWriterFor (stream, juce::AudioFormatWriterOptions{}.withSampleRate (48000.0).withNumChannels (1).withBitsPerSample (32));
        if (writer == nullptr) return false;
        const float* channels[] = { samples.data() };
        return writer->writeFromFloatArrays (channels, 1, (int) samples.size());
    }

    void getStateInformation (juce::MemoryBlock& data) override
    {
        auto xml = toXml();
        xml->setAttribute ("preset", presetName);
        xml->setAttribute ("author", author);
        xml->setAttribute ("category", category);
        xml->setAttribute ("description", description);
        xml->setAttribute ("width", editorWidth.load());
        for (int cc = 0; cc < 128; ++cc)
            if (ccMap[(size_t) cc].load() >= 0)
            {
                auto* e = xml->createNewChildElement ("CC");
                e->setAttribute ("n", cc);
                e->setAttribute ("id", juce::String (gremlin::paramId (ccMap[(size_t) cc].load())));
            }
        copyXmlToBinary (*xml, data);
    }
    void setStateInformation (const void* data, int size) override
    {
        if (auto xml = getXmlFromBinary (data, size))
            if (fromXml (*xml))
            {
                presetName = xml->getStringAttribute ("preset", "Init");
                for (auto& c : ccMap) c = -1;
                for (auto* e : xml->getChildIterator())
                    if (e->hasTagName ("CC"))
                    {
                        const int index = gremlin::indexOfParam (e->getStringAttribute ("id").toStdString());
                        if (index >= 0 && juce::isPositiveAndBelow (e->getIntAttribute ("n"), 128)) ccMap[(size_t) e->getIntAttribute ("n")] = index;
                    }
                readInfo (*xml);
                editorWidth = xml->getIntAttribute ("width", editorWidth.load());
            }
    }

    // Randomise part of a sound. groups: 1 oscillator, 2 filter, 4 envelope.
    void mutate (int sound, int groups)
    {
        using namespace gremlin;
        auto& r = juce::Random::getSystemRandom();
        const int base = soundStart (sound);
        auto nudge = [&] (int key, float amount)
        {
            const auto& d = soundDefs()[(size_t) key];
            setParam (base + key, from01 (d, to01 (d, getParam (base + key)) + (r.nextFloat() * 2.0f - 1.0f) * amount));
        };
        if (groups & 1)
        {
            for (int o = 0; o < 2; ++o)
            {
                const auto& k = oscKeys (o);
                if (getParam (base + k.on) < 0.5f) continue;
                if (getParam (base + k.mode) < 0.5f) setParam (base + k.table, (float) r.nextInt (numFactoryTables));
                nudge (k.pos, 0.5f); nudge (k.warp, 0.3f); nudge (k.detune, 0.2f);
                setParam (base + k.warpType, (float) r.nextInt (6));
            }
            nudge (sFm, 0.25f); nudge (sRatio, 0.2f);
        }
        if ((groups & 2) && (getParam (base + sF2A) + getParam (base + sF2B) + getParam (base + sF2N)) > 0.5f) { nudge (sF2Cutoff, 0.25f); nudge (sF2Reso, 0.3f); }
        if (groups & 2) { nudge (sCutoff, 0.25f); nudge (sReso, 0.3f); nudge (sDrive, 0.2f); }
        if (groups & 4) { nudge (sDecay, 0.2f); nudge (sPitchEnv, 0.15f); if (sound == 0) { nudge (sAttack, 0.1f); nudge (sRelease, 0.2f); } }
    }

    // Sections for randomize(): which parts of a sound may change.
    enum { rndOscA = 1, rndOscB = 2, rndFilter = 4, rndEnvelope = 8, rndColour = 16, rndEffects = 32, rndModulation = 64, rndAll = 127 };

    // amount 1 = anywhere in range, smaller = a nudge away from what is there.
    void randomize (int sound, int sections, float amount)
    {
        using namespace gremlin;
        auto& r = juce::Random::getSystemRandom();
        const int base = soundStart (sound);
        auto move = [&] (int index, float lo = 0.0f, float hi = 1.0f)
        {
            const auto& d = defOf (index);
            const float now = to01 (d, getParam (index));
            const float target = lo + (hi - lo) * r.nextFloat();
            setParam (index, from01 (d, now + (target - now) * amount));
        };
        auto pick = [&] (int index, int count) { if (r.nextFloat() < amount) setParam (index, (float) r.nextInt (count)); };
        for (int o = 0; o < 2; ++o)
            if (sections & (o == 0 ? rndOscA : rndOscB))
            {
                const auto& k = oscKeys (o);
                if (getParam (base + k.mode) < 0.5f) pick (base + k.table, numTables);
                move (base + k.pos); move (base + k.warp, 0.0f, 0.8f); move (base + k.detune, 0.0f, 0.6f);
                pick (base + k.warpType, 6);
                if (r.nextFloat() < amount * 0.5f) setParam (base + k.unison, (float) (1 + r.nextInt (5)));
            }
        if (sections & rndFilter)
        {
            if (r.nextFloat() < amount) { int t = r.nextInt (numFilterTypes); if (isUserFilter (t)) t = fLow12; setParam (base + sFilter, (float) t); }
            move (base + sCutoff, 0.25f, 1.0f); move (base + sReso, 0.0f, 0.8f); move (base + sDrive, 0.0f, 0.6f);
            if (getParam (base + sF2A) + getParam (base + sF2B) + getParam (base + sF2N) > 0.5f)
            {
                if (r.nextFloat() < amount) { int t = r.nextInt (numFilterTypes); if (isUserFilter (t)) t = fHigh12; setParam (base + sF2Type, (float) t); }
                move (base + sF2Cutoff); move (base + sF2Reso, 0.0f, 0.8f);
            }
        }
        if (sections & rndEnvelope)
        {
            move (base + sDecay, 0.0f, 0.7f); move (base + sSustain);
            if (sound == 0) { move (base + sAttack, 0.0f, 0.4f); move (base + sRelease, 0.0f, 0.7f); }
            move (base + sPitchEnv, 0.4f, 0.6f);
        }
        if (sections & rndColour) { move (base + sFm, 0.0f, 0.7f); move (base + sRatio); move (base + sNoise, 0.0f, 0.4f); move (base + sCrush, 0.0f, 0.5f); }
        if (sections & rndEffects)
        {
            for (int k = 0; k < numKinds; ++k)
            {
                const auto& info = fxInfo()[(size_t) k];
                if (r.nextFloat() < amount * 0.18f) setParam (fxStart + info.on, getParam (fxStart + info.on) > 0.5f ? 0.0f : 1.0f);
                if (getParam (fxStart + info.on) < 0.5f) continue;
                for (int i : info.knobs)
                    if (i >= 0 && fxDefs()[(size_t) i].kind == 0 && fxDefs()[(size_t) i].lo < fxDefs()[(size_t) i].hi && r.nextFloat() < 0.5f)
                    {
                        const auto& d = fxDefs()[(size_t) i];
                        const float now = to01 (d, getParam (fxStart + i));
                        setParam (fxStart + i, from01 (d, now + (0.15f + 0.7f * r.nextFloat() - now) * amount));
                    }
            }
        }
        if (sections & rndModulation)
        {
            static constexpr int targets[] = { sPos, sWarp, sFm, sCutoff, sDetune, sBPos, sReso, sTune };
            editBank ([&] (Bank& b)
            {
                b.mods.erase (std::remove_if (b.mods.begin(), b.mods.end(), [base] (const ModSlot& m) { return m.dest >= base && m.dest < base + numSound; }), b.mods.end());
                for (int i = 0; i < numLfos; ++i) if (r.nextFloat() < amount) b.setLfo (i, lfoPreset (r.nextInt (numLfoShapes)));
                const int count = 1 + (int) (amount * 3.0f);
                for (int i = 0; i < count && (int) b.mods.size() < maxMods; ++i)
                    b.mods.push_back ({ r.nextInt (numLfos), base + targets[r.nextInt (8)], (r.nextFloat() * 2.0f - 1.0f) * (0.2f + 0.5f * amount) });
            });
        }
    }

    void mutateFx()
    {
        using namespace gremlin;
        auto& r = juce::Random::getSystemRandom();
        static constexpr int switches[] = { xStutOn, xShredOn, xMonOn, xChorOn, xRobotOn, xCrushOn };
        for (int s : switches) setParam (fxStart + s, r.nextFloat() < 0.2f ? 1.0f : 0.0f);
        for (int i = 0; i < numFx; ++i)
            if (fxDefs()[(size_t) i].kind == 0 && r.nextFloat() < 0.35f)
                setParam (fxStart + i, from01 (fxDefs()[(size_t) i], 0.15f + 0.7f * r.nextFloat()));
    }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Gremlux"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    APVTS state;
    std::array<juce::RangedAudioParameter*, gremlin::numParams> params {};
    float fxMeter (int copy, int i) const { return synth.effectMeter (copy, i); }
    juce::MidiKeyboardState keyboard;
    juce::String presetName { "Init" }, author { "Gremlux" }, category { "Synth" }, description;
    std::atomic<int> editorWidth { 0 };       // 0 until the window has been sized
    std::atomic<int> selectedPad { 0 }, scopeWrite { 0 }, bankVersion { 0 };
    std::array<std::atomic<float>, 1024> scope {};
    std::array<std::atomic<float>, gremlin::numLfos> lfoPhase {};
    std::atomic<float> wavePosition { 0.5f }, wavePositionB { 0.5f };
    std::array<std::atomic<int>, 128> ccMap;          // MIDI CC number -> parameter index, or -1
    std::atomic<int> learnTarget { -1 };              // parameter waiting for a CC
    int ccFor (int index) const { for (int c = 0; c < 128; ++c) if (ccMap[(size_t) c].load() == index) return c; return -1; }
    void clearCc (int index) { for (auto& c : ccMap) if (c.load() == index) c = -1; }

private:
    std::array<std::atomic<float>*, gremlin::numParams> raw {};
    gremlin::Synth synth;
    gremlin::ParamValues values;
    juce::SpinLock bankLock;
    std::shared_ptr<const gremlin::Bank> currentBank, audioBank;
    std::vector<std::shared_ptr<const gremlin::Bank>> retired;
    double freePpq = 0.0;
    bool wasPlaying = false;
    std::vector<Snapshot> history;
    size_t historyAt = 0;
    std::array<Snapshot, 2> ab;
    PackThread packThread;

public:
    int abIndex = 0;
};
