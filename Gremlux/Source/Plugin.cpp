#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"

using APVTS = juce::AudioProcessorValueTreeState;

static APVTS::ParameterLayout createLayout()
{
    APVTS::ParameterLayout layout;
    const gremlin::Params d;

    auto knob = [&] (const char* id, const char* name, float lo, float hi, float def, float centre = 0.0f)
    {
        juce::NormalisableRange<float> range (lo, hi);
        if (centre > 0.0f) range.setSkewForCentre (centre);
        layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, range, def));
    };
    auto choice = [&] (const char* id, const char* name, juce::StringArray items, int def)
    {
        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, name, items, def));
    };
    auto toggle = [&] (const char* id, const char* name, bool def)
    {
        layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id, 1 }, name, def));
    };

    knob ("wtPos", "Wave", 0.0f, 1.0f, d.wtPos);
    knob ("fmAmount", "FM Amount", 0.0f, 1.0f, d.fmAmount);
    knob ("fmRatio", "FM Ratio", 0.25f, 12.0f, d.fmRatio, 3.0f);
    knob ("noise", "Noise", 0.0f, 1.0f, d.noise);
    knob ("cutoff", "Cutoff", 20.0f, 20000.0f, d.cutoff, 1000.0f);
    knob ("resonance", "Resonance", 0.0f, 1.0f, d.resonance);
    choice ("filterType", "Filter Type", { "Low pass", "Band pass", "High pass" }, d.filterType);
    knob ("attack", "Attack", 0.001f, 5.0f, d.attack, 0.2f);
    knob ("decay", "Decay", 0.005f, 5.0f, d.decay, 0.3f);
    knob ("sustain", "Sustain", 0.0f, 1.0f, d.sustain);
    knob ("release", "Release", 0.005f, 8.0f, d.release, 0.4f);
    knob ("drive", "Drive", 0.0f, 1.0f, d.drive);
    knob ("gain", "Volume", 0.0f, 1.5f, d.gain);
    knob ("chaosAmount", "Chaos", 0.0f, 1.0f, d.chaosAmount);
    choice ("chaosRate", "Chaos Rate", { "1/4", "1/8", "1/16", "1/32", "1/8T", "1/16T" }, d.chaosRate);
    layout.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { "chaosSeed", 1 }, "Chaos Seed", 0, 9999, d.chaosSeed));
    toggle ("chaosPitch", "Chaos Pitch", d.chaosPitch);
    toggle ("chaosWave", "Chaos Wave", d.chaosWave);
    toggle ("chaosFm", "Chaos FM", d.chaosFm);
    toggle ("chaosFilter", "Chaos Filter", d.chaosFilter);
    return layout;
}

class GremlinProcessor : public juce::AudioProcessor
{
public:
    GremlinProcessor()
        : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
          state (*this, nullptr, "Gremlin", createLayout()) {}

