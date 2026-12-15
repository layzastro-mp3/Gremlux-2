// Parameters, modulation, voices and drum pads. Plain C++17, no JUCE.
#pragma once
#include <string>
#include "Tables.h"
#include "Effects.h"

namespace gremlin
{
// One sound: the synth patch, and each of the 16 pads, has all of these.
enum Sound { sTable, sPos, sWarpType, sWarp, sTune, sUnison, sDetune, sFm, sRatio, sNoise,
             sFilter, sCutoff, sReso, sAttack, sDecay, sSustain, sRelease, sPitchEnv, sPitchDecay,
             sDrive, sCrush, sLevel, sPan, sSendDelay, sSendReverb, sChoke,
             sAOn, sAMode, sFine, sBlend, sPhase, sRand, sALevel, sAPan, sGrain, sDensity, sSpray, sSample, sLoop,
             sBOn, sBMode, sBTable, sBPos, sBWarpType, sBWarp, sBTune, sBFine, sBUnison, sBDetune, sBBlend, sBPhase, sBRand,
             sBLevel, sBPan, sBGrain, sBDensity, sBSpray, sBSample, sBLoop, sFmSource, sNoiseType, sNoiseSample,
             sAOct, sASemi, sBOct, sBSemi, sF1A, sF1B, sF1N, sF2Type, sF2Cutoff, sF2Reso, sF2A, sF2B, sF2N, sSeries, sKey1, sKey2, numSound };

constexpr int numSampleSlots = 8;

// Which parameters drive oscillator A and oscillator B.
struct OscKeys { int on, mode, table, pos, warpType, warp, tune, fine, unison, detune, blend, phase, rand, level, pan, grain, density, spray, sample, loop, oct, semi; };
inline const OscKeys& oscKeys (int osc)
{
    static const OscKeys k[2] = {
        { sAOn, sAMode, sTable, sPos, sWarpType, sWarp, sTune, sFine, sUnison, sDetune, sBlend, sPhase, sRand, sALevel, sAPan, sGrain, sDensity, sSpray, sSample, sLoop, sAOct, sASemi },
        { sBOn, sBMode, sBTable, sBPos, sBWarpType, sBWarp, sBTune, sBFine, sBUnison, sBDetune, sBBlend, sBPhase, sBRand, sBLevel, sBPan, sBGrain, sBDensity, sBSpray, sBSample, sBLoop, sBOct, sBSemi } };
    return k[osc];
}

inline const std::array<Def, numSound>& soundDefs()
{
    static const std::array<Def, numSound> d {{
        { "table", "Table", 0, numTables - 1, 0, 0, 1 },  { "wtPos", "Wave", 0, 1, 0.5f, 0, 0 },
        { "warpType", "Warp Mode", 0, 5, 0, 0, 1 },       { "warp", "Warp", 0, 1, 0, 0, 0 },
        { "tune", "Coarse", -36, 36, 0, 0, 0 },             { "unison", "Unison", 1, 7, 1, 0, 1 },
        { "detune", "Detune", 0, 1, 0.2f, 0, 0 },         { "fmAmount", "FM", 0, 1, 0, 0, 0 },
        { "fmRatio", "FM Ratio", 0.25f, 12, 2, 3, 0 },    { "noise", "Noise", 0, 1, 0, 0, 0 },
        { "filterType", "Filter", 0, 14, 0, 0, 1 },       { "cutoff", "Cutoff", 20, 20000, 12000, 1000, 0 },
        { "resonance", "Reso", 0, 1, 0.15f, 0, 0 },       { "attack", "Attack", 0.001f, 5, 0.005f, 0.2f, 0 },
        { "decay", "Decay", 0.005f, 5, 0.2f, 0.3f, 0 },   { "sustain", "Sustain", 0, 1, 0.8f, 0, 0 },
        { "release", "Release", 0.005f, 8, 0.2f, 0.4f, 0 }, { "pitchEnv", "Pitch Env", -48, 48, 0, 0, 0 },
        { "pitchDecay", "Pitch Time", 0.005f, 2, 0.05f, 0.1f, 0 }, { "drive", "Drive", 0, 1, 0, 0, 0 },
        { "crush", "Crush", 0, 1, 0, 0, 0 },              { "gain", "Level", 0, 1.5f, 0.8f, 0, 0 },
        { "pan", "Pan", -1, 1, 0, 0, 0 },                 { "sendDelay", "Delay Send", 0, 1, 0, 0, 0 },
        { "sendReverb", "Verb Send", 0, 1, 0, 0, 0 },     { "choke", "Choke", 0, 4, 0, 0, 1 },
        { "aOn", "Osc A", 0, 1, 1, 0, 2 },                { "aMode", "Mode A", 0, 2, 0, 0, 1 },
        { "fine", "Fine", -100, 100, 0, 0, 0 },           { "blend", "Blend", 0, 1, 1, 0, 0 },
        { "phase", "Phase", 0, 1, 0, 0, 0 },              { "rand", "Rand", 0, 1, 0, 0, 0 },
        { "aLevel", "Level", 0, 1, 1, 0, 0 },             { "aPan", "Pan", -1, 1, 0, 0, 0 },
        { "grain", "Size", 0, 1, 0.3f, 0, 0 },            { "density", "Density", 0, 1, 0.4f, 0, 0 },
        { "spray", "Spray", 0, 1, 0.1f, 0, 0 },           { "aSample", "Sample A", 0, numSampleSlots - 1, 0, 0, 1 },
        { "loop", "Loop", 0, 1, 1, 0, 2 },
        { "bOn", "Osc B", 0, 1, 0, 0, 2 },                { "bMode", "Mode B", 0, 2, 0, 0, 1 },
        { "bTable", "Table B", 0, numTables - 1, 0, 0, 1 }, { "bPos", "Wave B", 0, 1, 0.5f, 0, 0 },
        { "bWarpType", "Warp Mode B", 0, 5, 0, 0, 1 },    { "bWarp", "Warp B", 0, 1, 0, 0, 0 },
        { "bTune", "Coarse B", -36, 36, 0, 0, 0 },          { "bFine", "Fine B", -100, 100, 0, 0, 0 },
        { "bUnison", "Unison B", 1, 7, 1, 0, 1 },         { "bDetune", "Detune B", 0, 1, 0.2f, 0, 0 },
        { "bBlend", "Blend B", 0, 1, 1, 0, 0 },           { "bPhase", "Phase B", 0, 1, 0, 0, 0 },
        { "bRand", "Rand B", 0, 1, 0, 0, 0 },             { "bLevel", "Level B", 0, 1, 1, 0, 0 },
        { "bPan", "Pan B", -1, 1, 0, 0, 0 },              { "bGrain", "Size B", 0, 1, 0.3f, 0, 0 },
        { "bDensity", "Density B", 0, 1, 0.4f, 0, 0 },    { "bSpray", "Spray B", 0, 1, 0.1f, 0, 0 },
        { "bSample", "Sample B", 0, numSampleSlots - 1, 1, 0, 1 }, { "bLoop", "Loop B", 0, 1, 1, 0, 2 },
        { "fmSource", "FM From", 0, 1, 0, 0, 1 },         { "noiseType", "Noise Type", 0, 4, 0, 0, 1 },
        { "noiseSample", "Noise Sample", 0, numSampleSlots - 1, 2, 0, 1 },
        { "aOct", "Oct", -4, 4, 0, 0, 1 },                { "aSemi", "Semi", -12, 12, 0, 0, 1 },
        { "bOct", "Oct B", -4, 4, 0, 0, 1 },              { "bSemi", "Semi B", -12, 12, 0, 0, 1 },
        { "f1A", "Filter 1 A", 0, 1, 1, 0, 2 },           { "f1B", "Filter 1 B", 0, 1, 1, 0, 2 },
        { "f1N", "Filter 1 Noise", 0, 1, 1, 0, 2 },       { "filter2Type", "Filter 2", 0, 14, 2, 0, 1 },
        { "cutoff2", "Cutoff 2", 20, 20000, 500, 1000, 0 }, { "resonance2", "Reso 2", 0, 1, 0.15f, 0, 0 },
        { "f2A", "Filter 2 A", 0, 1, 0, 0, 2 },           { "f2B", "Filter 2 B", 0, 1, 0, 0, 2 },
        { "f2N", "Filter 2 Noise", 0, 1, 0, 0, 2 },       { "series", "Series", 0, 1, 0, 0, 2 },
        { "keytrack", "Key Track", 0, 1, 0, 0, 0 },       { "keytrack2", "Key Track 2", 0, 1, 0, 0, 0 } }};
    return d;
}

enum Global { gMode, gCharacter, gMaster, gMacro1, gMacro2, gMacro3, gMacro4,
              gEnvA, gEnvD, gEnvS, gEnvR,
              gLfo1Rate, gLfo2Rate, gLfo3Rate, gLfo4Rate, gLfo1Sync, gLfo2Sync, gLfo3Sync, gLfo4Sync,
              gLfo1Trig, gLfo2Trig, gLfo3Trig, gLfo4Trig,
              gLfo1Mode, gLfo2Mode, gLfo3Mode, gLfo4Mode, gLfo1Smooth, gLfo2Smooth, gLfo3Smooth, gLfo4Smooth,
              gLfo1Seed, gLfo2Seed, gLfo3Seed, gLfo4Seed, gVoiceMode, gGlide, gKey, gScale, numGlobal };

inline const std::array<Def, numGlobal>& globalDefs()
{
    static const std::array<Def, numGlobal> d {{
        { "mode", "Mode", 0, 2, 0, 0, 1 },              { "character", "Character", 0, 1, 0, 0, 0 },
        { "master", "Master", 0, 1.5f, 1, 0, 0 },
        { "macro1", "Macro 1", 0, 1, 0, 0, 0 },         { "macro2", "Macro 2", 0, 1, 0, 0, 0 },
        { "macro3", "Macro 3", 0, 1, 0, 0, 0 },         { "macro4", "Macro 4", 0, 1, 0, 0, 0 },
        { "envA", "Env 2 A", 0.001f, 5, 0.01f, 0.2f, 0 }, { "envD", "Env 2 D", 0.005f, 5, 0.3f, 0.3f, 0 },
        { "envS", "Env 2 S", 0, 1, 0, 0, 0 },           { "envR", "Env 2 R", 0.005f, 8, 0.2f, 0.4f, 0 },
        { "lfo1Rate", "Rate", 0.02f, 30, 2, 2, 0 },     { "lfo2Rate", "Rate", 0.02f, 30, 2, 2, 0 },
        { "lfo3Rate", "Rate", 0.02f, 30, 2, 2, 0 },     { "lfo4Rate", "Rate", 0.02f, 30, 2, 2, 0 },
        { "lfo1Sync", "LFO 1 Sync", 0, 9, 4, 0, 1 },    { "lfo2Sync", "LFO 2 Sync", 0, 9, 5, 0, 1 },
        { "lfo3Sync", "LFO 3 Sync", 0, 9, 3, 0, 1 },    { "lfo4Sync", "LFO 4 Sync", 0, 9, 2, 0, 1 },
        { "lfo1Trig", "Retrigger", 0, 1, 1, 0, 2 },     { "lfo2Trig", "Retrigger", 0, 1, 1, 0, 2 },
        { "lfo3Trig", "Retrigger", 0, 1, 1, 0, 2 },     { "lfo4Trig", "Retrigger", 0, 1, 1, 0, 2 },
        { "lfo1Mode", "LFO 1 Mode", 0, 2, 0, 0, 1 },
        { "lfo2Mode", "LFO 2 Mode", 0, 2, 0, 0, 1 },
        { "lfo3Mode", "LFO 3 Mode", 0, 2, 0, 0, 1 },
        { "lfo4Mode", "LFO 4 Mode", 0, 2, 0, 0, 1 },
        { "lfo1Smooth", "LFO 1 Smooth", 0, 1, 0.1f, 0, 0 },
        { "lfo2Smooth", "LFO 2 Smooth", 0, 1, 0.1f, 0, 0 },
        { "lfo3Smooth", "LFO 3 Smooth", 0, 1, 0.1f, 0, 0 },
        { "lfo4Smooth", "LFO 4 Smooth", 0, 1, 0.1f, 0, 0 },
        { "lfo1Seed", "LFO 1 Seed", 0, 9999, 1, 0, 1 },
        { "lfo2Seed", "LFO 2 Seed", 0, 9999, 2, 0, 1 },
        { "lfo3Seed", "LFO 3 Seed", 0, 9999, 3, 0, 1 },
        { "lfo4Seed", "LFO 4 Seed", 0, 9999, 4, 0, 1 },
        { "voiceMode", "Voices", 0, 2, 0, 0, 1 },  { "glide", "Glide", 0, 1, 0.08f, 0.15f, 0 },
        { "key", "Key", 0, 11, 0, 0, 1 },          { "scale", "Scale", 0, 11, 0, 0, 1 } }};
    return d;
}

// Flat layout: synth sound, 16 pad sounds, effects, globals.
constexpr int numPads = 16, fxStart = numSound * (numPads + 1), globalStart = fxStart + numFxAll, numParams = globalStart + numGlobal;
constexpr int firstPadNote = 36, firstTriggerNote = 24;
constexpr int soundStart (int sound) { return sound * numSound; }        // 0 = synth, 1..16 = pads

inline const Def& defOf (int index)
{
    if (index < fxStart)     return soundDefs()[(size_t) (index % numSound)];
    if (index < globalStart) return fxDefs()[(size_t) ((index - fxStart) % numFx)];
    return globalDefs()[(size_t) (index - globalStart)];
}

inline std::string paramId (int index)
{
    if (index >= numSound && index < fxStart)
        return "p" + std::to_string (index / numSound) + "_" + defOf (index).id;
    std::string id = defOf (index).id;
    if (index >= fxStart && index < globalStart && index - fxStart >= numFx) id += "_" + std::to_string ((index - fxStart) / numFx + 1);
    return id;
}

inline float skewOf (const Def& d)
{
    return d.centre > 0.0f ? std::log (0.5f) / std::log ((d.centre - d.lo) / (d.hi - d.lo)) : 1.0f;
}
inline float to01 (const Def& d, float v)
{
    return std::pow (std::clamp ((v - d.lo) / (d.hi - d.lo), 0.0f, 1.0f), skewOf (d));
}
inline float from01 (const Def& d, float n)
{
    const float v = d.lo + (d.hi - d.lo) * std::pow (std::clamp (n, 0.0f, 1.0f), 1.0f / skewOf (d));
    return d.kind == 0 ? v : std::round (v);
}

struct ParamValues
{
    std::array<float, numParams> v {};
    ParamValues() { for (int i = 0; i < numParams; ++i) v[(size_t) i] = defOf (i).def; }
    float& operator[] (int i) { return v[(size_t) i]; }
    float operator[] (int i) const { return v[(size_t) i]; }
};

enum Source { srcLfo1, srcLfo2, srcLfo3, srcLfo4, srcEnv2, srcVelocity, srcMacro1, srcMacro2, srcMacro3, srcMacro4, srcRandom, srcKey, numSources };
inline const char* sourceName (int s)
{
    static const char* n[] = { "LFO 1", "LFO 2", "LFO 3", "LFO 4", "Env 2", "Velocity", "Macro 1", "Macro 2", "Macro 3", "Macro 4", "Note-On Rand", "Key" };
    return n[std::clamp (s, 0, numSources - 1)];
}
inline bool isBipolar (int s) { return s <= srcLfo4 || s == srcRandom || s == srcKey; }

struct ModSlot { int source = 0, dest = 0; float depth = 0.5f; };
constexpr int numLfos = 4, lfoPoints = 128, maxMods = 48;
using LfoShape = std::array<float, lfoPoints>;              // values in 0..1

inline LfoShape basicLfo (int kind)
{
    LfoShape s {};
    uint32_t r = 2463534242u;
    float held = 0.5f;
    for (int i = 0; i < lfoPoints; ++i)
    {
        const float t = (float) i / lfoPoints;
        if (i % 8 == 0) { r ^= r << 13; r ^= r >> 17; r ^= r << 5; held = (float) (r >> 8) / 16777216.0f; }
        s[(size_t) i] = kind == 0 ? 0.5f + 0.5f * std::sin (2.0f * (float) pi * t)
                      : kind == 1 ? 1.0f - std::abs (2.0f * t - 1.0f)
                      : kind == 2 ? 1.0f - t
                      : kind == 3 ? (t < 0.5f ? 1.0f : 0.0f)
                                  : held;
    }
    return s;
}

struct Sample { std::vector<float> data; double rate = 48000.0; std::string name; };

inline Points lfoPreset (int kind)
{
    switch (kind)
    {
        case 0:
        {
            Points p;
            for (int i = 0; i <= 16; ++i) p.push_back ({ (float) i / 16, 0.5f + 0.5f * std::sin (2.0f * (float) pi * (float) i / 16), 0 });
            return p;
        }
        case 1:  return { { 0, 0, 0 }, { 0.5f, 1, 0 }, { 1, 0, 0 } };
        case 2:  return { { 0, 1, 0 }, { 1, 0, 0 } };
        case 3:  return { { 0, 1, 0 }, { 0.5f, 1, 0 }, { 0.5f, 0, 0 }, { 1, 0, 0 } };
        default:
        {
            Points p;
            const float level[] = { 0.9f, 0.2f, 0.6f, 0.1f, 1.0f, 0.4f, 0.75f, 0.0f };
            for (int i = 0; i < 8; ++i) { p.push_back ({ (float) i / 8, level[i], 0 }); p.push_back ({ (float) (i + 1) / 8, level[i], 0 }); }
            return p;
        }
    }
}

// Everything that is not a knob. Treated as read-only once handed to the audio thread.
struct Bank
{
    std::array<std::shared_ptr<const Wavetable>, numUserTables> userTables;
    std::array<FilterCurve, numUserFilters> curves {};
    std::array<LfoShape, numLfos> lfos {};
    std::array<Points, numLfos> lfoNodes;                       // the editable points behind lfos
    std::array<std::shared_ptr<const Sample>, numSampleSlots> samples;
    std::vector<int> rack;                                      // effect order chosen by the user
    std::vector<ModSlot> mods;

