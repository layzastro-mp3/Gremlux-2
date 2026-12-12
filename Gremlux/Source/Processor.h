// The plugin itself: parameters, MIDI, saving, loading and importing.
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Presets.h"

using APVTS = juce::AudioProcessorValueTreeState;

inline juce::StringArray choicesFor (std::string id)
{
    if (id.size() > 1 && id[0] == 'p' && id.find ('_') != std::string::npos) id = id.substr (id.find ('_') + 1);   // pad copies
    juce::StringArray s;
    if (id == "table")            for (int i = 0; i < gremlin::numTables; ++i) s.add (gremlin::tableName (i));
    else if (id == "warpType")    for (int i = 0; i < 6; ++i) s.add (gremlin::warpName (i));
    else if (id == "filterType")  for (int i = 0; i < gremlin::numFilterTypes; ++i) s.add (gremlin::filterName (i));
    else if (id == "choke")       s = { "None", "1", "2", "3", "4" };
    else if (id == "mode")        s = { "Synth", "Drums", "Pad on keys" };
    else if (id == "chaosRate")   s = { "1/4", "1/8", "1/16", "1/32", "1/8T", "1/16T" };
    else if (id == "distType")    s = { "Soft", "Hard", "Fold" };
    else if (id == "stutRate" || id == "monTime" || id == "delTime") s = { "1/4", "1/8D", "1/8", "1/16", "1/8T", "1/32" };
    else if (id.size() == 8 && id.rfind ("lfo", 0) == 0 && id.substr (4) == "Sync")
        s = { "Hz", "4 bars", "2 bars", "1 bar", "1/2", "1/4", "1/8", "1/16", "1/32", "1/8T" };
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
            name = juce::String (id).initialSectionContainingOnly ("abcdefghijklmnopqrstuvwxyz").toUpperCase() + " " + name;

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

class GremlinProcessor : public juce::AudioProcessor
{
public:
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
    }

    // ---- audio ----
    void prepareToPlay (double sampleRate, int) override { synth.prepare (sampleRate); freePpq = 0.0; }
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
        if (auto* host = getPlayHead())
            if (auto position = host->getPosition())
            {
                if (auto hostBpm = position->getBpm()) bpm = *hostBpm;
                // While the song plays, Chaos and synced LFOs follow the song position so exports match.
                if (position->getIsPlaying())
                    if (auto hostPpq = position->getPpqPosition()) ppq = *hostPpq;
            }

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
            if (m.isNoteOn())                synth.noteOn (m.getNoteNumber(), m.getFloatVelocity(), values);
            else if (m.isNoteOff())          synth.noteOff (m.getNoteNumber(), values);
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
    }

    // ---- bank (tables, curves, LFO shapes, mod routing); message thread only ----
    std::shared_ptr<const gremlin::Bank> bank() const { return currentBank; }

    void publish (std::shared_ptr<gremlin::Bank> next)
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
        for (int l = 0; l < gremlin::numLfos; ++l) addList ("LFO", l, b->lfos[(size_t) l].data(), gremlin::lfoPoints);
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
            else if (e->hasTagName ("LFO") && juce::isPositiveAndBelow (slot, gremlin::numLfos))
                readList (*e, next->lfos[(size_t) slot].data(), gremlin::lfoPoints);
            else if (e->hasTagName ("MOD"))
            {
                const int source = e->getIntAttribute ("source");
                const int dest = gremlin::indexOfParam (e->getStringAttribute ("dest").toStdString());
                if (dest >= 0 && juce::isPositiveAndBelow (source, (int) gremlin::numSources) && (int) next->mods.size() < gremlin::maxMods)
                    next->mods.push_back ({ source, dest, juce::jlimit (-1.0f, 1.0f, (float) e->getDoubleAttribute ("depth")) });
            }
        }
        apply (v, std::move (next));
        return true;
    }

    void apply (const gremlin::ParamValues& v, std::shared_ptr<gremlin::Bank> next)
    {
        publish (std::move (next));
        for (int i = 0; i < gremlin::numParams; ++i)
            params[(size_t) i]->setValueNotifyingHost (params[(size_t) i]->convertTo0to1 (v[i]));
    }

    void loadFactory (int which)
    {
        auto patch = gremlin::factoryPatch (which);
        presetName = gremlin::factoryNames()[(size_t) which];
        apply (patch.values, std::make_shared<gremlin::Bank> (patch.bank));
    }

    static juce::File folder (const char* sub)
    {
        auto f = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Gremlux").getChildFile (sub);
        f.createDirectory();
        return f;
    }

    bool savePreset (const juce::File& file) { presetName = file.getFileNameWithoutExtension(); return toXml()->writeTo (file); }

    bool loadPreset (const juce::File& file)
    {
        auto xml = juce::parseXML (file);
        if (xml == nullptr || ! fromXml (*xml)) return false;
        presetName = file.getFileNameWithoutExtension();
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
        copyXmlToBinary (*xml, data);
    }
    void setStateInformation (const void* data, int size) override
    {
        if (auto xml = getXmlFromBinary (data, size))
            if (fromXml (*xml)) presetName = xml->getStringAttribute ("preset", "Init");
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
            setParam (base + sTable, (float) r.nextInt (numFactoryTables));
            nudge (sPos, 0.5f); nudge (sWarp, 0.3f); nudge (sFm, 0.25f); nudge (sRatio, 0.2f); nudge (sDetune, 0.2f);
            setParam (base + sWarpType, (float) r.nextInt (6));
        }
        if (groups & 2) { nudge (sCutoff, 0.25f); nudge (sReso, 0.3f); nudge (sDrive, 0.2f); }
        if (groups & 4) { nudge (sDecay, 0.2f); nudge (sPitchEnv, 0.15f); if (sound == 0) { nudge (sAttack, 0.1f); nudge (sRelease, 0.2f); } }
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
    juce::MidiKeyboardState keyboard;
    juce::String presetName { "Init" };
    std::atomic<int> selectedPad { 0 }, scopeWrite { 0 }, bankVersion { 0 };
    std::array<std::atomic<float>, 1024> scope {};
    std::array<std::atomic<float>, gremlin::numLfos> lfoPhase {};
    std::atomic<float> wavePosition { 0.5f };

private:
    std::array<std::atomic<float>*, gremlin::numParams> raw {};
    gremlin::Synth synth;
    gremlin::ParamValues values;
    juce::SpinLock bankLock;
    std::shared_ptr<const gremlin::Bank> currentBank, audioBank;
    std::vector<std::shared_ptr<const gremlin::Bank>> retired;
    double freePpq = 0.0;
};