    void prepareToPlay (double sampleRate, int) override { synth.prepare (sampleRate); freePpq = 0.0; }
    void releaseResources() override {}
    void reset() override { synth.reset(); }

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override
    {
        return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
    }

    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override
    {
        juce::ScopedNoDenormals noDenormals;
        buffer.clear();
        const auto p = readParams();

        double bpm = 120.0, ppq = freePpq;
        if (auto* host = getPlayHead())
            if (auto position = host->getPosition())
            {
                if (auto hostBpm = position->getBpm()) bpm = *hostBpm;
                // While the song plays, Chaos follows the song position so exports match.
                if (position->getIsPlaying())
                    if (auto hostPpq = position->getPpqPosition()) ppq = *hostPpq;
            }

        const double ppqPerSample = bpm / 60.0 / getSampleRate();
        auto* left = buffer.getWritePointer (0);
        const int total = buffer.getNumSamples();
        int done = 0;

        auto renderTo = [&] (int end)
        {
            if (end > done)
            {
                synth.render (left + done, end - done, p, ppq + done * ppqPerSample, bpm);
                done = end;
            }
        };

        for (const auto metadata : midi)        // split the block at each MIDI event
        {
            renderTo (juce::jlimit (0, total, metadata.samplePosition));
            const auto m = metadata.getMessage();

            if (m.isNoteOn())                   synth.noteOn (m.getNoteNumber(), m.getFloatVelocity(), p);
            else if (m.isNoteOff())             synth.noteOff (m.getNoteNumber());
            else if (m.isPitchWheel())          synth.setPitchBend (2.0f * (float) (m.getPitchWheelValue() - 8192) / 8192.0f);
            else if (m.isSustainPedalOn())      synth.setSustainPedal (true);
            else if (m.isSustainPedalOff())     synth.setSustainPedal (false);
            else if (m.isAllSoundOff())         synth.reset();
            else if (m.isAllNotesOff())         synth.allNotesOff();
        }
        renderTo (total);

        buffer.copyFrom (1, 0, buffer, 0, 0, total);
        freePpq = ppq + total * ppqPerSample;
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

    void getStateInformation (juce::MemoryBlock& data) override
    {
        if (auto xml = state.copyState().createXml())
            copyXmlToBinary (*xml, data);
    }

    void setStateInformation (const void* data, int size) override
    {
        if (auto xml = getXmlFromBinary (data, size))
            if (xml->hasTagName (state.state.getType()))
                state.replaceState (juce::ValueTree::fromXml (*xml));
    }

    APVTS state;

private:
    gremlin::Params readParams() const
    {
        auto get = [this] (const char* id) { return state.getRawParameterValue (id)->load(); };
        gremlin::Params p;
        p.wtPos = get ("wtPos");          p.fmAmount = get ("fmAmount");
        p.fmRatio = get ("fmRatio");      p.noise = get ("noise");
        p.cutoff = get ("cutoff");        p.resonance = get ("resonance");
        p.filterType = juce::roundToInt (get ("filterType"));
        p.attack = get ("attack");        p.decay = get ("decay");
        p.sustain = get ("sustain");      p.release = get ("release");
        p.drive = get ("drive");          p.gain = get ("gain");
        p.chaosAmount = get ("chaosAmount");
        p.chaosRate = juce::roundToInt (get ("chaosRate"));
        p.chaosSeed = juce::roundToInt (get ("chaosSeed"));
        p.chaosPitch = get ("chaosPitch") > 0.5f;
        p.chaosWave = get ("chaosWave") > 0.5f;
        p.chaosFm = get ("chaosFm") > 0.5f;
        p.chaosFilter = get ("chaosFilter") > 0.5f;
        return p;
    }

    gremlin::Synth synth;
    double freePpq = 0.0;
};

class GremlinEditor : public juce::AudioProcessorEditor
{
public:
    explicit GremlinEditor (GremlinProcessor& p) : AudioProcessorEditor (p), processor (p)
    {
        auto& look = getLookAndFeel();
        look.setColour (juce::Slider::rotarySliderFillColourId, accent);
        look.setColour (juce::Slider::thumbColourId, juce::Colours::white);
        look.setColour (juce::ToggleButton::tickColourId, accent);
        look.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff2a2438));

        for (auto* id : { "wtPos", "fmAmount", "fmRatio", "noise", "drive", "gain",
                          "cutoff", "resonance", "attack", "decay", "sustain", "release",
                          "chaosAmount", "chaosSeed" })
            addKnob (id);

        addCombo (filterType, filterAttachment, "filterType");
        addCombo (chaosRate, rateAttachment, "chaosRate");

        for (auto* id : { "chaosPitch", "chaosWave", "chaosFm", "chaosFilter" })
        {
            auto* button = toggles.add (new juce::ToggleButton (processor.state.getParameter (id)->getName (32).fromFirstOccurrenceOf (" ", false, false)));
            addAndMakeVisible (button);
            toggleAttachments.add (new APVTS::ButtonAttachment (processor.state, id, *button));
        }