    void setLfo (int i, Points p)
    {
        renderPoints (p, lfos[(size_t) i].data(), lfoPoints);
        lfoNodes[(size_t) i] = std::move (p);
    }

    Bank()
    {
        for (auto& t : userTables) t = factoryTable (0);
        for (int c = 0; c < numUserFilters; ++c)
            for (int i = 0; i < curvePoints; ++i)
                curves[(size_t) c][(size_t) i] = i < curvePoints / 2 + c * 10 ? (i % 8 < 4 ? 1.0f : 0.55f) : 0.15f;
        for (int i = 0; i < numLfos; ++i) setLfo (i, lfoPreset (i));
    }

    const Wavetable& table (int i) const
    {
        if (i < numFactoryTables) { static const std::array<const Wavetable*, numFactoryTables> f = []
            {
                std::array<const Wavetable*, numFactoryTables> a {};
                for (int k = 0; k < numFactoryTables; ++k) a[(size_t) k] = factoryTable (k).get();
                return a;
            }(); return *f[(size_t) std::max (0, i)]; }
        return *userTables[(size_t) std::min (i - numFactoryTables, numUserTables - 1)];
    }
};

inline double chaosBeats (int index)
{
    static constexpr double beats[] = { 1.0, 0.5, 0.25, 0.125, 1.0 / 3.0, 1.0 / 6.0 };
    return beats[std::clamp (index, 0, 5)];
}

// Same (seed, step, lane) always gives the same value in [-1, 1].
inline float chaosValue (int seed, int64_t step, int lane)
{
    uint64_t x = static_cast<uint64_t> (step) * uint64_t { 0x9E3779B97F4A7C15u }
               ^ static_cast<uint64_t> (seed) * uint64_t { 0xBF58476D1CE4E5B9u }
               ^ static_cast<uint64_t> (lane + 1) * uint64_t { 0x94D049BB133111EBu };
    x ^= x >> 30; x *= uint64_t { 0xBF58476D1CE4E5B9u };
    x ^= x >> 27; x *= uint64_t { 0x94D049BB133111EBu };
    x ^= x >> 31;
    return (float) ((double) (x >> 11) / 9007199254740992.0 * 2.0 - 1.0);
}

enum FilterType { fLow12, fBand, fHigh12, fLow24, fHigh24, fNotch, fPeak, fLadder, fCombPlus, fCombMinus, fFormant, fPhaser, fDirty, fUser1, fUser2, numFilterTypes };
inline const char* filterName (int i)
{
    static const char* n[] = { "Low 12", "Band", "High 12", "Low 24", "High 24", "Notch", "Peak", "Ladder",
                               "Comb +", "Comb -", "Formant", "Phaser", "Dirty", "User 1", "User 2" };
    return n[std::clamp (i, 0, numFilterTypes - 1)];
}

struct Svf
{
    float ic1 = 0, ic2 = 0, a1 = 0, a2 = 0, a3 = 0, k = 1;
    void set (float g, float damping)
    {
        k = damping;
        a1 = 1.0f / (1.0f + g * (g + k)); a2 = g * a1; a3 = g * a2;
    }
    void tick (float x, float& low, float& band)
    {
        const float v3 = x - ic2;
        band = a1 * ic1 + a2 * v3;
        low = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * band - ic1;
        ic2 = 2.0f * low - ic2;
    }
};

// One channel of any filter type.
struct Filter
{
    static constexpr int bands = 20, combSize = 4096;
    std::array<Svf, bands> svf;
    std::array<float, bands> gain {};
    std::array<float, 4> stage {};
    std::vector<float> comb = std::vector<float> (combSize, 0.0f);
    int write = 0, type = 0;
    float delay = 100, feedback = 0, coeff = 0, last = 0;

