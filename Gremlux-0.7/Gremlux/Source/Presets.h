// Built-in sounds. Values are plain numbers, keyed by parameter ID.
#pragma once
#include "Engine.h"

namespace gremlin
{
inline int indexOfParam (const std::string& id)
{
    for (int i = 0; i < numParams; ++i)
        if (paramId (i) == id) return i;
    return -1;
}

struct Patch
{
    ParamValues values;
    Bank bank;
    Patch& set (const std::string& id, float v) { const int i = indexOfParam (id); if (i >= 0) values[i] = v; else unknownIds().push_back (id); return *this; }
    static std::vector<std::string>& unknownIds() { static std::vector<std::string> ids; return ids; }      // a typo in a preset shows up here
    Patch& mod (int source, const std::string& id, float depth)
    {
        const int i = indexOfParam (id);
        if (i >= 0) bank.mods.push_back ({ source, i, depth }); else unknownIds().push_back (id);
        return *this;
    }
    Patch& pad (int n, const char* key, float v) { return set ("p" + std::to_string (n) + "_" + key, v); }
};

// Kit variants: 0 classic, 1 crushed, 2 metal.
inline void buildKit (Patch& k, int variant)
{
    k.set ("mode", 1);
    struct Pad { float table, pos, tune, noise, filter, cutoff, reso, decay, pitchEnv, pitchTime, drive, fm, ratio, level, choke; };
    static const Pad pads[numPads] = {
        // tbl  pos  tune noise flt cutoff  res   dec   pEnv pTime drive fm    ratio lvl  choke
        { 0, 0,    -26, 0,    0, 6000,  0.1f, 0.45f, 36, 0.06f, 0.25f, 0,    1,    1.3f, 0 },   // kick
        { 0, 0.25f, -6, 0.9f, 1, 2500,  0.2f, 0.22f, 12, 0.04f, 0.2f,  0,    1,    1.2f, 0 },   // snare
        { 0, 0,      0, 1.0f, 1, 1500,  0.5f, 0.25f, 0,  0.01f, 0.4f,  0,    1,    1.3f, 0 },   // clap
        { 3, 0.6f,  36, 0.8f, 2, 9000,  0.2f, 0.06f, 0,  0.01f, 0,     0.6f, 7.1f, 0.7f, 1 },   // closed hat
        { 3, 0.6f,  36, 0.8f, 2, 8000,  0.2f, 0.5f,  0,  0.01f, 0,     0.6f, 7.1f, 0.6f, 1 },   // open hat
        { 0, 0.2f, -17, 0.05f,0, 3000,  0.2f, 0.4f,  14, 0.1f,  0.1f,  0,    1,    1.1f, 0 },   // low tom
        { 0, 0.2f, -10, 0.05f,0, 4000,  0.2f, 0.3f,  14, 0.08f, 0.1f,  0,    1,    1.0f, 0 },   // high tom
        { 0, 0.75f,  7, 0.2f, 1, 1800,  0.7f, 0.07f, 0,  0.01f, 0.3f,  0,    1,    1.0f, 0 },   // rim
        { 0, 0.75f, 13, 0,    1, 900,   0.6f, 0.3f,  0,  0.01f, 0.2f,  0.3f, 1.48f,0.9f, 0 },   // cowbell
        { 0, 0.5f,   0, 0,    0, 9000,  0.4f, 0.25f, 48, 0.12f, 0.2f,  0,    1,    0.8f, 0 },   // zap
        { 6, 0.8f,   0, 0.2f, 8, 800,   0.8f, 0.3f,  24, 0.3f,  0.5f,  0.4f, 3.7f, 0.7f, 0 },   // glitch
        { 0, 0,    -31, 0,    0, 2000,  0.1f, 1.8f,  12, 0.05f, 0.4f,  0,    1,    1.2f, 0 },   // sub
        { 3, 0.9f,  24, 1.0f, 2, 4000,  0.1f, 1.6f,  0,  0.01f, 0,     0.8f, 5.3f, 0.5f, 0 },   // crash
        { 4, 0.3f,  -5, 0.1f, 1, 1200,  0.5f, 0.15f, 7,  0.05f, 0.2f,  0.2f, 2.5f, 1.0f, 0 },   // perc
        { 0, 0,      0, 1.0f, 1, 1000,  0.8f, 1.5f,  0,  0.01f, 0,     0,    1,    0.8f, 0 },   // riser
        { 2, 0.5f,   3, 0,    10, 1500, 0.6f, 0.2f,  -12, 0.1f, 0.2f,  0,    1,    1.1f, 0 } }; // vox blip

    for (int i = 0; i < numPads; ++i)
    {
        const Pad& d = pads[i];
        const int n = i + 1;
        const float values[] = { d.table, d.pos, d.tune, d.noise, d.filter, d.cutoff, d.reso, d.decay, d.pitchEnv, d.pitchTime, d.drive, d.fm, d.ratio, d.level, d.choke };
        static const char* keys[] = { "table", "wtPos", "tune", "noise", "filterType", "cutoff", "resonance", "decay", "pitchEnv", "pitchDecay", "drive", "fmAmount", "fmRatio", "gain", "choke" };
        for (int j = 0; j < 15; ++j) k.pad (n, keys[j], values[j]);
        k.pad (n, "attack", i == 14 ? 1.2f : 0.001f);
        k.pad (n, "sustain", 0);
        if (variant == 1) { k.pad (n, "crush", 0.45f); k.pad (n, "drive", std::min (1.0f, d.drive + 0.35f)); k.pad (n, "gain", d.level * 0.7f); }
        if (variant == 2) { k.pad (n, "table", 3); k.pad (n, "fmAmount", std::min (1.0f, d.fm + 0.3f)); k.pad (n, "fmRatio", 3.53f); k.pad (n, "decay", d.decay * 1.4f); }
    }
    k.pad (3, "sendReverb", 0.25f);
    k.pad (2, "sendReverb", 0.12f);
    k.mod (srcEnv2, "p15_cutoff", 0.5f);
    k.set ("envA", 1.4f).set ("envS", 1.0f);
}

inline const std::vector<const char*>& factoryNames()
{
    static const std::vector<const char*> n { "Init", "Hyper Saw", "Glass Lead", "Rubber 808", "Wobble Gremlin", "Vowel Talker",
        "Chaos Arp", "Metal Pluck", "Bitcrushed Keys", "Frozen Choir", "Monster Zap", "Reese Bass",
        "Kit: Basic", "Kit: Crushed", "Kit: Metal",
        "Hyper Pluck", "Candy Chords", "Glitch Princess", "Pixel Rain", "Sugar Rush", "Hardstyle Screech", "Vocal Chop Dream", "Choir Ee",
        "Acid Squelch", "Sub Floor", "Wobble Wars", "Deep Space", "Dust Memory", "Glass Cathedral", "Neon Strings", "Robot Choir",
        "Melt Bell", "Laser Rain", "Noise Riser", "Vinyl Keys", "FM Bell", "Hyperpop Bass", "Bubblegum Arp", "Broken Radio",
        "Kit: Punch", "Kit: Lo-Fi",
        "String Ensemble", "Staccato Strings", "Pizzicato", "Cello Legato", "Brass Section", "Brass Stab", "French Horn", "Flute",
        "Clarinet", "Harp", "Choir Aah", "Timpani", "Orchestra Hit", "Celesta", "Epic Hall Pad" };
    return n;
}

struct Info { const char* category; const char* description; };
inline const Info& factoryInfo (int i);
inline int factoryCount() { return (int) factoryNames().size(); }
inline const Info& factoryInfo (int i)
{
    static const std::vector<Info> info = {
        { "Synth", "A clean starting point." }, { "Lead", "Seven-voice supersaw with OTT. Macro 1 closes the filter." },
        { "Lead", "Glassy FM lead with delay and reverb." }, { "Bass", "Sine 808 with a pitch drop. Try Mono with glide." },
        { "Bass", "Tempo-synced wobble through distortion." }, { "Synth", "Formant filter that talks." },
        { "FX", "Random note jumps from a chaos LFO." }, { "Pluck", "Short metallic pluck." },
        { "Keys", "Crunchy keys with chorus." }, { "Pad", "Slow, wide vowel pad." },
        { "FX", "Falling zap with a pitched feedback tail." }, { "Bass", "Detuned reese. Macro 1 opens it, Macro 2 widens it." },
        { "Drums", "Plain 16-pad kit." }, { "Drums", "The same kit, bitcrushed." }, { "Drums", "Metallic FM kit." },
        { "Pluck", "Bright pluck with a ping-pong echo." }, { "Keys", "Wide, sweet chords with a three-voice chorus and phaser." },
        { "Hyperpop", "Glitchy shredded lead with fuzz. Turn Scatter up for chaos." }, { "Arp", "Chaotic pitch jumps with a ping-pong delay." },
        { "Lead", "Huge detuned lead through OTT. Macro 1 opens the filter." }, { "Lead", "Folded, screaming filter lead for hard drops." },
        { "Vocal", "Vowel chops that move on their own." }, { "Vocal", "Soft choir on an Ee vowel filter." },
        { "Bass", "Mono acid line. Play slides and watch the filter." }, { "Bass", "Clean sub with the compressor holding it steady." },
        { "Bass", "Fast wobble through a tube distortion." }, { "Atmosphere", "Huge dark space with a long pre-delayed reverb." },
        { "Atmosphere", "Soft crackle and a slow flanger." }, { "Pad", "Slow glassy pad with soft OTT and a big hall." },
        { "Pad", "Phasing strings." }, { "Vocal", "Robot Throat following your notes, with a four-voice chorus." },
        { "FX", "A bell that melts away. Try fast rhythms." }, { "FX", "Falling lasers with ping-pong echoes." },
        { "FX", "Rising filtered noise. Hold it for a build." }, { "Keys", "Dusty organ with vinyl crackle." },
        { "Pluck", "Glassy FM bell." }, { "Hyperpop", "Fuzzy, compressed bass that cuts through." },
        { "Arp", "Short bubbly notes with a phaser and synced echoes." }, { "FX", "A radio that loses its signal." },
        { "Drums", "Tight kit with OTT, compression and a touch of room." }, { "Drums", "Dusty crushed kit with vinyl crackle." },
        { "Orchestral", "Warm, wide string section with gentle vibrato. Just hold chords." },
        { "Orchestral", "Short, bouncy strings for rhythms." }, { "Orchestral", "Plucked strings with a quick decay." },
        { "Orchestral", "Solo cello. It switches to legato so lines glide between notes." },
        { "Orchestral", "Full brass section that opens up as you play." }, { "Orchestral", "Short, punchy brass hit." },
        { "Orchestral", "Round, mellow horn." }, { "Orchestral", "Breathy flute with a little vibrato." },
        { "Orchestral", "Hollow reed tone." }, { "Orchestral", "Plucked harp with a soft hall." },
        { "Orchestral", "Choir on an Ah vowel." }, { "Orchestral", "Tuned drum with a quick pitch drop." },
        { "Orchestral", "Layered stab for big moments." }, { "Orchestral", "Bell-like celesta." },
        { "Orchestral", "Huge slow strings in a long hall. Perfect for trailers." } };
    return info[(size_t) std::clamp (i, 0, (int) info.size() - 1)];
}

inline Patch factoryPatch (int which)
{
    Patch k;
    switch (which)
    {
        case 1: k.set ("wtPos", 0.5f).set ("unison", 7).set ("detune", 0.45f).set ("cutoff", 14000).set ("release", 0.4f)
                 .set ("ottOn", 1).set ("revOn", 1).mod (srcMacro1, "cutoff", -0.5f); break;
        case 2: k.set ("wtPos", 0).set ("fmAmount", 0.25f).set ("fmRatio", 3.5f).set ("decay", 0.6f).set ("sustain", 0.4f)
                 .set ("delOn", 1).set ("revOn", 1).mod (srcLfo1, "fmAmount", 0.12f); break;
        case 3: k.set ("wtPos", 0).set ("tune", -24).set ("pitchEnv", 24).set ("pitchDecay", 0.08f).set ("drive", 0.45f)
                 .set ("decay", 2.0f).set ("sustain", 0.2f).set ("release", 0.3f); break;
        case 4: k.set ("wtPos", 0.5f).set ("tune", -12).set ("unison", 3).set ("filterType", 3).set ("cutoff", 900).set ("resonance", 0.6f)
                 .set ("distOn", 1).set ("lfo1Sync", 5).mod (srcLfo1, "cutoff", 0.25f).mod (srcLfo1, "wtPos", 0.3f); break;
        case 5: k.set ("table", 2).set ("filterType", 10).set ("cutoff", 1500).set ("resonance", 0.5f).set ("lfo2Sync", 4)
                 .mod (srcLfo2, "wtPos", 0.5f).mod (srcLfo2, "cutoff", 0.15f); break;
        case 6: k.set ("table", 1).set ("lfo4Mode", 2).set ("lfo4Sync", 7).set ("lfo4Seed", 42).mod (srcLfo4, "tune", 1.0f / 6.0f)
                 .set ("decay", 0.15f).set ("sustain", 0.3f).set ("delOn", 1); break;
        case 7: k.set ("table", 3).set ("wtPos", 0.3f).set ("decay", 0.25f).set ("sustain", 0).set ("filterType", 3).set ("cutoff", 700)
                 .set ("envD", 0.18f).mod (srcEnv2, "cutoff", 0.45f).set ("revOn", 1); break;
        case 8: k.set ("table", 5).set ("wtPos", 0.7f).set ("crush", 0.5f).set ("chorOn", 1).set ("decay", 0.8f).set ("sustain", 0.5f); break;
        case 9: k.set ("table", 2).set ("wtPos", 0.2f).set ("unison", 5).set ("detune", 0.3f).set ("attack", 0.8f).set ("release", 2.5f)
                 .set ("revOn", 1).set ("revSize", 0.9f).set ("revMix", 0.5f).set ("chorOn", 1).mod (srcLfo3, "wtPos", 0.3f).set ("lfo3Sync", 1); break;
        case 10: k.set ("table", 6).set ("wtPos", 0.5f).set ("pitchEnv", 36).set ("pitchDecay", 0.2f).set ("warpType", 2).set ("warp", 0.4f)
                  .set ("monOn", 1).set ("monShift", 12).mod (srcRandom, "warp", 0.4f); break;
        case 11: k.set ("wtPos", 0.5f).set ("tune", -24).set ("unison", 4).set ("detune", 0.35f).set ("filterType", 3).set ("cutoff", 900)
                  .set ("drive", 0.3f).set ("ottOn", 1).mod (srcMacro1, "cutoff", 0.4f).mod (srcMacro2, "detune", 0.6f); break;
        case 12: buildKit (k, 0); break;
        case 15: k.set ("table", 1).set ("wtPos", 0.4f).set ("unison", 3).set ("detune", 0.3f).set ("decay", 0.3f).set ("sustain", 0).set ("release", 0.2f)
                  .set ("filterType", fLow24).set ("cutoff", 5000).set ("delOn", 1).set ("delPing", 1).set ("delFeed", 0.45f).set ("revOn", 1).set ("chorOn", 1); break;
        case 16: k.set ("table", 0).set ("wtPos", 0.35f).set ("unison", 5).set ("detune", 0.25f).set ("attack", 0.01f).set ("release", 0.5f).set ("cutoff", 9000)
                  .set ("chorOn", 1).set ("chorVoices", 3).set ("phsOn", 1).set ("phsMix", 0.35f).set ("revOn", 1); break;
        case 17: k.set ("table", 6).set ("wtPos", 0.6f).set ("crush", 0.3f).set ("shredOn", 1).set ("shredScatter", 0.7f).set ("shredMix", 0.6f)
                  .set ("distOn", 1).set ("distType", 5).set ("distDrive", 0.5f).mod (srcLfo1, "wtPos", 0.4f); break;
        case 18: k.set ("table", 4).set ("decay", 0.2f).set ("sustain", 0).set ("lfo4Mode", 2).set ("lfo4Sync", 6).set ("lfo4Seed", 7).mod (srcLfo4, "tune", 1.0f / 6.0f)
                  .set ("delOn", 1).set ("delPing", 1).set ("delFeed", 0.55f).set ("revOn", 1).set ("revWidth", 1); break;
        case 19: k.set ("table", 0).set ("wtPos", 0.5f).set ("unison", 7).set ("detune", 0.55f).set ("cutoff", 12000).set ("attack", 0.005f).set ("release", 0.3f)
                  .set ("ottOn", 1).set ("ottDepth", 0.6f).set ("eqOn", 1).set ("eqHigh", 4).set ("eqHpf", 150).mod (srcMacro1, "cutoff", -0.5f); break;
        case 20: k.set ("table", 3).set ("wtPos", 0.4f).set ("unison", 5).set ("detune", 0.4f).set ("warpType", 2).set ("warp", 0.3f)
                  .set ("distOn", 1).set ("distType", 2).set ("distDrive", 0.8f).set ("fltOn", 1).set ("fltType", fScream).set ("fltCutoff", 1800).set ("fltReso", 0.6f)
                  .mod (srcLfo1, "fltCutoff", 0.3f).set ("lfo1Sync", 6); break;
        case 21: k.set ("table", 2).set ("filterType", fFormant).set ("cutoff", 1400).set ("resonance", 0.55f).set ("attack", 0.02f).set ("lfo2Sync", 3)
                  .mod (srcLfo2, "cutoff", 0.3f).mod (srcLfo2, "wtPos", 0.4f).set ("chorOn", 1).set ("chorVoices", 4).set ("revOn", 1); break;
        case 22: k.set ("table", 2).set ("wtPos", 0.3f).set ("unison", 5).set ("detune", 0.3f).set ("filterType", fFormantEe).set ("cutoff", 1500).set ("attack", 0.5f).set ("release", 1.5f)
                  .set ("revOn", 1).set ("revSize", 0.8f); break;
        case 23: k.set ("table", 0).set ("wtPos", 0).set ("tune", -12).set ("filterType", fAcid).set ("cutoff", 400).set ("resonance", 0.8f).set ("decay", 0.25f).set ("sustain", 0.3f)
                  .set ("envD", 0.2f).set ("voiceMode", 1).set ("glide", 0.08f).mod (srcEnv2, "cutoff", 0.6f).set ("distOn", 1).set ("distDrive", 0.25f); break;
        case 24: k.set ("wtPos", 0).set ("tune", -24).set ("filterType", fLow24).set ("cutoff", 800).set ("sustain", 1).set ("release", 0.15f)
                  .set ("compOn", 1).set ("compThresh", -24).set ("compRatio", 6).set ("eqOn", 1).set ("eqLow", 4).set ("eqHpf", 30); break;
        case 25: k.set ("wtPos", 0.5f).set ("tune", -12).set ("unison", 3).set ("filterType", fLow24).set ("cutoff", 700).set ("resonance", 0.65f).set ("lfo1Sync", 7)
                  .mod (srcLfo1, "cutoff", 0.4f).set ("distOn", 1).set ("distType", 3).set ("distDrive", 0.5f).set ("compOn", 1); break;
        case 26: k.set ("table", 0).set ("wtPos", 0.3f).set ("unison", 5).set ("detune", 0.35f).set ("attack", 1.2f).set ("release", 3.0f).set ("filterType", fLow24).set ("cutoff", 2500)
                  .set ("revOn", 1).set ("revSize", 0.95f).set ("revPre", 60).set ("revMix", 0.55f).set ("delOn", 1).set ("delFeed", 0.6f).set ("delMix", 0.3f)
                  .set ("chorOn", 1).mod (srcLfo3, "cutoff", 0.2f).set ("lfo3Sync", 1); break;
        case 27: k.set ("table", 2).set ("wtPos", 0.2f).set ("noise", 0.25f).set ("noiseType", 2).set ("filterType", fLow12).set ("cutoff", 1800).set ("attack", 0.4f).set ("release", 2.0f)
                  .set ("flgOn", 1).set ("flgRate", 0.12f).set ("flgMix", 0.45f).set ("revOn", 1).set ("revHigh", 6000); break;
        case 28: k.set ("table", 0).set ("wtPos", 0.2f).set ("unison", 5).set ("detune", 0.3f).set ("attack", 0.8f).set ("release", 2.5f)
                  .set ("ottOn", 1).set ("ottType", 1).set ("ottDepth", 0.4f).set ("revOn", 1).set ("revSize", 0.9f).set ("revMix", 0.5f).mod (srcLfo3, "wtPos", 0.3f).set ("lfo3Sync", 1); break;
        case 29: k.set ("table", 1).set ("wtPos", 0.3f).set ("unison", 5).set ("detune", 0.4f).set ("attack", 0.5f).set ("release", 1.2f).set ("cutoff", 6000)
                  .set ("phsOn", 1).set ("phsStages", 8).set ("phsFeed", 0.5f).set ("chorOn", 1).set ("revOn", 1); break;
        case 30: k.set ("table", 0).set ("wtPos", 0.5f).set ("attack", 0.05f).set ("release", 0.6f).set ("robotOn", 1).set ("robotKey", 1).set ("robotMix", 0.7f)
                  .set ("chorOn", 1).set ("chorVoices", 4).set ("revOn", 1); break;
        case 31: k.set ("table", 3).set ("fmAmount", 0.3f).set ("fmRatio", 3.5f).set ("decay", 1.2f).set ("sustain", 0).set ("release", 0.8f)
                  .set ("meltOn", 1).set ("meltTime", 1.5f).set ("meltDir", -1).set ("meltRecover", 0.3f).set ("revOn", 1); break;
        case 32: k.set ("table", 0).set ("pitchEnv", 48).set ("pitchDecay", 0.25f).set ("decay", 0.25f).set ("sustain", 0).set ("delOn", 1).set ("delPing", 1).set ("delFeed", 0.6f)
                  .set ("delMix", 0.45f).set ("revOn", 1); break;
        case 33: k.set ("wtPos", 0).set ("noise", 1).set ("aOn", 0).set ("noiseType", 0).set ("attack", 2.5f).set ("release", 1.0f).set ("sustain", 1)
                  .set ("fltOn", 1).set ("fltType", fBand24).set ("fltCutoff", 400).set ("fltReso", 0.7f).set ("lfo1Rate", 0.3f).set ("lfo1Sync", 0)
                  .mod (srcLfo1, "fltCutoff", 0.9f).set ("revOn", 1); break;
        case 34: k.set ("table", 5).set ("wtPos", 0.5f).set ("noise", 0.1f).set ("noiseType", 2).set ("filterType", fLow12).set ("cutoff", 3000)
                  .set ("decay", 0.8f).set ("sustain", 0.5f).set ("chorOn", 1).set ("revOn", 1).set ("eqOn", 1).set ("eqHpf", 90); break;
        case 35: k.set ("wtPos", 0).set ("fmAmount", 0.4f).set ("fmRatio", 3.5f).set ("decay", 0.8f).set ("sustain", 0).set ("release", 0.6f).set ("revOn", 1).set ("revSize", 0.7f); break;
        case 36: k.set ("table", 0).set ("wtPos", 0.5f).set ("tune", -12).set ("unison", 3).set ("detune", 0.3f).set ("filterType", fLow24).set ("cutoff", 1500)
                  .set ("distOn", 1).set ("distType", 5).set ("distDrive", 0.6f).set ("ottOn", 1).set ("ottDepth", 0.4f).set ("compOn", 1).set ("compThresh", -20); break;
        case 37: k.set ("table", 0).set ("wtPos", 0.3f).set ("decay", 0.15f).set ("sustain", 0).set ("cutoff", 8000)
                  .set ("phsOn", 1).set ("phsMix", 0.4f).set ("delOn", 1).set ("delTime", 1).set ("delMix", 0.35f).set ("revOn", 1); break;
        case 38: k.set ("table", 4).set ("noise", 0.5f).set ("noiseType", 3).set ("crush", 0.2f).set ("sustain", 1).set ("fltOn", 1).set ("fltType", fBand).set ("fltCutoff", 1800)
                  .set ("fltReso", 0.5f).set ("crushOn", 1).set ("crushBits", 6).set ("crushJitter", 0.5f).mod (srcLfo2, "fltCutoff", 0.6f).set ("lfo2Rate", 6).set ("lfo2Sync", 0); break;
        case 39: buildKit (k, 0); k.set ("ottOn", 1).set ("ottDepth", 0.3f).set ("compOn", 1).set ("compThresh", -14).set ("compRatio", 3).set ("revOn", 1).set ("revMix", 0.12f); break;
        case 41: k.set ("table", 0).set ("wtPos", 0.75f).set ("unison", 7).set ("detune", 0.22f).set ("attack", 0.35f).set ("sustain", 1).set ("release", 1.2f)
                  .set ("filterType", fLow12).set ("cutoff", 5500).set ("chorOn", 1).set ("chorVoices", 3).set ("chorMix", 0.3f).set ("revOn", 1).set ("revSize", 0.75f).set ("revMix", 0.3f)
                  .set ("lfo1Sync", 0).set ("lfo1Rate", 5.2f).mod (srcLfo1, "tune", 0.004f); break;
        case 42: k.set ("table", 0).set ("wtPos", 0.75f).set ("unison", 5).set ("detune", 0.2f).set ("attack", 0.005f).set ("decay", 0.18f).set ("sustain", 0).set ("release", 0.15f)
                  .set ("filterType", fLow12).set ("cutoff", 6000).set ("revOn", 1).set ("revSize", 0.6f).set ("revMix", 0.25f); break;
        case 43: k.set ("table", 0).set ("wtPos", 0.3f).set ("unison", 2).set ("detune", 0.1f).set ("attack", 0.001f).set ("decay", 0.22f).set ("sustain", 0).set ("release", 0.12f)
                  .set ("filterType", fLow24).set ("cutoff", 3500).set ("revOn", 1).set ("revSize", 0.55f).set ("revMix", 0.2f); break;
        case 44: k.set ("table", 0).set ("wtPos", 0.7f).set ("tune", -12).set ("unison", 3).set ("detune", 0.12f).set ("attack", 0.2f).set ("sustain", 1).set ("release", 0.5f)
                  .set ("filterType", fLow24).set ("cutoff", 2500).set ("voiceMode", 2).set ("glide", 0.06f).set ("revOn", 1).set ("revSize", 0.65f).set ("revMix", 0.25f)
                  .set ("lfo1Sync", 0).set ("lfo1Rate", 5.0f).mod (srcLfo1, "tune", 0.004f); break;
        case 45: k.set ("table", 0).set ("wtPos", 0.8f).set ("unison", 5).set ("detune", 0.15f).set ("attack", 0.07f).set ("decay", 0.3f).set ("sustain", 0.8f).set ("release", 0.25f)
                  .set ("filterType", fLow24).set ("cutoff", 1500).set ("resonance", 0.15f).set ("envA", 0.12f).set ("envD", 0.3f).set ("envS", 0.6f).mod (srcEnv2, "cutoff", 0.5f)
                  .set ("revOn", 1).set ("revSize", 0.7f).set ("revMix", 0.2f).set ("eqOn", 1).set ("eqMid", 2); break;
        case 46: k.set ("table", 0).set ("wtPos", 0.8f).set ("unison", 5).set ("detune", 0.18f).set ("attack", 0.005f).set ("decay", 0.3f).set ("sustain", 0.1f).set ("release", 0.2f)
                  .set ("filterType", fLow24).set ("cutoff", 2500).set ("envA", 0.02f).set ("envD", 0.25f).set ("envS", 0.3f).mod (srcEnv2, "cutoff", 0.45f)
                  .set ("ottOn", 1).set ("ottDepth", 0.3f).set ("revOn", 1).set ("revSize", 0.7f).set ("revMix", 0.2f); break;
        case 47: k.set ("table", 0).set ("wtPos", 0.4f).set ("unison", 3).set ("detune", 0.1f).set ("attack", 0.12f).set ("sustain", 1).set ("release", 0.4f)
                  .set ("filterType", fLow24).set ("cutoff", 1200).set ("resonance", 0.1f).set ("revOn", 1).set ("revSize", 0.7f).set ("revMix", 0.25f); break;
        case 48: k.set ("table", 0).set ("wtPos", 0).set ("noise", 0.08f).set ("attack", 0.08f).set ("sustain", 1).set ("release", 0.25f)
                  .set ("filterType", fLow12).set ("cutoff", 5000).set ("revOn", 1).set ("revSize", 0.6f).set ("revMix", 0.2f)
                  .set ("lfo1Sync", 0).set ("lfo1Rate", 5.0f).mod (srcLfo1, "tune", 0.005f); break;
        case 49: k.set ("table", 1).set ("wtPos", 0.5f).set ("attack", 0.04f).set ("sustain", 1).set ("release", 0.2f).set ("filterType", fLow12).set ("cutoff", 2200)
                  .set ("revOn", 1).set ("revSize", 0.55f).set ("revMix", 0.2f); break;
        case 50: k.set ("table", 0).set ("wtPos", 0.2f).set ("attack", 0.001f).set ("decay", 1.2f).set ("sustain", 0).set ("release", 0.5f).set ("cutoff", 6000)
                  .set ("fmAmount", 0.08f).set ("fmRatio", 2.0f).set ("revOn", 1).set ("revSize", 0.8f).set ("revMix", 0.3f); break;
        case 51: k.set ("table", 2).set ("wtPos", 0.3f).set ("unison", 5).set ("detune", 0.2f).set ("attack", 0.6f).set ("sustain", 1).set ("release", 1.5f)
                  .set ("filterType", fFormant).set ("cutoff", 1300).set ("resonance", 0.4f).set ("chorOn", 1).set ("chorMix", 0.25f).set ("revOn", 1).set ("revSize", 0.8f).set ("revMix", 0.35f); break;
        case 52: k.set ("table", 0).set ("wtPos", 0).set ("tune", -24).set ("pitchEnv", 12).set ("pitchDecay", 0.06f).set ("attack", 0.001f).set ("decay", 0.9f).set ("sustain", 0)
                  .set ("noise", 0.1f).set ("cutoff", 1200).set ("filterType", fLow12).set ("revOn", 1).set ("revSize", 0.75f).set ("revMix", 0.3f); break;
        case 53: k.set ("table", 3).set ("wtPos", 0.5f).set ("unison", 5).set ("detune", 0.3f).set ("attack", 0.003f).set ("decay", 0.4f).set ("sustain", 0).set ("release", 0.3f)
                  .set ("cutoff", 5000).set ("bOn", 1).set ("bTable", 0).set ("bPos", 0.8f).set ("bTune", -12).set ("bUnison", 5).set ("bDetune", 0.2f)
                  .set ("distOn", 1).set ("distDrive", 0.2f).set ("revOn", 1).set ("revSize", 0.7f).set ("revMix", 0.35f); break;
        case 54: k.set ("table", 0).set ("wtPos", 0).set ("fmAmount", 0.3f).set ("fmRatio", 4.0f).set ("attack", 0.001f).set ("decay", 0.9f).set ("sustain", 0).set ("release", 0.4f)
                  .set ("revOn", 1).set ("revSize", 0.7f).set ("revMix", 0.3f); break;
        case 55: k.set ("table", 0).set ("wtPos", 0.6f).set ("unison", 7).set ("detune", 0.3f).set ("attack", 1.2f).set ("sustain", 1).set ("release", 3.0f).set ("cutoff", 4000)
                  .set ("filterType", fLow12).set ("revOn", 1).set ("revSize", 0.95f).set ("revPre", 40).set ("revMix", 0.5f).set ("ottOn", 1).set ("ottType", 1).set ("ottDepth", 0.3f)
                  .set ("chorOn", 1).set ("chorMix", 0.25f); break;
        case 40: buildKit (k, 1); k.set ("eqOn", 1).set ("eqHpf", 40).set ("eqHigh", -4).set ("crushOn", 0).set ("compOn", 1); break;
        case 13: buildKit (k, 1); break;
        case 14: buildKit (k, 2); break;
        default: break;
    }
    return k;
}
} // namespace gremlin