        newSeed.onClick = [this]
        {
            auto* seed = processor.state.getParameter ("chaosSeed");
            seed->beginChangeGesture();
            seed->setValueNotifyingHost (juce::Random::getSystemRandom().nextFloat());
            seed->endChangeGesture();
        };
        addAndMakeVisible (newSeed);

        setSize (660, 440);
    }

    ~GremlinEditor() override = default;

    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colour (0xff17131f));
        g.setColour (accent);
        g.setFont (juce::Font (juce::FontOptions (26.0f, juce::Font::bold)));
        g.drawText ("GREMLUX", 20, 8, 200, 34, juce::Justification::centredLeft);

        g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
        g.drawText ("SOUND", 20, 48, 200, 18, juce::Justification::centredLeft);
        g.drawText ("FILTER + ENVELOPE", 20, 170, 250, 18, juce::Justification::centredLeft);
        g.drawText ("CHAOS", 20, 292, 200, 18, juce::Justification::centredLeft);
    }

    void resized() override
    {
        constexpr int w = 103, h = 98;
        auto place = [&] (int index, int x, int y)
        {
            labels[index]->setBounds (x, y, w, 18);
            knobs[index]->setBounds (x, y + 16, w, h - 16);
        };

        for (int i = 0; i < 6; ++i) place (i, 20 + i * w, 66);
        for (int i = 0; i < 6; ++i) place (6 + i, 20 + i * w, 188);
        place (12, 20, 310);
        place (13, 20 + w, 310);

        filterType.setBounds (370, 12, 130, 26);
        chaosRate.setBounds (240, 322, 110, 26);
        newSeed.setBounds (240, 360, 110, 26);
        for (int i = 0; i < toggles.size(); ++i)
            toggles[i]->setBounds (390 + (i / 2) * 120, 322 + (i % 2) * 38, 110, 26);
    }

private:
    void addKnob (const char* id)
    {
        auto* knob = knobs.add (new juce::Slider (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow));
        knob->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 72, 18);
        addAndMakeVisible (knob);
        knobAttachments.add (new APVTS::SliderAttachment (processor.state, id, *knob));
        knob->textFromValueFunction = [] (double v) { return juce::String (v, std::abs (v) >= 100.0 || juce::approximatelyEqual (v, std::floor (v)) ? 0 : 2); };
        knob->updateText();

        auto* label = labels.add (new juce::Label ({}, processor.state.getParameter (id)->getName (32)));
        label->setJustificationType (juce::Justification::centred);
        addAndMakeVisible (label);
    }

    void addCombo (juce::ComboBox& box, std::unique_ptr<APVTS::ComboBoxAttachment>& attachment, const char* id)
    {
        auto* param = dynamic_cast<juce::AudioParameterChoice*> (processor.state.getParameter (id));
        box.addItemList (param->choices, 1);
        addAndMakeVisible (box);
        attachment = std::make_unique<APVTS::ComboBoxAttachment> (processor.state, id, box);
    }

    const juce::Colour accent { 0xffb6ff3b };
    GremlinProcessor& processor;

    juce::OwnedArray<juce::Slider> knobs;
    juce::OwnedArray<juce::Label> labels;
    juce::OwnedArray<juce::ToggleButton> toggles;
    juce::ComboBox filterType, chaosRate;
    juce::TextButton newSeed { "New seed" };

    // Declared after the controls so they are destroyed first.
    juce::OwnedArray<APVTS::SliderAttachment> knobAttachments;
    juce::OwnedArray<APVTS::ButtonAttachment> toggleAttachments;
    std::unique_ptr<APVTS::ComboBoxAttachment> filterAttachment, rateAttachment;
};

juce::AudioProcessorEditor* GremlinProcessor::createEditor() { return new GremlinEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new GremlinProcessor(); }