    void reset()
    {
        for (auto& s : svf) s.ic1 = s.ic2 = 0;
        stage = {};
        std::fill (comb.begin(), comb.end(), 0.0f);
        last = 0;
    }

    static float warped (float hz, float sr) { return std::tan ((float) pi * std::clamp (hz, 16.0f, sr * 0.45f) / sr); }

    void set (int newType, float cutoff, float reso, float sr, const Bank& bank)
    {
        type = newType;
        const float damping = 2.0f - 1.9f * reso;

        if (type == fFormant)
        {
            const float scale = std::clamp (std::sqrt (cutoff / 1500.0f), 0.3f, 3.0f);
            const float hz[] = { 730.0f, 1090.0f, 2440.0f };
            for (int i = 0; i < 3; ++i) svf[(size_t) i].set (warped (hz[i] * scale * (i == 0 ? 1.2f - reso * 0.7f : 0.8f + reso * 0.8f), sr), 0.12f);
        }
        else if (type >= fUser1)
        {
            const auto& curve = bank.curves[(size_t) (type - fUser1)];
            for (int i = 0; i < bands; ++i)
            {
                const float octave = -4.75f + 0.5f * (float) i;
                const float hz = cutoff * std::exp2 (octave);
                const float index = (octave + 5.0f) / 10.0f * (curvePoints - 1);
                gain[(size_t) i] = hz > sr * 0.45f || hz < 20.0f ? 0.0f : curveGain (curve[(size_t) index]);
                svf[(size_t) i].set (warped (hz, sr), 0.45f - 0.3f * reso);
            }
        }
        else if (type == fCombPlus || type == fCombMinus)
        {
            delay = std::clamp (sr / std::max (cutoff, 20.0f), 2.0f, (float) combSize - 2.0f);
            feedback = (type == fCombPlus ? 1.0f : -1.0f) * (0.3f + 0.67f * reso);
        }
        else if (type == fLadder || type == fPhaser)
        {
            const float g = warped (cutoff, sr);
            coeff = type == fLadder ? g / (1.0f + g) : (g - 1.0f) / (g + 1.0f);
            feedback = type == fLadder ? reso * 3.8f : reso * 0.85f;
        }
        else
        {
            const float g = warped (cutoff, sr);
            svf[0].set (g, type == fLow24 || type == fHigh24 ? 1.6f : damping);
            svf[1].set (g, damping);
        }
    }

