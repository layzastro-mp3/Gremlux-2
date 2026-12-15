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
    Patch& set (const std::string& id, float v) { const int i = indexOfParam (id); if (i >= 0) values[i] = v; return *this; }
    Patch& mod (int source, const std::string& id, float depth)
    {
        const int i = indexOfParam (id);
        if (i >= 0) bank.mods.push_back ({ source, i, depth });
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
        "Kit: Basic", "Kit: Crushed", "Kit: Metal" };
    return n;
}

struct Info { const char* category; const char* description; };
inline const Info& factoryInfo (int i)
{
    static const Info info[] = {
        { "Synth", "A clean starting point." }, { "Lead", "Seven-voice supersaw with OTT. Macro 1 closes the filter." },
        { "Lead", "Glassy FM lead with delay and reverb." }, { "Bass", "Sine 808 with a pitch drop. Try Mono with glide." },
        { "Bass", "Tempo-synced wobble through distortion." }, { "Synth", "Formant filter that talks." },
        { "FX", "Random note jumps from a chaos LFO." }, { "Pluck", "Short metallic pluck." },
        { "Keys", "Crunchy keys with chorus." }, { "Pad", "Slow, wide vowel pad." },
        { "FX", "Falling zap with a pitched feedback tail." }, { "Bass", "Detuned reese. Macro 1 opens it, Macro 2 widens it." },
        { "Drums", "Plain 16-pad kit." }, { "Drums", "The same kit, bitcrushed." }, { "Drums", "Metallic FM kit." } };
    return info[std::clamp (i, 0, 14)];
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
        case 13: buildKit (k, 1); break;
        case 14: buildKit (k, 2); break;
        default: break;
    }
    return k;
}
} // namespace gremlin