    float tick (float x)
    {
        float low = 0, band = 0;
        if (type == fFormant)
        {
            float out = 0;
            for (int i = 0; i < 3; ++i) { svf[(size_t) i].tick (x, low, band); out += band * (i == 0 ? 0.35f : 0.25f); }
            return out;
        }
        if (type >= fUser1)
        {
            float out = 0;
            for (int i = 0; i < bands; ++i)
                if (gain[(size_t) i] > 0.0f)
                {
                    svf[(size_t) i].tick (x, low, band);
                    out += ((i & 1) ? -0.6f : 0.6f) * gain[(size_t) i] * svf[(size_t) i].k * band;
                }
            return out;
        }
        if (type == fCombPlus || type == fCombMinus)
        {
            float read = (float) write - delay;
            if (read < 0) read += combSize;
            const int i = (int) read;
            const float frac = read - (float) i;
            const float d = comb[(size_t) i] + frac * (comb[(size_t) ((i + 1) % combSize)] - comb[(size_t) i]);
            const float y = x + d * feedback;
            comb[(size_t) write] = std::clamp (y, -8.0f, 8.0f);
            write = (write + 1) % combSize;
            return y * 0.6f;
        }
        if (type == fLadder)
        {
            float y = std::tanh (x - feedback * last);
            for (auto& s : stage) { const float v = (y - s) * coeff; y = v + s; s = y + v; }
            last = y;
            return y * (1.0f + feedback * 0.3f);
        }
        if (type == fPhaser)
        {
            float y = x + feedback * last;
            for (auto& s : stage) { const float out = coeff * y + s; s = y - coeff * out; y = out; }
            last = y;
            return 0.6f * (x + y);
        }

        svf[0].tick (x, low, band);
        const float high = x - svf[0].k * band - low;
        switch (type)
        {
            case fBand:   return band;
            case fHigh12: return high;
            case fNotch:  return x - svf[0].k * band;
            case fPeak:   return x + band * (2.0f - svf[0].k);
            case fDirty:  return std::tanh (low * 4.0f) * 0.6f;
            case fLow24:  svf[1].tick (low, low, band); return low;
            case fHigh24: { float l2 = 0, b2 = 0; svf[1].tick (high, l2, b2); return high - svf[1].k * b2 - l2; }
            default:      return low;
        }
    }
};

constexpr int numScales = 12;
inline const char* scaleName (int i)
{
    static const char* n[] = { "Off", "Major", "Minor", "Harm. Minor", "Dorian", "Phrygian", "Lydian", "Mixolydian", "Phryg. Dom.", "Major Pent.", "Minor Pent.", "Blues" };
    return n[std::clamp (i, 0, numScales - 1)];
}
// The nearest note that belongs to the scale (downwards on a tie).
inline int snapToScale (int note, int key, int scale)
{
    static constexpr int masks[] = { 0xfff, 0xab5, 0x5ad, 0x9ad, 0x6ad, 0x5ab, 0xad5, 0x6b5, 0x5b3, 0x295, 0x4a9, 0x4e9 };
    const int mask = masks[std::clamp (scale, 0, numScales - 1)];
    for (int d = 0; d < 12; ++d)
        for (int n : { note - d, note + d })
            if (mask & (1 << (((n - key) % 12 + 12) % 12))) return n;
    return note;
}

inline const char* warpName (int i)
{
    static const char* n[] = { "Off", "Bend", "Sync", "Mirror", "Fold", "Steps" };
    return n[std::clamp (i, 0, 5)];
}

inline double warpPhase (double p, int type, float amount)
{
    if (amount <= 0.0f) return p;
    switch (type)
    {
        case 1: return std::pow (p, std::exp2 (amount * 3.0f));
        case 2: { const double x = p * (1.0 + 7.0 * amount); return x - std::floor (x); }
        case 3: { const double m = p < 0.5 ? 2.0 * p : 2.0 - 2.0 * p; return p + amount * (std::min (m, 0.999999) - p); }
        default: return p;
    }
}

class Synth
{
public:
    static constexpr int numVoices = 16, tick = 16;

    // Read by the editor to draw playheads.
    std::array<float, numLfos> lfoPhaseOut {};
    float positionOut = 0.0f, positionOutB = 0.0f;

    void prepare (double newRate)
    {
        sampleRate = newRate;
        effects.prepare (newRate);
        reset();
    }

    void reset()
    {
        for (auto& v : voices) v.reset();
        effects.reset();
        sustainDown = false;
        stackSize = 0;
        lastPitch = -1;
        bend = 0;
        counter = 0;
        heldTriggers = 0;
    }

    void noteOn (int note, float velocity, const ParamValues& p)
    {
        const int mode = (int) p[globalStart + gMode];
        int sound = 0, pitch = note;

        if (mode == 1)
        {
            const int trigger = note - firstTriggerNote;
            if (trigger >= 0 && trigger < numTriggers) { heldTriggers |= 1 << trigger; return; }
            const int pad = note - firstPadNote;
            if (pad < 0 || pad >= numPads) return;
            sound = pad + 1;
            pitch = 60;
        }
        else if (mode == 2)
            sound = 1 + std::clamp (selectedPad, 0, numPads - 1);

        if (mode != 1) pitch = snapToScale (pitch, (int) p[globalStart + gKey], (int) p[globalStart + gScale]);
        ++notesStarted;

        const int voiceMode = mode == 1 ? 0 : (int) p[globalStart + gVoiceMode];
        float glideFrom = (float) pitch;
        if (voiceMode > 0)
        {
            const bool overlapping = stackSize > 0;
            push (note);
            for (auto& v : voices)
                if (v.active && v.mono && ! v.killed)
                {
                    if (voiceMode == 2 && overlapping && v.held)      // legato: slide, keep the envelope
                    {
                        v.note = note; v.pitch = pitch; lastPitch = pitch;
                        return;
                    }
                    glideFrom = v.glidePitch;
                    v.kill();
                }
            if (voiceMode == 1 && lastPitch >= 0 && ! (glideFrom < (float) pitch || glideFrom > (float) pitch)) glideFrom = (float) lastPitch;
            lastPitch = pitch;
        }

        const int choke = (int) p[soundStart (sound) + sChoke];
        if (mode == 1 && choke > 0)
            for (auto& v : voices)
                if (v.active && v.choke == choke) v.kill();

        Voice* chosen = nullptr;
        for (auto& v : voices)
            if (! v.active) { chosen = &v; break; }
        if (chosen == nullptr)
            chosen = &*std::min_element (voices.begin(), voices.end(), [] (const Voice& a, const Voice& b) { return a.age < b.age; });

        auto& v = *chosen;
        if (! v.active) v.reset();
        const int seed = (int) p[globalStart + gLfo1Seed];
        v.rng = 0x12345u + (uint32_t) (note * 7919 + seed * 31);
        v.active = true; v.killed = false;
        v.note = note; v.pitch = pitch; v.sound = sound; v.choke = choke;
        v.velocity = velocity;
        v.mono = voiceMode > 0;
        v.glidePitch = glideFrom;
        v.held = mode != 1;
        v.oneShot = mode == 1;
        v.ampStage = v.modStage = 1;
        v.samples = 0;
        v.random = chaosValue (seed, (int64_t) ++noteCounter, note);
        v.age = noteCounter;
        v.grainRng = v.rng * 2654435761u + 1u;
        for (int o = 0; o < 2; ++o)
        {
            const auto& k = oscKeys (o);
            const int base = soundStart (sound);
            for (int u = 0; u < 7; ++u)
            {
                double ph = u == 0 ? 0.0 : (u * 0.3819660113) - std::floor (u * 0.3819660113);
                ph += p[base + k.phase] + p[base + k.rand] * random01 (v.grainRng);
                v.osc[(size_t) o].phase[u] = ph - std::floor (ph);
            }
            v.osc[(size_t) o].wait = 0;
        }
        v.fresh = true;
    }

    void noteOff (int note, const ParamValues& p)
    {
        const int trigger = note - firstTriggerNote;
        if ((int) p[globalStart + gMode] == 1 && trigger >= 0 && trigger < numTriggers) heldTriggers &= ~(1 << trigger);

        // In mono, letting go of the top note slides back to the one still held.
        remove (note);
        for (auto& v : voices)
            if (v.active && v.mono && v.held && v.note == note && stackSize > 0 && ! v.killed)
            {
                v.note = stack[(size_t) stackSize - 1];
                v.pitch = snapToScale (v.note, (int) p[globalStart + gKey], (int) p[globalStart + gScale]);
                lastPitch = v.pitch;
                return;
            }

        for (auto& v : voices)
            if (v.active && v.note == note && v.held)
            {
                v.held = false;
                if (! sustainDown) v.release();
            }
    }

    void setSustainPedal (bool down)
    {
        sustainDown = down;
        if (! down)
            for (auto& v : voices)
                if (v.active && ! v.held && ! v.oneShot) v.release();
    }

    void setPitchBend (float semitones) { bend = semitones; }
    void transportStopped() { allNotesOff(); sustainDown = false; effects.stop(); }
    void allNotesOff() { stackSize = 0; heldTriggers = 0; for (auto& v : voices) { v.held = false; v.release(); } }
    void setSelectedPad (int pad) { selectedPad = pad; }

    // ppq is the song position in quarter notes at the first sample.
    void render (float* left, float* right, int numSamples, const ParamValues& p, const Bank& bank, double ppq, double bpm)
    {
        const double ppqPerSample = bpm / 60.0 / sampleRate;
        int done = 0;

        while (done < numSamples)
        {
            // Work in chunks aligned to the control tick so buffer size does not matter.
            const int phase = (int) (counter % tick);
            const int n = std::min (numSamples - done, tick - phase);
            const double now = ppq + done * ppqPerSample;
            if (phase == 0) control (p, bank, now, bpm);

            // A note that arrived between ticks needs its settings before its first sample.
            for (auto& v : voices)
                if (v.active && v.fresh) updateVoice (v, p, bank, lastSources, now, bpm);

            float l[tick] {}, r[tick] {}, dl[tick] {}, dr[tick] {}, vl[tick] {}, vr[tick] {};
            for (auto& v : voices)
                if (v.active) renderVoice (v, bank, l, r, dl, dr, vl, vr, n);

            bool sounding = false;
            for (auto& v : voices) sounding = sounding || v.active;
            auto fx = fxNow;
            for (int c = 0; c < fxCopies; ++c)
                if (fx[(size_t) (c * numFx + xRobotKey)] > 0.5f)
                {
                    auto& tune = fx[(size_t) (c * numFx + xRobotTune)];
                    tune = std::clamp (tune * std::exp2 ((robotPitch - 60.0f) / 12.0f), 20.0f, 4000.0f);
                }
            effects.process (l, r, dl, dr, vl, vr, n, fx, bpm, heldTriggers, bank.rack, notesStarted, sounding);

            const float master = global[gMaster], character = global[gCharacter];
            for (int i = 0; i < n; ++i)
            {
                left[done + i] = finish (l[i], character) * master;
                right[done + i] = finish (r[i], character) * master;
                left[done + i] = std::clamp (left[done + i], -1.0f, 1.0f);
                right[done + i] = std::clamp (right[done + i], -1.0f, 1.0f);
            }
            done += n;
            counter += (uint64_t) n;
        }
    }

private:
    struct Voice
    {
        bool active = false, held = false, oneShot = false, killed = false, fresh = true;
        int note = -1, pitch = 60, sound = 0, choke = 0, ampStage = 0, modStage = 0;
        bool mono = false;
        float glidePitch = 60;
        float velocity = 0, env = 0, env2 = 0, random = 0, crushHeldL = 0, crushHeldR = 0, crushCount = 0;
        uint64_t age = 0, samples = 0;
        uint32_t rng = 1;
        double modPhase = 0, noisePos = 0;
        struct Grain { double pos = 0, inc = 0; int age = 0, length = 0; float left = 0, right = 0; };
        struct Osc { double phase[7] {}; std::array<Grain, 12> grains; int wait = 0; };
        std::array<Osc, 2> osc;
        float pink[3] {}, noiseHeld = 0, heldCount = 0, lastB = 0;
        uint32_t grainRng = 1;
        std::array<float, numSound> now {};
        float pitchNow = 60, ampL = 0, ampR = 0;
        std::array<std::array<Filter, 2>, 2> filter;          // [filter][channel]

        void reset()
        {
            active = false; env = env2 = 0; ampStage = modStage = 0; modPhase = 0;
            crushHeldL = crushHeldR = crushCount = 0;
            noisePos = 0; pink[0] = pink[1] = pink[2] = 0; noiseHeld = heldCount = lastB = 0;
            for (auto& o : osc) { o.wait = 0; for (auto& g : o.grains) g.length = 0; }
            for (auto& f : filter) for (auto& c : f) c.reset();
        }
        void release() { if (active && ampStage != 0) { ampStage = 3; modStage = 3; } }
        void kill() { killed = true; ampStage = 3; }
    };

    static float finish (float x, float character)
    {
        if (character > 0.0f)
        {
            float y = std::tanh (x * (1.0f + 7.0f * character));
            if (character > 0.5f)
            {
                const float amount = (character - 0.5f) * 2.0f;
                y += amount * (std::sin (y * 4.0f) - y);
            }
            x += std::min (1.0f, character * 3.0f) * (y - x);
        }
        // Gentle limiter: transparent below 0.8.
        const float a = std::abs (x);
        return a <= 0.8f ? x : std::copysign (0.8f + 0.2f * std::tanh ((a - 0.8f) * 5.0f), x);
    }

    float lfoValue (const Bank& bank, int i, double phase) const
    {
        const double x = (phase - std::floor (phase)) * lfoPoints;
        const int a = (int) x % lfoPoints, b = (a + 1) % lfoPoints;
        const float f = (float) (x - std::floor (x));
        return bank.lfos[(size_t) i][(size_t) a] * (1 - f) + bank.lfos[(size_t) i][(size_t) b] * f;
    }

    // -1..1. A chaos LFO picks a new seeded value every cycle.
    float lfoSignal (const Bank& bank, int i, double cycles) const
    {
        const int mode = (int) global[(size_t) (gLfo1Mode + i)];
        if (mode == 0) return 2.0f * lfoValue (bank, i, cycles) - 1.0f;

        const auto step = (int64_t) std::floor (cycles + 1.0e-7);
        const int seed = (int) global[(size_t) (gLfo1Seed + i)];
        auto at = [&] (int64_t s)
        {
            const float v = chaosValue (seed, s, i);
            if (mode != 2) return v;
            static constexpr float notes[] = { -12, -7, -5, 0, 3, 7, 12 };   // semitones, for Tune at 17% depth
            return notes[std::min ((int) ((v + 1.0f) * 3.5f), 6)] / 12.0f;
        };
        const float smooth = global[(size_t) (gLfo1Smooth + i)], now = at (step);
        const float frac = std::max (0.0f, (float) (cycles - (double) step));
        if (mode == 1 && smooth > 0.0f && frac < smooth) { const float before = at (step - 1); return before + (now - before) * frac / smooth; }
        return now;
    }

    // Cycles of LFO i for a voice that has played "samples", or for the free-running copy.
    double lfoPhase (int i, uint64_t samples, double ppq, double bpm, bool voice) const
    {
        static constexpr double beats[] = { 0, 16, 8, 4, 2, 1, 0.5, 0.25, 0.125, 1.0 / 3.0 };
        const int sync = std::clamp ((int) global[(size_t) (gLfo1Sync + i)], 0, 9);
        const double seconds = voice ? (double) samples / sampleRate : ppq * 60.0 / bpm;
        if (sync == 0) return seconds * global[(size_t) (gLfo1Rate + i)];
        return (voice ? (double) samples / sampleRate * bpm / 60.0 : ppq) / beats[sync];
    }

    void control (const ParamValues& p, const Bank& bank, double ppq, double bpm)
    {
        for (int i = 0; i < numGlobal; ++i) global[(size_t) i] = p[globalStart + i];

        std::array<float, numSources> src {};
        bool playing = false;
        for (int i = 0; i < numLfos; ++i)
        {
            double ph = lfoPhase (i, 0, ppq, bpm, false);
            const Voice* latest = nullptr;
            for (auto& v : voices)
                if (v.active && (latest == nullptr || v.age > latest->age)) latest = &v;
            if (global[(size_t) (gLfo1Trig + i)] > 0.5f && latest != nullptr) ph = lfoPhase (i, latest->samples, ppq, bpm, true);
            playing = latest != nullptr;
            lfoPhaseOut[(size_t) i] = playing ? (float) (ph - std::floor (ph)) : -1.0f;
            src[(size_t) i] = lfoSignal (bank, i, ph);
        }
        for (int m = 0; m < 4; ++m) src[(size_t) (srcMacro1 + m)] = global[(size_t) (gMacro1 + m)];

        // Effects only see sources that are not tied to one note.
        for (int i = 0; i < numFxAll; ++i) fxNow[(size_t) i] = p[fxStart + i];
        std::array<float, numFxAll> offset {};
        const Voice* last = nullptr;
        for (auto& v : voices)
            if (v.active && (last == nullptr || v.age > last->age)) last = &v;
        if (last != nullptr)
        {
            src[srcRandom] = last->random;
            src[srcKey] = std::clamp ((last->glidePitch - 60.0f) / 48.0f, -1.0f, 1.0f);
        }
        robotPitch = last != nullptr ? last->glidePitch : 60.0f;
        for (const auto& m : bank.mods)
            if (m.dest >= fxStart && m.dest < globalStart)
                offset[(size_t) (m.dest - fxStart)] += m.depth * src[(size_t) m.source];
        for (int i = 0; i < numFxAll; ++i)
            if (std::abs (offset[(size_t) i]) > 0.0f)
                fxNow[(size_t) i] = from01 (fxDefs()[(size_t) (i % numFx)], to01 (fxDefs()[(size_t) (i % numFx)], fxNow[(size_t) i]) + offset[(size_t) i]);

        lastSources = src;
        bool first = true;
        const Voice* newest = nullptr;
        for (auto& v : voices)
            if (v.active)
            {
                updateVoice (v, p, bank, src, ppq, bpm);
                if (newest == nullptr || v.age > newest->age) newest = &v;
                first = false;
            }
        positionOut = first ? p[sPos] : newest->now[sPos];
        positionOutB = first ? p[sBPos] : newest->now[sBPos];
    }

    void updateVoice (Voice& v, const ParamValues& p, const Bank& bank, std::array<float, numSources> src, double ppq, double bpm)
    {
        const int base = soundStart (v.sound);
        for (int i = 0; i < numLfos; ++i)
            if (global[(size_t) (gLfo1Trig + i)] > 0.5f)
                src[(size_t) i] = lfoSignal (bank, i, lfoPhase (i, v.samples, ppq, bpm, true));
        src[srcEnv2] = v.env2;
        src[srcVelocity] = v.velocity;
        src[srcRandom] = v.random;
        src[srcKey] = std::clamp ((v.glidePitch - 60.0f) / 48.0f, -1.0f, 1.0f);

        std::array<float, numSound> offset {};
        for (const auto& m : bank.mods)
            if (m.dest >= base && m.dest < base + numSound)
                offset[(size_t) (m.dest - base)] += m.depth * src[(size_t) m.source];

        std::array<float, numSound> t {};
        for (int i = 0; i < numSound; ++i)
        {
            float value = p[base + i];
            if (std::abs (offset[(size_t) i]) > 0.0f)
                value = from01 (soundDefs()[(size_t) i], to01 (soundDefs()[(size_t) i], value) + offset[(size_t) i]);
            t[(size_t) i] = value;
        }

        // Smooth continuous values to avoid zipper noise; switches change at once.
        const float k = v.fresh ? 1.0f : 1.0f - std::exp (-(float) tick / (0.004f * (float) sampleRate));
        for (int i = 0; i < numSound; ++i)
            v.now[(size_t) i] = soundDefs()[(size_t) i].kind == 0 ? v.now[(size_t) i] + k * (t[(size_t) i] - v.now[(size_t) i]) : t[(size_t) i];

        const float pitchEnv = v.now[sPitchEnv] * std::exp (-(float) v.samples / (std::max (0.001f, v.now[sPitchDecay] * 0.4f) * (float) sampleRate));
        const float glide = v.mono ? global[gGlide] : 0.0f;
        v.glidePitch += glide > 0.001f ? (1.0f - std::exp (-(float) tick / (glide * 0.25f * (float) sampleRate))) * ((float) v.pitch - v.glidePitch)
                                       : (float) v.pitch - v.glidePitch;
        const float target = v.glidePitch + bend + pitchEnv;
        v.pitchNow = v.fresh ? target : v.pitchNow + 0.7f * (target - v.pitchNow);
        v.fresh = false;

        const float level = v.now[sLevel] * v.velocity * 0.35f;
        v.ampL = level * std::min (1.0f, 1.0f - v.now[sPan]);
        v.ampR = level * std::min (1.0f, 1.0f + v.now[sPan]);

        for (int n = 0; n < 2; ++n)
        {
            const int type = (int) v.now[n == 0 ? sFilter : sF2Type];
            const float track = v.now[n == 0 ? sKey1 : sKey2] * (v.pitchNow - 60.0f) / 12.0f;
            const float cutoff = std::clamp (v.now[n == 0 ? sCutoff : sF2Cutoff] * std::exp2 (track), 20.0f, 20000.0f);
            for (auto& f : v.filter[(size_t) n])
            {
                if (f.type != type) f.reset();
                f.set (type, cutoff, v.now[n == 0 ? sReso : sF2Reso], (float) sampleRate, bank);
            }
        }
    }

    void envelope (float& env, int& stage, float a, float d, float s, float r) const
    {
        const float sr = (float) sampleRate;
        if (stage == 1) { env += 1.0f / std::max (1.0f, a * sr); if (env >= 1.0f) { env = 1.0f; stage = 2; } }
        else if (stage == 2) env += (s - env) * (1.0f - std::exp (-4.6f / std::max (1.0f, d * sr)));
        else if (stage == 3) env *= std::exp (-6.9f / std::max (1.0f, r * sr));
    }

    static float random01 (uint32_t& r) { r ^= r << 13; r ^= r >> 17; r ^= r << 5; return (float) (r >> 8) / 16777216.0f; }

    // Everything about one oscillator that stays fixed for a chunk.
    struct OscSetup
    {
        bool active = false;
        int mode = 0, unison = 1, warpType = 0;
        float warp = 0, position = 0, left = 0, right = 0;
        const Wavetable* table = nullptr;
        const Sample* sample = nullptr;
        double step[7] {}; int level[7] {}; float panL[7] {}, panR[7] {};
    };

    OscSetup setupOsc (const Voice& v, const Bank& bank, int o, bool needed) const
    {
        OscSetup s;
        const auto& k = oscKeys (o);
        const auto& p = v.now;
        const bool on = p[(size_t) k.on] > 0.5f;
        s.active = on || needed;
        if (! s.active) return s;

        s.mode = (int) p[(size_t) k.mode];
        s.unison = std::clamp ((int) p[(size_t) k.unison], 1, 7);
        s.warpType = (int) p[(size_t) k.warpType];
        s.warp = p[(size_t) k.warp];
        s.position = p[(size_t) k.pos];
        const float level = on ? p[(size_t) k.level] : 0.0f, pan = p[(size_t) k.pan];
        s.left = level * std::min (1.0f, 1.0f - pan);
        s.right = level * std::min (1.0f, 1.0f + pan);
        s.table = &bank.table ((int) p[(size_t) k.table]);
        s.sample = bank.samples[(size_t) std::clamp ((int) p[(size_t) k.sample], 0, numSampleSlots - 1)].get();

        const double note = v.pitchNow + p[(size_t) k.tune] + p[(size_t) k.fine] / 100.0f + 12.0f * p[(size_t) k.oct] + p[(size_t) k.semi];
        const double freq = 440.0 * std::exp2 ((note - 69.0) / 12.0);
        float gain[7], power = 0;
        for (int u = 0; u < s.unison; ++u)
        {
            const bool centre = u == s.unison / 2 || (s.unison % 2 == 0 && u == s.unison / 2 - 1);
            gain[u] = centre ? 1.0f : p[(size_t) k.blend];
            power += gain[u] * gain[u];
        }
        for (int u = 0; u < s.unison; ++u)
        {
            const float spread = s.unison == 1 ? 0.0f : (float) u / (float) (s.unison - 1) * 2.0f - 1.0f;
            const double f = std::min (freq * std::exp2 (spread * p[(size_t) k.detune] / 24.0), sampleRate * 0.49);
            if (s.mode == 0)
            {
                s.step[u] = f / sampleRate;
                s.level[u] = Wavetable::levelFor (s.warpType == 2 ? f * (1.0 + 7.0 * s.warp) : f, sampleRate);
            }
            else      // samples play at their own pitch on middle C
                s.step[u] = s.sample != nullptr ? f / 261.6256 * s.sample->rate / sampleRate : 0.0;
            s.panL[u] = gain[u] * (1.0f - 0.6f * spread) / std::sqrt (power);
            s.panR[u] = gain[u] * (1.0f + 0.6f * spread) / std::sqrt (power);
        }
        return s;
    }

    static float readSample (const std::vector<float>& d, double pos)
    {
        const size_t i = (size_t) pos;
        if (i + 1 >= d.size()) return 0.0f;
        const float f = (float) (pos - (double) i);
        return d[i] + f * (d[i + 1] - d[i]);
    }

    void renderOsc (Voice& v, int o, const OscSetup& s, double fm, float& a, float& b)
    {
        auto& state = v.osc[(size_t) o];
        const auto& k = oscKeys (o);
        const auto& p = v.now;

        if (s.mode == 0)
        {
            for (int u = 0; u < s.unison; ++u)
            {
                double ph = state.phase[u] + fm;
                ph -= std::floor (ph);
                float x = s.table->read (warpPhase (ph, s.warpType, s.warp), s.position, s.level[u]);
                if (s.warpType == 4 && s.warp > 0.0f) x = std::sin (x * (1.0f + s.warp * 5.0f) * 1.5707963f);
                if (s.warpType == 5 && s.warp > 0.0f) { const float q = 2.0f + 30.0f * (1.0f - s.warp); x = std::round (x * q) / q; }
                a += x * s.panL[u]; b += x * s.panR[u];
                state.phase[u] += s.step[u]; state.phase[u] -= std::floor (state.phase[u]);
            }
            return;
        }

        if (s.sample == nullptr || s.sample->data.size() < 32) return;
        const auto& data = s.sample->data;
        const double length = (double) data.size();

        if (s.mode == 1)        // sample: Wave sets the start point; state.phase counts samples played
        {
            const double start = std::min ((double) s.position * length, length - 16.0), region = length - start;
            const bool loop = p[(size_t) k.loop] > 0.5f;
            for (int u = 0; u < s.unison; ++u)
            {
                // The first tick stores Phase/Rand as a fraction; turn it into an offset into the sample.
                if (v.samples == 0) state.phase[u] *= region * 0.5;
                double at = state.phase[u] + fm * sampleRate * 0.01;
                if (loop) { at = std::fmod (at, region); if (at < 0) at += region; }
                else if (at < 0 || at >= region) { state.phase[u] += s.step[u]; continue; }
                const float fade = (float) std::min ({ 1.0, at / 64.0 + (loop ? 0.0 : 0.5), (region - at) / 64.0 });
                const float x = readSample (data, start + at) * fade;
                a += x * s.panL[u]; b += x * s.panR[u];
                state.phase[u] += s.step[u];
                if (loop && state.phase[u] >= region) state.phase[u] -= region * std::floor (state.phase[u] / region);
            }
            return;
        }

        // granular
        const float size = p[(size_t) k.grain], density = p[(size_t) k.density], overlap = 0.7f + density * 7.0f;
        const int grainLength = (int) (sampleRate * (0.012 + 0.45 * size * size));
        if (--state.wait <= 0)
        {
            for (auto& g : state.grains)
                if (g.age >= g.length)
                {
                    const int u = std::min ((int) (random01 (v.grainRng) * (float) s.unison), s.unison - 1);
                    const float scatter = (random01 (v.grainRng) - 0.5f) * p[(size_t) k.spray];
                    double pos = ((double) s.position + scatter + fm * 0.05) * length;
                    pos -= std::floor (pos / length) * length;
                    const float side = (random01 (v.grainRng) - 0.5f) * p[(size_t) k.spray];
                    g = { pos, s.step[u], 0, grainLength, s.panL[u] * (1.0f - side), s.panR[u] * (1.0f + side) };
                    break;
                }
            state.wait = std::max (16, (int) ((float) grainLength / overlap));
        }
        const float scale = 1.4f / std::sqrt (std::max (1.0f, overlap * 0.5f));
        for (auto& g : state.grains)
            if (g.age < g.length)
            {
                const float w = (float) std::sin (pi * (double) g.age / (double) g.length);
                double pos = g.pos;
                if (pos >= length) pos -= std::floor (pos / length) * length;
                const float x = readSample (data, pos) * w * w * scale;
                a += x * g.left; b += x * g.right;
                g.pos += g.inc;
                ++g.age;
            }
    }

    float noiseSample (Voice& v, const Bank& bank, int type)
    {
        v.rng ^= v.rng << 13; v.rng ^= v.rng >> 17; v.rng ^= v.rng << 5;
        const float white = (float) (v.rng >> 8) / 8388608.0f - 1.0f;
        switch (type)
        {
            case 1:     // pink
                v.pink[0] = 0.99765f * v.pink[0] + white * 0.099046f;
                v.pink[1] = 0.963f * v.pink[1] + white * 0.2965164f;
                v.pink[2] = 0.57f * v.pink[2] + white * 1.0526913f;
                return (v.pink[0] + v.pink[1] + v.pink[2] + white * 0.1848f) * 0.25f;
            case 2:     // vinyl crackle: hiss plus rare decaying pops
                if (random01 (v.grainRng) < 14.0f / (float) sampleRate) v.noiseHeld = white * 2.0f;
                v.noiseHeld *= 0.93f;
                return v.noiseHeld + white * 0.04f;
            case 3:     // digital: stepped noise
                if (--v.heldCount <= 0.0f) { v.heldCount = (float) sampleRate / 3000.0f; v.noiseHeld = white > 0 ? 0.8f : -0.8f; }
                return v.noiseHeld;
            case 4:
            {
                const auto* s = bank.samples[(size_t) std::clamp ((int) v.now[sNoiseSample], 0, numSampleSlots - 1)].get();
                if (s == nullptr || s->data.size() < 32) return 0.0f;
                if (v.noisePos >= (double) s->data.size()) v.noisePos = 0;
                const float x = readSample (s->data, v.noisePos);
                v.noisePos += s->rate / sampleRate;
                return x;
            }
            default: return white;
        }
    }

    void renderVoice (Voice& v, const Bank& bank, float* l, float* r, float* dl, float* dr, float* vl, float* vr, int n)
    {
        const auto& s = v.now;
        const float drive = s[sDrive], crush = s[sCrush];
        const bool fromB = s[sFmSource] > 0.5f && s[sFm] > 0.0f;
        const auto oscA = setupOsc (v, bank, 0, false), oscB = setupOsc (v, bank, 1, fromB);
        const double freq = 440.0 * std::exp2 ((v.pitchNow + s[sTune] + 12.0f * s[sAOct] + s[sASemi] - 69.0f) / 12.0);
        const double modStep = std::min (freq * s[sRatio], sampleRate * 0.49) / sampleRate;
        const int noiseType = (int) s[sNoiseType];
        const bool to1[3] = { s[sF1A] > 0.5f, s[sF1B] > 0.5f, s[sF1N] > 0.5f }, to2[3] = { s[sF2A] > 0.5f, s[sF2B] > 0.5f, s[sF2N] > 0.5f };
        const bool use1 = to1[0] || to1[1] || to1[2], use2 = to2[0] || to2[1] || to2[2], series = s[sSeries] > 0.5f && use1;

        for (int i = 0; i < n; ++i)
        {
            // Pads are one-shots: Decay sets how long they ring, whatever the note length.
            envelope (v.env, v.ampStage, s[sAttack], s[sDecay], s[sSustain], v.killed ? 0.01f : v.oneShot ? s[sDecay] : s[sRelease]);
            envelope (v.env2, v.modStage, global[gEnvA], global[gEnvD], global[gEnvS], global[gEnvR]);
            if (v.oneShot && v.ampStage == 2) v.ampStage = 3;

            // Sources: 0 osc A, 1 osc B, 2 noise.
            float src[3][2] {};
            if (oscB.active)
            {
                float bl = 0, br = 0;
                renderOsc (v, 1, oscB, 0.0, bl, br);
                v.lastB = 0.5f * (bl + br);
                src[1][0] = bl * oscB.left; src[1][1] = br * oscB.right;
            }
            if (oscA.active)
            {
                double fm = 0;
                if (s[sFm] > 0.0f) fm = 1.2 * s[sFm] * (fromB ? (double) v.lastB : std::sin (2.0 * pi * v.modPhase));
                float al = 0, ar = 0;
                renderOsc (v, 0, oscA, fm, al, ar);
                src[0][0] = al * oscA.left; src[0][1] = ar * oscA.right;
            }
            v.modPhase += modStep; v.modPhase -= std::floor (v.modPhase);

            if (s[sNoise] > 0.0f)
                src[2][0] = src[2][1] = s[sNoise] * noiseSample (v, bank, noiseType);

            float out[2];
            for (int c = 0; c < 2; ++c)
            {
                float in1 = 0, in2 = 0, dry = 0;
                for (int k = 0; k < 3; ++k)
                {
                    if (to1[k]) in1 += src[k][c];
                    if (to2[k] && ! (series && to1[k])) in2 += src[k][c];
                    if (! to1[k] && ! to2[k]) dry += src[k][c];
                }
                const float y1 = use1 ? v.filter[0][(size_t) c].tick (in1) : 0.0f;
                if (series && use2) out[c] = dry + v.filter[1][(size_t) c].tick (y1 + in2);
                else out[c] = dry + y1 + (use2 ? v.filter[1][(size_t) c].tick (in2) : 0.0f);
            }
            float a = out[0], b = out[1];

            if (drive > 0.0f)
            {
                const float g = 1.0f + 12.0f * drive;
                a += drive * (std::tanh (a * g) - a);
                b += drive * (std::tanh (b * g) - b);
            }
            if (crush > 0.0f)
            {
                v.crushCount += 1.0f;
                if (v.crushCount >= 1.0f + crush * 24.0f)
                {
                    const float q = std::exp2 (10.0f - 8.0f * crush);
                    v.crushCount = 0.0f;
                    v.crushHeldL = std::round (a * q) / q;
                    v.crushHeldR = std::round (b * q) / q;
                }
                a = v.crushHeldL; b = v.crushHeldR;
            }

            const float outL = a * v.env * v.ampL, outR = b * v.env * v.ampR;
            l[i] += outL; r[i] += outR;
            dl[i] += outL * s[sSendDelay]; dr[i] += outR * s[sSendDelay];
            vl[i] += outL * s[sSendReverb]; vr[i] += outR * s[sSendReverb];
            ++v.samples;

            const bool finished = v.env < 1.0e-4f && (v.ampStage == 3 || (v.ampStage == 2 && s[sSustain] <= 0.0f));
            if (finished) { v.active = false; v.env = 0; break; }
        }
    }

    std::array<Voice, numVoices> voices;
    Effects effects;
    std::array<float, numGlobal> global {};
    std::array<float, numSources> lastSources {};
    FxValues fxNow {};
    double sampleRate = 44100.0;
    float bend = 0;
    bool sustainDown = false;
    int selectedPad = 0, heldTriggers = 0, lastPitch = -1, stackSize = 0;
    uint64_t notesStarted = 0;
    float robotPitch = 60.0f;
    std::array<int, 32> stack {};
    void remove (int note)
    {
        int n = 0;
        for (int i = 0; i < stackSize; ++i)
            if (stack[(size_t) i] != note) stack[(size_t) n++] = stack[(size_t) i];
        stackSize = n;
    }
    void push (int note)
    {
        remove (note);
        if (stackSize < (int) stack.size()) stack[(size_t) stackSize++] = note;
    }
    uint64_t counter = 0, noteCounter = 0;
};
} // namespace gremlin
