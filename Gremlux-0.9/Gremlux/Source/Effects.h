// The master effect chain. Plain C++17. Included by Engine.h.
#pragma once
#include <atomic>
#include <initializer_list>
#include "Filters.h"
#include "Tables.h"

namespace gremlin
{
struct Def { const char* id; const char* name; float lo, hi, def, centre; int kind; };   // kind: 0 float, 1 whole number, 2 on/off

enum Fx { xDistOn, xDistDrive, xDistType, xDistMix,
          xCrushOn, xCrushBits, xCrushRate, xCrushMix,
          xRobotOn, xRobotTune, xRobotFeed, xRobotMix,
          xStutOn, xStutRate, xStutPitch, xStutMix,
          xShredOn, xShredSize, xShredScatter, xShredMix,
          xMeltOn, xMeltTime, xMeltDir, xMeltMix,
          xOttOn, xOttDepth, xOttGain,
          xChorOn, xChorRate, xChorDepth, xChorMix,
          xMonOn, xMonTime, xMonFeed, xMonShift, xMonMix,
          xDelOn, xDelTime, xDelFeed, xDelMix,
          xFrzOn, xFrzBlur, xFrzMix,
          xRevOn, xRevSize, xRevDamp, xRevMix,
          xCompOn, xCompThresh, xCompRatio, xCompGain,
          xEqOn, xEqLow, xEqMid, xEqFreq, xEqHigh,
          xPhsOn, xPhsRate, xPhsDepth, xPhsFeed, xPhsMix,
          xFlgOn, xFlgRate, xFlgDepth, xFlgFeed, xFlgMix,
          xRobotKey,
          xDistTone, xDistBias, xDistOut, xCrushJitter, xStutDecay, xShredRev, xShredOct, xMeltRecover,
          xOttType, xOttXLow, xOttXHigh, xOttTime, xOttLowDepth, xOttMidDepth, xOttHighDepth, xOttLowLvl, xOttMidLvl, xOttHighLvl,
          xCompKnee, xCompAttack, xCompRelease, xCompMix,
          xEqLowFreq, xEqHighFreq, xEqQ, xEqHpf, xEqLpf,
          xChorVoices, xChorDelay, xChorFeed, xChorWidth,
          xPhsStages, xPhsCenter, xPhsSpread,
          xFlgDelay, xFlgNeg, xFlgWidth,
          xMonTone, xMonDrive, xMonPing,
          xDelSync, xDelMs, xDelPing, xDelLow, xDelHigh, xDelWobble,
          xRevPre, xRevLow, xRevHigh, xRevWidth,
          xFltOn, xFltType, xFltCutoff, xFltReso, xFltDrive, xFltKey, xFltMix,
          xRevType,
          xLosOn, xLosLoss, xLosSpeed, xLosBand, xLosSwirl, xLosPacket, xLosChaos, xLosGain, xLosMix,
          xResOn, xResChord, xResTune, xResDecay, xResDamp, xResSpread, xResKey, xResMix,
          xFmtOn, xFmtShift, xFmtSmooth, xFmtWhisper, xFmtBoost, xFmtMix,
          numFx };

// The effects themselves. Their position here is the default processing order.
enum FxKind { kDist, kCrush, kRobot, kStutter, kShred, kMelt, kOtt, kComp, kEq, kChorus, kPhaser, kFlanger, kMonster, kDelay, kFreeze, kReverb, kFilter, kLossy, kResonator, kFormant, numKinds };
constexpr int maxKnobs = 12;
struct FxInfo { const char* name; int on; std::array<int, maxKnobs> knobs; };        // -1 marks an unused knob
inline FxInfo makeInfo (const char* name, int on, std::initializer_list<int> list)
{
    FxInfo i { name, on, {} };
    i.knobs.fill (-1);
    int n = 0;
    for (int k : list) i.knobs[(size_t) n++] = k;
    return i;
}
inline const std::array<FxInfo, numKinds>& fxInfo()
{
    static const std::array<FxInfo, numKinds> info {{
        makeInfo ("Distortion", xDistOn, { xDistType, xDistDrive, xDistTone, xDistBias, xDistOut, xDistMix }),
        makeInfo ("Bitcrush", xCrushOn, { xCrushBits, xCrushRate, xCrushJitter, xCrushMix }),
        makeInfo ("Robot Throat", xRobotOn, { xRobotTune, xRobotFeed, xRobotMix, xRobotKey }),
        makeInfo ("Stutter", xStutOn, { xStutRate, xStutPitch, xStutDecay, xStutMix }),
        makeInfo ("Shred", xShredOn, { xShredSize, xShredScatter, xShredRev, xShredOct, xShredMix }),
        makeInfo ("Melt", xMeltOn, { xMeltTime, xMeltDir, xMeltRecover, xMeltMix }),
        makeInfo ("OTT", xOttOn, { xOttType, xOttDepth, xOttGain, xOttXLow, xOttXHigh, xOttTime,
                                   xOttLowDepth, xOttMidDepth, xOttHighDepth, xOttLowLvl, xOttMidLvl, xOttHighLvl }),
        makeInfo ("Compressor", xCompOn, { xCompThresh, xCompRatio, xCompKnee, xCompAttack, xCompRelease, xCompGain, xCompMix }),
        makeInfo ("Equalizer", xEqOn, { xEqLow, xEqLowFreq, xEqMid, xEqFreq, xEqQ, xEqHigh, xEqHighFreq, xEqHpf, xEqLpf }),
        makeInfo ("Chorus", xChorOn, { xChorVoices, xChorRate, xChorDepth, xChorDelay, xChorFeed, xChorWidth, xChorMix }),
        makeInfo ("Phaser", xPhsOn, { xPhsStages, xPhsRate, xPhsDepth, xPhsCenter, xPhsFeed, xPhsSpread, xPhsMix }),
        makeInfo ("Flanger", xFlgOn, { xFlgRate, xFlgDepth, xFlgDelay, xFlgFeed, xFlgNeg, xFlgWidth, xFlgMix }),
        makeInfo ("Feedback Monster", xMonOn, { xMonTime, xMonFeed, xMonShift, xMonTone, xMonDrive, xMonPing, xMonMix }),
        makeInfo ("Delay", xDelOn, { xDelSync, xDelTime, xDelMs, xDelFeed, xDelPing, xDelLow, xDelHigh, xDelWobble, xDelMix }),
        makeInfo ("Spectral Freeze", xFrzOn, { xFrzBlur, xFrzMix }),
        makeInfo ("Reverb", xRevOn, { xRevType, xRevSize, xRevDamp, xRevPre, xRevLow, xRevHigh, xRevWidth, xRevMix }),
        makeInfo ("Filter", xFltOn, { xFltType, xFltCutoff, xFltReso, xFltDrive, xFltKey, xFltMix }),
        makeInfo ("Lossy", xLosOn, { xLosLoss, xLosSpeed, xLosBand, xLosSwirl, xLosPacket, xLosChaos, xLosGain, xLosMix }),
        makeInfo ("Resonator", xResOn, { xResChord, xResTune, xResDecay, xResDamp, xResSpread, xResKey, xResMix }),
        makeInfo ("Formant", xFmtOn, { xFmtShift, xFmtSmooth, xFmtWhisper, xFmtBoost, xFmtMix }) }};
    return info;
}
// Each effect can be added up to fxCopies times. A slot is one copy of one effect: copy * numKinds + kind.
// Each copy has its own block of settings; the first block is the one older versions used.
constexpr int fxCopies = 8, numFxAll = numFx * fxCopies, numSlots = numKinds * fxCopies;
using FxValues = std::array<float, numFxAll>;
struct FxOrder
{
    std::array<int, numSlots> slots {};
    int count = 0;
    const int* begin() const { return slots.data(); }
    const int* end() const { return slots.data() + count; }
};
inline int slotSwitch (int slot) { return (slot / numKinds) * numFx + fxInfo()[(size_t) (slot % numKinds)].on; }
// The user's chosen effects first, then the rest of the first copies, then any other copy that is switched on.
inline FxOrder effectOrder (const std::vector<int>& rack, const FxValues& p)
{
    FxOrder order;
    std::array<bool, numSlots> used {};
    auto add = [&] (int slot) { if (slot >= 0 && slot < numSlots && ! used[(size_t) slot]) { used[(size_t) slot] = true; order.slots[(size_t) order.count++] = slot; } };
    for (int slot : rack) add (slot);
    for (int k = 0; k < numKinds; ++k) add (k);
    for (int slot = numKinds; slot < numSlots; ++slot)
        if (p[(size_t) slotSwitch (slot)] > 0.5f) add (slot);
    return order;
}

constexpr int numDistTypes = 14;
constexpr int numReverbTypes = 9;
constexpr int numTriggers = 6;   // drum-mode keys: stutter, melt, shred, freeze, robot, feedback

#define GRM_ON(id)   { id, "On", 0, 1, 0, 0, 2 }
#define GRM_K(id, name, def) { id, name, 0, 1, def, 0, 0 }

inline const std::array<Def, numFx>& fxDefs()
{
    static const std::array<Def, numFx> d {{
        GRM_ON ("distOn"), GRM_K ("distDrive", "Drive", 0.4f), { "distType", "Type", 0, numDistTypes - 1, 0, 0, 1 }, GRM_K ("distMix", "Mix", 1),
        GRM_ON ("crushOn"), { "crushBits", "Bits", 1, 16, 8, 0, 0 }, GRM_K ("crushRate", "Downsample", 0.3f), GRM_K ("crushMix", "Mix", 1),
        GRM_ON ("robotOn"), { "robotTune", "Tune", 50, 2000, 220, 300, 0 }, GRM_K ("robotFeed", "Metal", 0.7f), GRM_K ("robotMix", "Mix", 0.6f),
        GRM_ON ("stutOn"), { "stutRate", "Slice", 0, 5, 2, 0, 1 }, { "stutPitch", "Pitch Step", -12, 12, 0, 0, 0 }, GRM_K ("stutMix", "Mix", 1),
        GRM_ON ("shredOn"), GRM_K ("shredSize", "Grain", 0.3f), GRM_K ("shredScatter", "Scatter", 0.6f), GRM_K ("shredMix", "Mix", 0.8f),
        GRM_ON ("meltOn"), { "meltTime", "Time", 0.1f, 4, 1, 1, 0 }, { "meltDir", "Direction", -1, 1, -1, 0, 0 }, GRM_K ("meltMix", "Mix", 1),
        GRM_ON ("ottOn"), GRM_K ("ottDepth", "Depth", 0.5f), GRM_K ("ottGain", "Gain", 0.5f),
        GRM_ON ("chorOn"), { "chorRate", "Rate", 0.05f, 8, 0.6f, 1, 0 }, GRM_K ("chorDepth", "Depth", 0.5f), GRM_K ("chorMix", "Mix", 0.5f),
        GRM_ON ("monOn"), { "monTime", "Time", 0, 5, 2, 0, 1 }, GRM_K ("monFeed", "Feedback", 0.6f), { "monShift", "Shift", -12, 12, 7, 0, 0 }, GRM_K ("monMix", "Mix", 0.5f),
        GRM_ON ("delOn"), { "delTime", "Time", 0, 5, 1, 0, 1 }, GRM_K ("delFeed", "Feedback", 0.35f), GRM_K ("delMix", "Mix", 0.3f),
        GRM_ON ("frzOn"), GRM_K ("frzBlur", "Shimmer", 0.6f), GRM_K ("frzMix", "Mix", 1),
        GRM_ON ("revOn"), GRM_K ("revSize", "Size", 0.6f), GRM_K ("revDamp", "Damp", 0.4f), GRM_K ("revMix", "Mix", 0.25f),
        GRM_ON ("compOn"), { "compThresh", "Threshold", -48, 0, -18, 0, 0 }, { "compRatio", "Ratio", 1, 20, 4, 5, 0 }, { "compGain", "Gain", 0, 24, 4, 0, 0 },
        GRM_ON ("eqOn"), { "eqLow", "Low", -18, 18, 0, 0, 0 }, { "eqMid", "Mid", -18, 18, 0, 0, 0 }, { "eqFreq", "Mid Freq", 200, 6000, 1000, 1000, 0 }, { "eqHigh", "High", -18, 18, 0, 0, 0 },
        GRM_ON ("phsOn"), { "phsRate", "Rate", 0.02f, 8, 0.4f, 1, 0 }, GRM_K ("phsDepth", "Depth", 0.7f), GRM_K ("phsFeed", "Feedback", 0.4f), GRM_K ("phsMix", "Mix", 0.5f),
        GRM_ON ("flgOn"), { "flgRate", "Rate", 0.02f, 8, 0.25f, 1, 0 }, GRM_K ("flgDepth", "Depth", 0.7f), GRM_K ("flgFeed", "Feedback", 0.5f), GRM_K ("flgMix", "Mix", 0.5f),
        { "robotKey", "Keys", 0, 1, 0, 0, 2 },
        { "distTone", "Tone", 0, 1, 1, 0, 0 }, { "distBias", "Bias", -1, 1, 0, 0, 0 }, { "distOut", "Output", -12, 12, 0, 0, 0 },
        { "crushJitter", "Jitter", 0, 1, 0, 0, 0 }, { "stutDecay", "Decay", 0, 1, 0, 0, 0 },
        { "shredRev", "Reverse", 0, 1, 0.5f, 0, 0 }, { "shredOct", "Octave Up", 0, 1, 0.3f, 0, 0 }, { "meltRecover", "Recover", 0.02f, 1, 0.15f, 0.2f, 0 },
        { "ottType", "Type", 0, 1, 0, 0, 1 }, { "ottXLow", "Low Split", 60, 400, 160, 160, 0 }, { "ottXHigh", "High Split", 1000, 8000, 2500, 2500, 0 },
        { "ottTime", "Speed", 0, 1, 0.5f, 0, 0 },
        { "ottLowDepth", "Low Depth", 0, 1, 1, 0, 0 }, { "ottMidDepth", "Mid Depth", 0, 1, 1, 0, 0 }, { "ottHighDepth", "High Depth", 0, 1, 1, 0, 0 },
        { "ottLowLvl", "Low Level", -24, 12, 0, 0, 0 }, { "ottMidLvl", "Mid Level", -24, 12, 0, 0, 0 }, { "ottHighLvl", "High Level", -24, 12, 0, 0, 0 },
        { "compKnee", "Knee", 0, 18, 0, 0, 0 }, { "compAttack", "Attack", 0.1f, 100, 4, 10, 0 }, { "compRelease", "Release", 10, 1000, 120, 150, 0 },
        GRM_K ("compMix", "Mix", 1),
        { "eqLowFreq", "Low Freq", 40, 500, 200, 150, 0 }, { "eqHighFreq", "High Freq", 1500, 16000, 4000, 4000, 0 }, { "eqQ", "Mid Q", 0.3f, 4, 0.71f, 1, 0 },
        { "eqHpf", "High-pass", 20, 600, 20, 100, 0 }, { "eqLpf", "Low-pass", 2000, 20000, 20000, 8000, 0 },
        { "chorVoices", "Voices", 1, 4, 1, 0, 1 }, { "chorDelay", "Delay", 5, 30, 15, 0, 0 }, GRM_K ("chorFeed", "Feedback", 0), GRM_K ("chorWidth", "Width", 0.5f),
        { "phsStages", "Stages", 2, 12, 6, 0, 1 }, { "phsCenter", "Centre", 100, 2000, 200, 400, 0 }, GRM_K ("phsSpread", "Spread", 0.4f),
        { "flgDelay", "Delay", 0.1f, 10, 0.6f, 1.5f, 0 }, { "flgNeg", "Negative", 0, 1, 0, 0, 2 }, GRM_K ("flgWidth", "Width", 0.5f),
        GRM_K ("monTone", "Tone", 0.5f), GRM_K ("monDrive", "Drive", 0.4f), { "monPing", "Ping-pong", 0, 1, 0, 0, 2 },
        { "delSync", "Sync", 0, 1, 1, 0, 2 }, { "delMs", "Time (ms)", 10, 2000, 300, 300, 0 }, { "delPing", "Ping-pong", 0, 1, 0, 0, 2 },
        { "delLow", "Low Cut", 20, 2000, 20, 200, 0 }, { "delHigh", "High Cut", 500, 20000, 20000, 5000, 0 }, GRM_K ("delWobble", "Wobble", 0),
        { "revPre", "Pre-delay", 0, 200, 0, 50, 0 }, { "revLow", "Low Cut", 20, 1000, 20, 150, 0 }, { "revHigh", "High Cut", 1000, 20000, 20000, 6000, 0 },
        GRM_K ("revWidth", "Width", 1),
        GRM_ON ("fltOn"), { "fltType", "Type", 0, numFilterTypes - 1, 0, 0, 1 }, { "fltCutoff", "Cutoff", 20, 20000, 1000, 1000, 0 },
        GRM_K ("fltReso", "Reso", 0.3f), GRM_K ("fltDrive", "Drive", 0), { "fltKey", "Keys", 0, 1, 0, 0, 2 }, GRM_K ("fltMix", "Mix", 1),
        { "revType", "Type", 0, numReverbTypes - 1, 0, 0, 1 },
        GRM_ON ("losOn"), GRM_K ("losLoss", "Loss", 0.5f), GRM_K ("losSpeed", "Speed", 0.5f), { "losBand", "Bandwidth", 1000, 20000, 14000, 8000, 0 },
        GRM_K ("losSwirl", "Swirl", 0.3f), GRM_K ("losPacket", "Packets", 0), GRM_K ("losChaos", "Chaos", 0), { "losGain", "Gain", -12, 12, 0, 0, 0 }, GRM_K ("losMix", "Mix", 1),
        GRM_ON ("resOn"), { "resChord", "Chord", 0, 6, 0, 0, 1 }, { "resTune", "Tune", 50, 2000, 220, 300, 0 }, GRM_K ("resDecay", "Decay", 0.7f),
        GRM_K ("resDamp", "Damp", 0.3f), GRM_K ("resSpread", "Spread", 0.2f), { "resKey", "Keys", 0, 1, 0, 0, 2 }, GRM_K ("resMix", "Mix", 0.5f),
        GRM_ON ("fmtOn"), { "fmtShift", "Shift", -12, 12, 5, 0, 0 }, GRM_K ("fmtSmooth", "Smooth", 0.4f), GRM_K ("fmtWhisper", "Whisper", 0),
        GRM_K ("fmtBoost", "Sharpen", 0), GRM_K ("fmtMix", "Mix", 1) }};
    return d;
}
#undef GRM_ON
#undef GRM_K

inline double fxBeats (int i)
{
    static constexpr double b[] = { 1.0, 0.75, 0.5, 0.25, 1.0 / 3.0, 0.125 };
    return b[std::clamp (i, 0, 5)];
}

struct Line      // stereo-free circular buffer with interpolated reads
{
    std::vector<float> d;
    int w = 0;
    void resize (int n) { d.assign ((size_t) n, 0.0f); w = 0; }
    void clear() { std::fill (d.begin(), d.end(), 0.0f); w = 0; }
    void push (float x) { d[(size_t) w] = x; if (++w >= (int) d.size()) w = 0; }
    float ago (double samples) const
    {
        const int n = (int) d.size();
        double r = w - std::clamp (samples, 1.0, (double) n - 2.0);
        if (r < 0) r += n;
        const int i = (int) r;
        const float f = (float) (r - i);
        return d[(size_t) i] + f * (d[(size_t) ((i + 1) % n)] - d[(size_t) i]);
    }
};

// Delay-line pitch shifter: two crossfaded taps.
struct Shifter
{
    Line line;
    double phase = 0;
    void prepare (double sr) { line.resize ((int) (sr * 0.2)); phase = 0; }
    void clear() { line.clear(); phase = 0; }
    float tick (float x, float semitones, double sr)
    {
        line.push (x);
        const double window = sr * 0.06, ratio = std::exp2 (semitones / 12.0);
        phase += (1.0 - ratio) / window;
        phase -= std::floor (phase);
        const double other = phase + 0.5 - std::floor (phase + 0.5);
        const float g = (float) std::sin (pi * phase), h = (float) std::sin (pi * other);
        return line.ago (1.0 + phase * window) * g * g + line.ago (1.0 + other * window) * h * h;
    }
};

// Reverb with nine characters. Hall is the original algorithm, so older presets sound the same.
struct Reverb
{
    struct Comb { Line line; float store = 0; int length = 1; };
    std::array<std::array<Comb, 6>, 2> combs;
    std::array<std::array<Line, 3>, 2> passes;
    std::array<std::array<int, 3>, 2> passLength {};
    // Extras for the special types.
    std::array<Shifter, 2> shimmer;
    std::array<Line, 2> backwards, spring;
    std::array<std::array<float, 8>, 2> springZ {};
    std::array<float, 2> springLp {}, lastWet {};
    float gate = 0, gateEnv = 0;
    int hold = 0, chunk = 0;
    double sr = 44100.0;

    struct Spec { float scale, base, range, damp, apGain, level; };
    static Spec spec (int type)
    {
        switch (type)
        {
            case 1:  return { 0.34f, 0.66f, 0.22f, 1.0f, 0.5f, 1.2f };      // room
            case 2:  return { 0.55f, 0.78f, 0.19f, 0.35f, 0.72f, 1.0f };    // plate
            case 4:  return { 1.0f, 0.74f, 0.24f, 0.8f, 0.5f, 1.0f };       // shimmer
            case 5:  return { 0.9f, 0.76f, 0.2f, 0.8f, 0.5f, 1.4f };        // reverse
            case 6:  return { 0.7f, 0.8f, 0.17f, 0.6f, 0.55f, 1.4f };       // gated
            case 7:  return { 1.0f, 0.9996f, 0.0f, 0.12f, 0.5f, 0.55f };    // infinite
            case 8:  return { 1.6f, 0.84f, 0.155f, 0.7f, 0.6f, 1.0f };      // cathedral
            default: return { 1.0f, 0.7f, 0.28f, 1.0f, 0.5f, 1.0f };        // hall (and spring, which uses its own loop)
        }
    }

    void prepare (double newRate)
    {
        sr = newRate;
        static constexpr int c[] = { 1116, 1188, 1277, 1356, 1422, 1491 }, a[] = { 556, 441, 341 };
        for (int ch = 0; ch < 2; ++ch)
        {
            for (int i = 0; i < 6; ++i)
            {
                auto& comb = combs[(size_t) ch][(size_t) i];
                comb.length = (int) ((c[i] + ch * 23) * sr / 44100.0);
                comb.line.resize ((int) (comb.length * 1.65) + 4);
                comb.store = 0;
            }
            for (int i = 0; i < 3; ++i)
            {
                passLength[(size_t) ch][(size_t) i] = (int) ((a[i] + ch * 23) * sr / 44100.0);
                passes[(size_t) ch][(size_t) i].resize (passLength[(size_t) ch][(size_t) i] + 4);
            }
            shimmer[(size_t) ch].prepare (sr);
            backwards[(size_t) ch].resize ((int) (sr * 1.7));
            spring[(size_t) ch].resize ((int) (sr * 0.06));
        }
    }
    void clear()
    {
        for (auto& ch : combs) for (auto& c : ch) { c.line.clear(); c.store = 0; }
        for (auto& ch : passes) for (auto& p : ch) p.clear();
        for (int ch = 0; ch < 2; ++ch)
        {
            shimmer[(size_t) ch].clear(); backwards[(size_t) ch].clear(); spring[(size_t) ch].clear();
            springZ[(size_t) ch].fill (0.0f); springLp[(size_t) ch] = lastWet[(size_t) ch] = 0;
        }
        gate = gateEnv = 0; hold = chunk = 0;
    }

    float tick (int ch, float x, float size, float damp, int type = 0)
    {
        if (type == 3) return springTick (ch, x, size, damp);
        const Spec s = spec (type);
        float in = x;
        if (type == 4) in += shimmer[(size_t) ch].tick (lastWet[(size_t) ch], 12.0f, sr) * 0.45f;
        if (type == 5)      // feed the reverb the last chunk of sound played backwards, so tails swell up into the note
        {
            const int length = std::max (64, (int) (sr * (0.15 + 0.5 * size)));
            auto& line = backwards[(size_t) ch];
            line.push (x);
            if (ch == 0) chunk = (chunk + 1) % length;
            const float fade = std::sin ((float) pi * (float) chunk / (float) length);
            in = line.ago (2.0 * chunk + 1.0) * fade * fade;
        }
        const float g = type == 7 ? s.base : s.base + s.range * size;
        const float d = damp * 0.6f * s.damp;
        float out = 0;
        for (auto& c : combs[(size_t) ch])
        {
            const float y = c.line.ago ((double) c.length * s.scale);
            c.store = y * (1.0f - d) + c.store * d;
            float v = in * 0.12f + c.store * g;
            if (type == 7) v = std::tanh (v);
            c.line.push (v);
            out += y;
        }
        for (int i = 0; i < 3; ++i)
        {
            auto& line = passes[(size_t) ch][(size_t) i];
            const float dd = line.ago ((double) passLength[(size_t) ch][(size_t) i] * std::clamp ((double) s.scale, 0.3, 1.0));
            line.push (out + dd * s.apGain);
            out = dd - out;
        }
        lastWet[(size_t) ch] = std::clamp (out, -2.0f, 2.0f);
        if (type == 6)      // gated: open while there is sound, then shut quickly
        {
            if (ch == 0)
            {
                const float level = std::abs (x);
                gateEnv = std::max (level, gateEnv * 0.9995f);
                if (gateEnv > 0.02f) hold = (int) (sr * (0.08 + 0.35 * size));
                else if (hold > 0) --hold;
                gate += ((hold > 0 ? 1.0f : 0.0f) - gate) * (hold > 0 ? 0.01f : 0.004f);
            }
            out *= gate;
        }
        return out * s.level;
    }

    // A short loop with a chain of all-pass filters in it: the "boing" of a spring tank.
    float springTick (int ch, float x, float size, float damp)
    {
        auto& line = spring[(size_t) ch];
        auto& z = springZ[(size_t) ch];
        float y = line.ago (sr * (0.028 + ch * 0.0023));
        for (int i = 0; i < 8; ++i) { const float o = 0.62f * y + z[(size_t) i]; z[(size_t) i] = y - 0.62f * o; y = o; }
        springLp[(size_t) ch] += (1.0f - 0.85f * damp) * (y - springLp[(size_t) ch]);
        line.push (std::tanh (x * 0.5f + springLp[(size_t) ch] * (0.5f + 0.45f * size)));
        return y * 1.3f;
    }
};

// Spectral freeze: holds the magnitudes of one instant and replays them with moving phases.
struct Freeze
{
    static constexpr int n = 2048, hop = 512;
    std::vector<float> history = std::vector<float> (n, 0.0f), output = std::vector<float> (n, 0.0f), magnitude = std::vector<float> (n / 2 + 1, 0.0f),
                       angle = std::vector<float> (n / 2 + 1, 0.0f);
    std::vector<std::complex<float>> work = std::vector<std::complex<float>> (n);
    int pos = 0, since = 0, loud = 0;
    bool frozen = false;
    uint32_t rng = 777;

    void clear()
    {
        std::fill (history.begin(), history.end(), 0.0f);
        std::fill (output.begin(), output.end(), 0.0f);
        pos = since = loud = 0;
        frozen = false;
        rng = 777;
    }
    static float window (int i) { return 0.5f - 0.5f * std::cos (2.0f * (float) pi * (float) i / n); }

    float tick (float x, bool hold, float shimmer)
    {
        if (! hold) frozen = false;
        if (! frozen)
        {
            history[(size_t) pos] = x;
            loud = std::abs (x) > 0.003f ? std::min (loud + 1, n) : std::max (loud - 1, 0);
        }
        // If switched on during silence, wait for a sound before capturing it.
        if (hold && ! frozen && loud >= n / 4)
        {
            for (int i = 0; i < n; ++i) work[(size_t) i] = history[(size_t) ((pos + 1 + i) % n)] * window (i);
            fft (work.data(), n, false);
            for (int k = 0; k <= n / 2; ++k) { magnitude[(size_t) k] = std::abs (work[(size_t) k]); angle[(size_t) k] = std::arg (work[(size_t) k]); }
            std::fill (output.begin(), output.end(), 0.0f);
            frozen = true;
            since = hop;
        }
        if (frozen && since >= hop)
        {
            since = 0;
            for (int k = 0; k <= n / 2; ++k)
            {
                rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
                angle[(size_t) k] += 2.0f * (float) pi * (float) k * hop / n + shimmer * ((float) (rng >> 8) / 16777216.0f - 0.5f) * 3.0f;
                work[(size_t) k] = std::polar (magnitude[(size_t) k], angle[(size_t) k]);
                if (k > 0 && k < n / 2) work[(size_t) (n - k)] = std::conj (work[(size_t) k]);
            }
            fft (work.data(), n, true);
            for (int i = 0; i < n; ++i) output[(size_t) ((pos + i) % n)] += work[(size_t) i].real() * window (i) * (0.67f / n);
        }
        const float y = frozen ? output[(size_t) pos] : x;
        output[(size_t) pos] = 0.0f;
        pos = (pos + 1) % n;
        ++since;
        return y;
    }
};

// Overlap-add spectral processing: 1024-point frames every 256 samples. The output lags the input by one frame.
struct Stft
{
    static constexpr int n = 1024, hop = 256, bins = n / 2 + 1;
    std::vector<float> history = std::vector<float> (n, 0.0f), output = std::vector<float> (n, 0.0f);
    std::vector<std::complex<float>> work = std::vector<std::complex<float>> (n);
    std::vector<float> win = std::vector<float> (n, 0.0f);
    int pos = 0, since = 0;
    Stft() { for (int i = 0; i < n; ++i) win[(size_t) i] = 0.5f - 0.5f * std::cos (2.0f * (float) pi * (float) i / n); }
    void clear() { std::fill (history.begin(), history.end(), 0.0f); std::fill (output.begin(), output.end(), 0.0f); pos = since = 0; }

    // "frame" gets the spectrum (bins 0..n/2 valid) and changes it in place.
    template <typename Fn> float tick (float x, Fn&& frame)
    {
        history[(size_t) pos] = x;
        const float y = output[(size_t) pos];
        output[(size_t) pos] = 0.0f;
        if (++since >= hop)
        {
            since = 0;
            for (int i = 0; i < n; ++i) work[(size_t) i] = history[(size_t) ((pos + 1 + i) % n)] * win[(size_t) i];
            fft (work.data(), n, false);
            frame (work.data());
            for (int k = 1; k < n / 2; ++k) work[(size_t) (n - k)] = std::conj (work[(size_t) k]);
            work[0] = work[0].real();
            work[(size_t) n / 2] = work[(size_t) n / 2].real();
            fft (work.data(), n, true);
            for (int i = 0; i < n; ++i) output[(size_t) ((pos + 1 + i) % n)] += work[(size_t) i].real() * win[(size_t) i] * (2.0f / 3.0f / n);
        }
        pos = (pos + 1) % n;
        return y;
    }
};

// Low-bitrate artefacts in the spirit of a bad codec: quiet bins are dropped, loud ones are rounded, the choice is
// only refreshed every so often, and whole frames can go missing.
struct Lossy
{
    static constexpr int bands = 16;
    Stft stft;
    Line dry;
    std::array<bool, Stft::bins> keep {};
    std::array<float, Stft::bins> last {};
    std::array<float, bands> before {}, after {};
    int frames = 0;
    uint32_t rng = 2463534242u;
    bool dropped = false;

    void prepare() { dry.resize (Stft::n + 8); }
    void clear() { stft.clear(); dry.clear(); keep.fill (true); last.fill (0.0f); before.fill (0.0f); after.fill (0.0f); frames = 0; dropped = false; }
    float random() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return (float) (rng >> 8) / 16777216.0f; }
    static int bandOf (int bin) { return std::clamp ((int) (std::log2 ((float) bin + 1.0f) * 1.6f) , 0, bands - 1); }

    // Returns the processed sound; "delayed" is the dry sound lined up with it.
    float tick (float x, float& delayed, const float* p, double sr)
    {
        dry.push (x);
        delayed = dry.ago (Stft::n + 1);
        return stft.tick (x, [&] (std::complex<float>* s) { frame (s, p, sr); });
    }

    void frame (std::complex<float>* s, const float* p, double sr)
    {
        const float loss = p[xLosLoss], swirl = p[xLosSwirl], chaos = p[xLosChaos], gain = std::pow (10.0f, p[xLosGain] / 20.0f);
        const int refresh = 1 + (int) ((1.0f - p[xLosSpeed]) * (1.0f - p[xLosSpeed]) * 14.0f);
        const int top = (int) std::min ((double) Stft::bins - 1, (double) p[xLosBand] / sr * Stft::n);
        std::array<float, Stft::bins> mag;
        float peak = 1.0e-9f;
        for (int k = 0; k < Stft::bins; ++k) { mag[(size_t) k] = std::abs (s[k]); peak = std::max (peak, mag[(size_t) k]); }

        std::array<float, bands> level {};
        for (int k = 0; k < Stft::bins; ++k) level[(size_t) bandOf (k)] = std::max (level[(size_t) bandOf (k)], mag[(size_t) k]);
        for (int b = 0; b < bands; ++b) before[(size_t) b] = std::clamp (1.0f + std::log10 (level[(size_t) b] / 40.0f + 1.0e-6f) / 3.0f, 0.0f, 1.0f);

        if (frames++ % refresh == 0)
        {
            const float jitter = chaos * 24.0f * (random() - 0.5f) * 2.0f;
            const float thr = peak * std::pow (10.0f, (-100.0f + 90.0f * loss + jitter) / 20.0f);
            for (int k = 0; k < Stft::bins; ++k) keep[(size_t) k] = mag[(size_t) k] > thr && k <= top;
        }
        dropped = random() < p[xLosPacket] * 0.5f;
        const bool repeat = dropped && random() < 0.5f;
        const float step = std::max (0.0f, loss - 0.25f) * 16.0f;
        const float phaseLevels = loss > 0.5f ? std::max (3.0f, 64.0f * (1.0f - loss) * 2.0f) : 0.0f;
        std::array<float, bands> kept {};

        for (int k = 0; k < Stft::bins; ++k)
        {
            float m = repeat ? last[(size_t) k] : mag[(size_t) k], ph = std::arg (s[k]);
            if (! keep[(size_t) k] || (dropped && ! repeat) || k > top) m = 0.0f;
            else if (step > 0.01f && m > 1.0e-9f)
            {
                const float db = 20.0f * std::log10 (m / peak);
                m = peak * std::pow (10.0f, std::round (db / step) * step / 20.0f);
            }
            if (m > 0.0f)
            {
                if (swirl > 0.0f) ph += swirl * (random() - 0.5f) * 5.0f;
                if (phaseLevels > 0.0f) ph = std::round (ph * phaseLevels / (2.0f * (float) pi)) * 2.0f * (float) pi / phaseLevels;
            }
            if (! repeat) last[(size_t) k] = keep[(size_t) k] ? mag[(size_t) k] : 0.0f;
            kept[(size_t) bandOf (k)] = std::max (kept[(size_t) bandOf (k)], m);
            s[k] = std::polar (m * gain, ph);
        }
        for (int b = 0; b < bands; ++b) after[(size_t) b] = std::clamp (1.0f + std::log10 (kept[(size_t) b] / 40.0f + 1.0e-6f) / 3.0f, 0.0f, 1.0f);
    }
};

// Formant shifter: split the spectrum into its smooth outline (the vowel) and the detail inside it (the voice),
// move the outline up or down, and put the two back together.
struct Formant
{
    Stft stft;
    Line dry;
    uint32_t rng = 88172645u;
    std::array<float, Stft::bins> mag {}, env {}, warped {};
    std::array<float, Stft::bins + 1> sum {};

    void prepare() { dry.resize (Stft::n + 8); }
    void clear() { stft.clear(); dry.clear(); }
    float random() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return (float) (rng >> 8) / 16777216.0f; }

    float tick (float x, float& delayed, const float* p)
    {
        dry.push (x);
        delayed = dry.ago (Stft::n + 1);
        return stft.tick (x, [&] (std::complex<float>* s) { frame (s, p); });
    }
    void frame (std::complex<float>* s, const float* p)
    {
        const float ratio = std::exp2 (p[xFmtShift] / 12.0f), whisper = p[xFmtWhisper], sharpen = p[xFmtBoost];
        const int width = 2 + (int) (p[xFmtSmooth] * 28.0f);
        sum[0] = 0;
        for (int k = 0; k < Stft::bins; ++k) { mag[(size_t) k] = std::abs (s[k]); sum[(size_t) k + 1] = sum[(size_t) k] + mag[(size_t) k] * mag[(size_t) k]; }
        float top = 1.0e-9f;
        for (int k = 0; k < Stft::bins; ++k)
        {
            const int a = std::max (0, k - width), b = std::min (Stft::bins, k + width + 1);
            env[(size_t) k] = std::sqrt ((sum[(size_t) b] - sum[(size_t) a]) / (float) (b - a)) + 1.0e-7f;
            top = std::max (top, env[(size_t) k]);
        }
        for (int k = 0; k < Stft::bins; ++k)
        {
            const float at = (float) k / ratio;
            const int i = std::min ((int) at, Stft::bins - 2);
            const float f = std::clamp (at - (float) i, 0.0f, 1.0f);
            float e = at >= (float) Stft::bins - 1 ? 0.0f : env[(size_t) i] + f * (env[(size_t) i + 1] - env[(size_t) i]);
            if (sharpen > 0.01f) e = top * std::pow (e / top, 1.0f + sharpen * 1.5f);
            warped[(size_t) k] = e;
        }
        for (int k = 0; k < Stft::bins; ++k)
        {
            float ph = std::arg (s[k]);
            if (whisper > 0.0f) ph += whisper * (random() - 0.5f) * 2.0f * (float) pi;
            s[k] = std::polar (mag[(size_t) k] / env[(size_t) k] * warped[(size_t) k], ph);
        }
    }
};

// Shapes shared by the sound and the pictures on the screen.
inline const char* distName (int i)
{
    static const char* n[] = { "Soft", "Hard", "Fold", "Tube", "Rectify", "Fuzz", "Triangle", "Chebyshev", "Digital", "Tape", "Diode", "Sigmoid", "Stairs", "Ring Sat" };
    return n[std::clamp (i, 0, numDistTypes - 1)];
}
inline float distShape (int type, float in)
{
    switch (type)
    {
        case 1:  return std::clamp (in, -0.8f, 0.8f);
        case 2:  return std::sin (in);
        case 3:  return std::tanh (in + 0.35f) - 0.336f;                                   // tube: uneven top and bottom
        case 4:  return std::tanh (std::abs (in)) * 1.2f - 0.45f;                           // full-wave rectifier
        case 5:  return (in < 0 ? -1.0f : 1.0f) * (1.0f - std::exp (-2.5f * std::abs (in)));   // fuzz
        case 6:  { const float t = in * 0.25f + 0.25f; const float f = std::abs (t - std::floor (t + 0.5f)); return 4.0f * f - 1.0f; }   // triangle fold
        case 7:  { const float c = std::clamp (in * 0.5f, -1.0f, 1.0f); return 0.5f * (4.0f * c * c * c - 3.0f * c) + 0.5f * c; }       // chebyshev
        case 8:  { const int v = (int) (std::clamp (in * 0.5f, -1.0f, 1.0f) * 16000.0f); return (float) (v ^ 0x1555) / 16000.0f * 0.5f; }  // bit mangler
        case 9:  return std::tanh (in * 0.8f + 0.12f * in * in) * 0.9f - 0.05f * in * std::exp (-in * in);                                // tape
        case 10: return in >= 0 ? 1.0f - std::exp (-1.6f * in) : -0.35f * (1.0f - std::exp (1.2f * in));                                   // diode
        case 11: return in / std::sqrt (1.0f + in * in);
        case 12: { const float q = std::round (in * 3.0f) / 3.0f; return 0.6f * q + 0.4f * std::tanh (in); }                              // stairs
        case 13: return std::tanh (in + 0.6f * std::sin (3.0f * in));
        default: return std::tanh (in);
    }
}

// Equalizer response in dB at one frequency.
inline float eqResponseDb (const float* p, float hz, double sr = 48000.0)
{
    using C = std::complex<double>;
    const double w = 2.0 * pi * hz / sr;
    const C z1 = std::polar (1.0, -w);
    auto pole = [&] (double f) { return 1.0 - std::exp (-2.0 * pi * std::min (f, sr * 0.45) / sr); };
    auto lowpass = [&] (double a) { return a / (1.0 - (1.0 - a) * z1); };
    auto gain = [&] (int i) { return std::pow (10.0, p[i] / 20.0) - 1.0; };
    const C s (0.0, hz / std::max (50.0f, p[xEqFreq]));
    const double k = 1.0 / std::clamp (p[xEqQ], 0.3f, 4.0f);
    C h = 1.0 + gain (xEqLow) * lowpass (pole (p[xEqLowFreq])) + gain (xEqHigh) * (1.0 - lowpass (pole (p[xEqHighFreq]))) + gain (xEqMid) * (k * s / (1.0 + k * s + s * s));
    if (p[xEqHpf] > 21.0f) { const C hp = 1.0 - lowpass (pole (p[xEqHpf])); h *= hp * hp; }
    if (p[xEqLpf] < 19500.0f) { const C lp = lowpass (pole (p[xEqLpf])); h *= lp * lp; }
    return (float) (20.0 * std::log10 (std::max (1.0e-4, std::abs (h))));
}

// Compressor: output level for an input level, both in dB.
inline float compOutDb (const float* p, float inDb)
{
    float over = inDb - p[xCompThresh];
    const float knee = p[xCompKnee];
    if (knee > 0.01f) over = over < -knee * 0.5f ? 0.0f : over > knee * 0.5f ? over : (over + knee * 0.5f) * (over + knee * 0.5f) / (2.0f * knee);
    else over = std::max (0.0f, over);
    return inDb + p[xCompGain] - over * (1.0f - 1.0f / p[xCompRatio]);
}

class EffectUnit
{
public:
    uint32_t seed = 0x9137u;
    bool ready = false;

    void prepare (double newRate)
    {
        sr = newRate;
        for (int c = 0; c < 2; ++c)
        {
            robot[c].resize ((int) (sr * 0.05));
            stutter[c].resize ((int) (sr * 2.0));
            shred[c].resize ((int) (sr * 2.0));
            melt[c].resize ((int) (sr * 6.0));
            chorus[c].resize ((int) (sr * 0.06));
            flanger[c].resize ((int) (sr * 0.02));
            monster[c].resize ((int) (sr * 3.0));
            delay[c].resize ((int) (sr * 3.0));
            sendDelay[c].resize ((int) (sr * 3.0));
            shifter[c].prepare (sr);
            revPre[c].resize ((int) (sr * 0.25));
            slice[c].assign ((size_t) sliceSize, 0.0f);
            for (auto& l : resLine[c]) l.resize ((int) (sr * 0.05) + 4);
            lossy[c].prepare(); formant[c].prepare();
        }
        ready = true;
        reverb.prepare (sr);
        sendReverb.prepare (sr);
        reset();
    }

    void reset()
    {
        for (int c = 0; c < 2; ++c)
        {
            for (auto* l : { &robot[c], &stutter[c], &shred[c], &melt[c], &chorus[c], &monster[c], &delay[c], &sendDelay[c], &revPre[c] }) l->clear();
            distLp[c] = distDcX[c] = distDcY[c] = chorusFb[c] = 0;
            for (auto& z : eqCut[c]) z = 0;
            delayFilter[c][0] = delayFilter[c][1] = revFilter[c][0] = revFilter[c][1] = 0;
            filt[c].reset();
            shifter[c].clear();
            freeze[c].clear();
            crushHeld[c] = 0; monsterTone[c] = 0;
            for (int b = 0; b < 3; ++b) ottEnv[c][b] = 0;
            split[c][0] = split[c][1] = 0;
            for (auto& l : resLine[c]) l.clear();
            for (auto& z : resLp[c]) z = 0;
            lossy[c].clear(); formant[c].clear();
        }
        reverb.clear();
        sendReverb.clear();
        crushCount = 0; chorusPhase = 0;
        stutCount = shredCount = meltCount = 0;
        stutActive = meltActive = meltOldActive = false;
        rng = seed;
        delayNow = monsterNow = 0;
        for (int c = 0; c < 2; ++c)
        {
            flanger[c].clear(); eqLow[c] = eqHigh[c] = 0; eqMidFilter[c] = {}; phaserLast[c] = 0;
            for (auto& s : phaser[c]) s = 0;
        }
        compEnv = 0; phaserPhase = flangerPhase = 0;
        seenNotes = 0; idle = 0; armed = true;
    }

    // Playback stopped: drop anything that would otherwise loop forever.
    void stop()
    {
        for (int c = 0; c < 2; ++c) { stutter[c].clear(); shred[c].clear(); melt[c].clear(); freeze[c].clear(); }
        stutActive = meltActive = meltOldActive = false;
        stutCount = shredCount = meltCount = 0;
        armed = false;           // loops wait for the next note
    }

    // Forget one effect's past, for a copy that is being added again.
    void clearKind (int kind)
    {
        for (int c = 0; c < 2; ++c)
            switch (kind)
            {
                case kDist: distLp[c] = 0; distDcX[c] = distDcY[c] = 0; break;
                case kCrush: crushHeld[c] = 0; break;
                case kRobot: robot[c].clear(); break;
                case kStutter: stutter[c].clear(); stutActive = false; stutCount = 0; break;
                case kShred: shred[c].clear(); shredCount = 0; break;
                case kMelt: melt[c].clear(); meltActive = meltOldActive = false; meltCount = 0; break;
                case kOtt: for (int b = 0; b < 3; ++b) ottEnv[c][b] = 0; split[c][0] = split[c][1] = 0; break;
                case kComp: compEnv = 0; break;
                case kEq: eqLow[c] = eqHigh[c] = 0; eqMidFilter[c] = {}; for (auto& z : eqCut[c]) z = 0; break;
                case kChorus: chorus[c].clear(); chorusFb[c] = 0; break;
                case kPhaser: phaserLast[c] = 0; for (auto& z : phaser[c]) z = 0; break;
                case kFlanger: flanger[c].clear(); break;
                case kMonster: monster[c].clear(); shifter[c].clear(); monsterTone[c] = 0; break;
                case kDelay: delay[c].clear(); delayFilter[c][0] = delayFilter[c][1] = 0; break;
                case kFreeze: freeze[c].clear(); break;
                case kReverb: revPre[c].clear(); revFilter[c][0] = revFilter[c][1] = 0; if (c == 0) reverb.clear(); break;
                case kFilter: filt[c].reset(); break;
                case kLossy: lossy[c].clear(); break;
                case kResonator: for (auto& l : resLine[c]) l.clear(); for (auto& z : resLp[c]) z = 0; break;
                case kFormant: formant[c].clear(); break;
                default: break;
            }
    }

    // Called once per block with this copy's settings.
    template <typename BankType>
    void begin (const float* settings, double bpm, int held_, uint64_t notes, bool sounding, int n, const BankType& bank)
    {
        p = settings;
        triggers = held_;
        beat = sr * 60.0 / std::max (20.0, bpm);
        delayTarget = std::min (p[xDelSync] > 0.5f ? beat * fxBeats ((int) p[xDelTime]) : sr * 0.001 * p[xDelMs], sr * 2.9);
        monsterTarget = std::min (beat * fxBeats ((int) p[xMonTime]), sr * 2.9);
        newNote = notes != seenNotes;
        seenNotes = notes;
        if (newNote)        // loops grab the new note
        {
            armed = true;
            stutCount = 0;
            for (auto& f : freeze) { f.frozen = false; f.loud = 0; }
        }
        idle = sounding ? 0 : std::min (idle + n, 1 << 29);
        if (delayNow <= 0) delayNow = delayTarget;
        if (monsterNow <= 0) monsterNow = monsterTarget;

        // Filter coefficients that only change with the knobs.
        auto pole = [&] (double hz) { return (float) (1.0 - std::exp (-2.0 * pi * std::clamp (hz, 5.0, sr * 0.45) / sr)); };
        toneA = pole (400.0 * std::pow (50.0, (double) p[xDistTone]));
        ottLoA = pole (p[xOttXLow]);
        ottHiA = pole (p[xOttXHigh]);
        const double speed = std::pow (4.0, 1.0 - 2.0 * p[xOttTime]);
        ottAtk = (float) (0.02 * speed);
        ottRel = (float) (0.0004 * speed);
        ottLevel[0] = std::pow (10.0f, p[xOttLowLvl] / 20.0f);
        ottLevel[1] = std::pow (10.0f, p[xOttMidLvl] / 20.0f);
        ottLevel[2] = std::pow (10.0f, p[xOttHighLvl] / 20.0f);
        compAtk = (float) (1.0 - std::exp (-1.0 / (sr * 0.001 * std::max (0.05f, p[xCompAttack]))));
        compRel = (float) (1.0 - std::exp (-1.0 / (sr * 0.001 * std::max (5.0f, p[xCompRelease]))));
        eqLowA = pole (p[xEqLowFreq]);
        eqHighA = pole (p[xEqHighFreq]);
        eqHpA = pole (p[xEqHpf]);
        eqLpA = pole (p[xEqLpf]);
        eqK = 1.0f / std::clamp (p[xEqQ], 0.3f, 4.0f);
        eqG = (float) std::tan (pi * std::min ((double) p[xEqFreq], sr * 0.45) / sr);
        delayLoA = pole (p[xDelLow]);
        delayHiA = pole (p[xDelHigh]);
        revLoA = pole (p[xRevLow]);
        revHiA = pole (p[xRevHigh]);
        if (p[xFltOn] > 0.5f)
            for (auto& f : filt) f.set ((int) p[xFltType], p[xFltCutoff], p[xFltReso], (float) sr, bank);
    }
    void glide()
    {
        delayNow += 0.0008 * (delayTarget - delayNow);
        monsterNow += 0.0008 * (monsterTarget - monsterNow);
    }
    void endSample() { newNote = false; }

    // What the meters on the screen show. Written once per block, read by the interface.
    void publish()
    {
        for (int b = 0; b < 3; ++b) { meter[(size_t) b].store (ottGainNow[b], std::memory_order_relaxed); meter[(size_t) b + 3].store (ottEnv[0][b], std::memory_order_relaxed); }
        meter[6].store (compReduction, std::memory_order_relaxed);
        meter[7].store (compEnv, std::memory_order_relaxed);
        for (int b = 0; b < Lossy::bands; ++b) { meter[(size_t) (8 + b)].store (lossy[0].before[(size_t) b], std::memory_order_relaxed); meter[(size_t) (24 + b)].store (lossy[0].after[(size_t) b], std::memory_order_relaxed); }
    }
    std::array<std::atomic<float>, 40> meter {};

    // What the drum pads send to delay and reverb, fed into the chain so trigger effects catch it too.
    void sends (float* x, float dl, float dr, float vl, float vr)
    {
        for (int c = 0; c < 2; ++c)
        {
            const float d = sendDelay[c].ago (delayNow);
            sendDelay[c].push ((c == 0 ? dl : dr) + d * p[xDelFeed]);
            x[c] += d + sendReverb.tick (c, c == 0 ? vl : vr, p[xRevSize], p[xRevDamp]);
        }
    }

    void step (int kind, float (&x)[2])
    {
        auto on = [&] (int param, int trigger) { return p[param] > 0.5f || (trigger >= 0 && (triggers & (1 << trigger))); };
        switch (kind)
        {
            case kDist:
            {
            if (on (xDistOn, -1))
            {
                const float g = 1.0f + 20.0f * p[xDistDrive], out = std::pow (10.0f, p[xDistOut] / 20.0f);
                const int type = (int) p[xDistType];
                for (int c = 0; c < 2; ++c)
                {
                    const float in = x[c] * g + p[xDistBias] * 0.6f;
                    const float y = distShape (type, in);
                    // Take out any steady offset that bias or rectifying adds, then roll off the top.
                    const float dc = y - distDcX[c] + 0.995f * distDcY[c];
                    distDcX[c] = y; distDcY[c] = dc;
                    distLp[c] += toneA * (dc - distLp[c]);
                    x[c] += p[xDistMix] * (distLp[c] * 0.8f * out - x[c]);
                }
            }
            } break;
            case kCrush:
            {
            const bool crush = on (xCrushOn, -1);
            if (crush)
            {
                crushCount += 1.0f;
                if (crushCount >= crushNext)
                {
                    crushCount = 0;
                    crushNext = (1.0f + p[xCrushRate] * 40.0f) * (1.0f + p[xCrushJitter] * 1.6f * (random() - 0.5f));
                    const float q = std::exp2 (p[xCrushBits] - 1.0f);
                    for (int c = 0; c < 2; ++c) crushHeld[c] = std::round (x[c] * q) / q;
                }
                for (int c = 0; c < 2; ++c) x[c] += p[xCrushMix] * (crushHeld[c] - x[c]);
            }
            } break;
            case kRobot:
            {
            const bool rob = on (xRobotOn, 4);
            if (rob)
                for (int c = 0; c < 2; ++c)
                {
                    const float d = robot[c].ago (sr / p[xRobotTune] * (c == 0 ? 1.0 : 1.01));
                    robot[c].push (std::clamp (x[c] + d * p[xRobotFeed] * 0.97f, -4.0f, 4.0f));
                    x[c] += p[xRobotMix] * ((x[c] - d) * 0.6f - x[c]);
                }
            } break;
            case kStutter:
            {
            const bool stut = on (xStutOn, 0);
            // Stutter: record always, and while engaged loop the slice captured at the start.
            {
                const int length = (int) std::clamp (beat * fxBeats ((int) p[xStutRate]) * 0.5, 64.0, sr * 0.95);
                if (stut && ! stutActive) { stutActive = true; stutCount = 0; }
                if (! stut && stutActive) stutActive = false;
                if (stutActive && stutCount >= length && idle < sr)
                {
                    const int repeat = stutCount / length;
                    const double speed = std::exp2 (p[xStutPitch] * std::min (repeat, 8) / 12.0);
                    const double at = std::fmod ((stutCount % length) * speed, (double) length);
                    const float fade = (float) std::min ({ 1.0, at / 96.0, (length - at) / 96.0 });
                    const float level = std::pow (1.0f - 0.4f * p[xStutDecay], (float) std::min (repeat, 24));
                    for (int c = 0; c < 2; ++c)
                        x[c] += p[xStutMix] * (held (c, at, length) * fade * level - x[c]);
                }
                else if (stutActive && stutCount < sliceSize)
                    for (int c = 0; c < 2; ++c) slice[c][(size_t) stutCount] = x[c];
                for (int c = 0; c < 2; ++c) stutter[c].push (x[c]);
                if (stutActive) ++stutCount;
            }
            } break;
            case kShred:
            {
            const bool shr = on (xShredOn, 2);
            // Shred: grains from the recent past, some reversed or an octave up.
            {
                for (int c = 0; c < 2; ++c) shred[c].push (x[c]);
                const int grain = (int) (sr * (0.02 + 0.2 * p[xShredSize]));
                if (shredCount >= grain)
                {
                    shredCount = 0;
                    shredBack = 1 + (int) (random() * p[xShredScatter] * 6.0f);
                    shredReverse = random() < p[xShredScatter] * p[xShredRev];
                    shredOctave = random() < p[xShredScatter] * p[xShredOct];
                }
                if (shr)
                {
                    const double start = (double) grain * shredBack + shredCount;
                    double ago = shredReverse ? start - 2.0 * shredCount + grain : start;
                    if (shredOctave) ago = (double) grain * (shredBack + 1) - std::fmod ((double) shredCount, (double) grain);
                    const float fade = (float) std::min ({ 1.0, shredCount / 64.0, (grain - shredCount) / 64.0 });
                    for (int c = 0; c < 2; ++c) x[c] += p[xShredMix] * (shred[c].ago (ago) * fade - x[c]);
                }
                ++shredCount;
            }
            } break;
            case kMelt:
            {
            const bool mlt = on (xMeltOn, 1);
            // Melt: playback speed slides away from real time, then recovers. A new note hands the melt that
            // is still running over to an "old" copy that fades out while a fresh one fades in, so fast
            // arps and rhythms stay smooth instead of jumping.
            {
                for (int c = 0; c < 2; ++c) melt[c].push (x[c]);
                if (! mlt) { meltActive = meltOldActive = false; }
                else if (! meltActive || newNote)
                {
                    meltOldActive = meltActive;
                    meltOldLag = meltLag; meltOldCount = meltCount; meltOldLevel = 1.0f;
                    meltActive = true; meltCount = 0; meltIn = 0;
                    // Speeding up starts behind real time by exactly what the melt will catch up on.
                    meltLag = p[xMeltDir] > 0 ? std::min (sr * 5.5, sr * p[xMeltTime] * 0.75 * p[xMeltDir] + 1.0) : 1.0;
                }
                auto tap = [&] (double& lag, int& count, float level, float (&out)[2])
                {
                    const double length = sr * p[xMeltTime], back = std::max (0.0, (count - length) / (sr * std::max (0.02f, p[xMeltRecover])));
                    if (back >= 1.0) return false;
                    const double progress = std::min (1.0, count / length);
                    const double speed = p[xMeltDir] <= 0 ? 1.0 + p[xMeltDir] * progress : 1.0 + p[xMeltDir] * progress * 1.5;
                    lag = std::clamp (lag + 1.0 - speed, 1.0, sr * 5.9);
                    const float fade = speed < 0.05 ? (float) (speed / 0.05) : 1.0f;
                    const float amount = p[xMeltMix] * (float) (1.0 - back) * level;
                    for (int c = 0; c < 2; ++c) out[c] = amount * (melt[c].ago (lag) * fade - x[c]);
                    ++count;
                    return true;
                };
                float add[2] = { 0, 0 }, oldAdd[2] = { 0, 0 };
                if (meltActive)
                {
                    meltIn = std::min (meltIn + 1, 1200);
                    if (! tap (meltLag, meltCount, (float) meltIn / 1200.0f, add)) add[0] = add[1] = 0;
                }
                if (meltOldActive)
                {
                    meltOldLevel -= 1.0f / 1200.0f;
                    if (meltOldLevel <= 0 || ! tap (meltOldLag, meltOldCount, meltOldLevel, oldAdd)) meltOldActive = false;
                }
                for (int c = 0; c < 2; ++c) x[c] += add[c] + oldAdd[c];
            }
            } break;
            case kOtt:
            {
            if (on (xOttOn, -1))
            {
                const bool soft = p[xOttType] > 0.5f;
                const float depth[3] = { p[xOttLowDepth], p[xOttMidDepth], p[xOttHighDepth] };
                for (int c = 0; c < 2; ++c)
                {
                    // Three bands, each pulled towards the same loudness from above and below.
                    split[c][0] += ottLoA * (x[c] - split[c][0]);
                    split[c][1] += ottHiA * (x[c] - split[c][1]);
                    const float band[3] = { split[c][0], split[c][1] - split[c][0], x[c] - split[c][1] };
                    float wet = 0;
                    for (int b = 0; b < 3; ++b)
                    {
                        const float level = std::abs (band[b]);
                        ottEnv[c][b] += (level > ottEnv[c][b] ? ottAtk : ottRel) * (level - ottEnv[c][b]);
                        float g = 1.0f;
                        if (ottEnv[c][b] > 0.001f)
                            g = soft ? std::clamp (std::pow (0.22f / ottEnv[c][b], 0.3f), 0.5f, 2.5f) : std::clamp (std::pow (0.22f / ottEnv[c][b], 0.7f), 0.1f, 6.0f);
                        if (c == 0) ottGainNow[b] = g;
                        wet += ottLevel[b] * band[b] * (1.0f + depth[b] * (g - 1.0f));
                    }
                    x[c] += p[xOttDepth] * (wet * (0.3f + 1.2f * p[xOttGain]) - x[c]);
                }
            }
            } break;
            case kComp:
            {
            if (on (xCompOn, -1))
            {
                const float level = std::max (std::abs (x[0]), std::abs (x[1]));
                compEnv += (level > compEnv ? compAtk : compRel) * (level - compEnv);
                const float db = 20.0f * std::log10 (compEnv + 1.0e-6f);
                float over = db - p[xCompThresh];
                const float knee = p[xCompKnee];
                if (knee > 0.01f) over = over < -knee * 0.5f ? 0.0f : over > knee * 0.5f ? over : (over + knee * 0.5f) * (over + knee * 0.5f) / (2.0f * knee);
                else over = std::max (0.0f, over);
                compReduction = over * (1.0f - 1.0f / p[xCompRatio]);
                const float g = std::pow (10.0f, (p[xCompGain] - compReduction) / 20.0f);
                for (auto& s : x) s += p[xCompMix] * (s * g - s);
            }
            } break;
            case kEq:
            {
            if (on (xEqOn, -1))
            {
                auto gain = [&] (int param) { return std::pow (10.0f, p[param] / 20.0f) - 1.0f; };
                const float k = eqK, a1 = 1.0f / (1.0f + eqG * (eqG + k)), a2 = eqG * a1;
                const bool hp = p[xEqHpf] > 21.0f, lp = p[xEqLpf] < 19500.0f;
                for (int c = 0; c < 2; ++c)
                {
                    float in = x[c];
                    auto& z = eqCut[c];
                    if (hp) { z[0] += eqHpA * (in - z[0]); in -= z[0]; z[1] += eqHpA * (in - z[1]); in -= z[1]; }
                    if (lp) { z[2] += eqLpA * (in - z[2]); in = z[2]; z[3] += eqLpA * (in - z[3]); in = z[3]; }
                    eqLow[c] += eqLowA * (in - eqLow[c]);
                    eqHigh[c] += eqHighA * (in - eqHigh[c]);
                    auto& m = eqMidFilter[c];
                    const float v3 = in - m[1], band = a1 * m[0] + a2 * v3, low = m[1] + a2 * m[0] + eqG * a2 * v3;
                    m[0] = 2.0f * band - m[0]; m[1] = 2.0f * low - m[1];
                    x[c] = in + gain (xEqLow) * eqLow[c] + gain (xEqHigh) * (in - eqHigh[c]) + gain (xEqMid) * k * band;
                }
            }
            } break;
            case kChorus:
            {
            if (on (xChorOn, -1))
            {
                chorusPhase += p[xChorRate] / sr;
                chorusPhase -= std::floor (chorusPhase);
                const int voices = std::clamp ((int) p[xChorVoices], 1, 4);
                for (int c = 0; c < 2; ++c)
                {
                    chorus[c].push (x[c] + chorusFb[c] * p[xChorFeed] * 0.7f);
                    float sum = 0;
                    for (int v = 0; v < voices; ++v)
                    {
                        const double mod = std::sin (2.0 * pi * (chorusPhase + c * p[xChorWidth] * 0.5 + (double) v / voices));
                        sum += chorus[c].ago (sr * (0.001 * p[xChorDelay] + 0.008 * p[xChorDepth] * mod));
                    }
                    chorusFb[c] = sum / (float) voices;
                    x[c] += p[xChorMix] * 0.6f * sum / std::sqrt ((float) voices);
                }
            }
            } break;
            case kPhaser:
            {
            if (on (xPhsOn, -1))
            {
                phaserPhase += p[xPhsRate] / sr; phaserPhase -= std::floor (phaserPhase);
                const int stages = std::clamp ((int) p[xPhsStages], 2, 12);
                for (int c = 0; c < 2; ++c)
                {
                    const double sweep = 0.5 + 0.5 * p[xPhsDepth] * std::sin (2.0 * pi * (phaserPhase + c * p[xPhsSpread] * 0.5));
                    const double t = std::tan (pi * std::min (p[xPhsCenter] * std::pow (20.0, sweep), sr * 0.45) / sr);
                    const float a = (float) ((t - 1.0) / (t + 1.0));
                    float y = x[c] + p[xPhsFeed] * 0.85f * phaserLast[c];
                    for (int i = 0; i < stages; ++i) { auto& z = phaser[c][i]; const float o = a * y + z; z = y - a * o; y = o; }
                    phaserLast[c] = y;
                    x[c] += p[xPhsMix] * (0.6f * (x[c] + y) - x[c]);
                }
            }
            } break;
            case kFlanger:
            {
            if (on (xFlgOn, -1))
            {
                flangerPhase += p[xFlgRate] / sr; flangerPhase -= std::floor (flangerPhase);
                const float feed = p[xFlgFeed] * 0.92f * (p[xFlgNeg] > 0.5f ? -1.0f : 1.0f);
                for (int c = 0; c < 2; ++c)
                {
                    const double sweep = 0.5 + 0.5 * std::sin (2.0 * pi * (flangerPhase + c * p[xFlgWidth] * 0.5));
                    const float d = flanger[c].ago (sr * (0.001 * p[xFlgDelay] + 0.006 * p[xFlgDepth] * sweep));
                    flanger[c].push (std::clamp (x[c] + d * feed, -4.0f, 4.0f));
                    x[c] += p[xFlgMix] * (0.6f * (x[c] + d) - x[c]);
                }
            }
            } break;
            case kMonster:
            {
            const bool mon = on (xMonOn, 5);
            // Feedback Monster: every repeat is pitch-shifted and distorted.
            float d[2] = { monster[0].ago (monsterNow), monster[1].ago (monsterNow) };
            for (int c = 0; c < 2; ++c)
            {
                if (mon)
                {
                    d[c] = shifter[c].tick (d[c], p[xMonShift], sr);
                    monsterTone[c] += std::clamp (p[xMonTone], 0.02f, 1.0f) * (d[c] - monsterTone[c]);
                }
                else
                    monster[c].push (0.0f);
            }
            if (mon)
                for (int c = 0; c < 2; ++c)
                {
                    const float source = p[xMonPing] > 0.5f ? monsterTone[1 - c] : monsterTone[c];
                    monster[c].push (x[c] + std::tanh (source * (1.0f + 1.5f * p[xMonDrive])) * p[xMonFeed] * 0.8f);
                    x[c] += p[xMonMix] * d[c];
                }
            } break;
            case kDelay:
            {
            const bool del = on (xDelOn, -1);
            delayWobble += 0.7 / sr; delayWobble -= std::floor (delayWobble);
            const double now = delayNow * (1.0 + 0.012 * p[xDelWobble] * std::sin (2.0 * pi * delayWobble));
            const float d[2] = { delay[0].ago (now), delay[1].ago (now) };
            for (int c = 0; c < 2; ++c)
            {
                float fb = (p[xDelPing] > 0.5f ? d[1 - c] : d[c]) * p[xDelFeed] * 0.95f;
                auto& f = delayFilter[c];
                if (p[xDelLow] > 21.0f) { f[0] += delayLoA * (fb - f[0]); fb -= f[0]; }
                if (p[xDelHigh] < 19500.0f) { f[1] += delayHiA * (fb - f[1]); fb = f[1]; }
                delay[c].push (del ? x[c] + fb : 0.0f);
                if (del) x[c] += p[xDelMix] * d[c];
            }
            } break;
            case kFreeze:
            {
            const bool frz = on (xFrzOn, 3);
            for (int c = 0; c < 2; ++c) x[c] += p[xFrzMix] * (freeze[c].tick (x[c], frz && armed, p[xFrzBlur]) - x[c]);
            } break;
            case kReverb:
            {
            const bool rev = on (xRevOn, -1);
            if (rev)
            {
                float wet[2];
                const double pre = std::max (1.0, sr * 0.001 * p[xRevPre]);
                for (int c = 0; c < 2; ++c)
                {
                    revPre[c].push (x[c]);
                    wet[c] = reverb.tick (c, p[xRevPre] > 0.5f ? revPre[c].ago (pre) : x[c], p[xRevSize], p[xRevDamp], (int) p[xRevType]);
                    auto& f = revFilter[c];
                    if (p[xRevLow] > 21.0f) { f[0] += revLoA * (wet[c] - f[0]); wet[c] -= f[0]; }
                    if (p[xRevHigh] < 19500.0f) { f[1] += revHiA * (wet[c] - f[1]); wet[c] = f[1]; }
                }
                const float mid = 0.5f * (wet[0] + wet[1]), side = 0.5f * (wet[0] - wet[1]) * p[xRevWidth];
                wet[0] = mid + side; wet[1] = mid - side;
                for (int c = 0; c < 2; ++c) x[c] += p[xRevMix] * (wet[c] - x[c] * 0.5f);
            }
            } break;
            case kFilter:
            {
            if (on (xFltOn, -1))
            {
                const float drive = 1.0f + 8.0f * p[xFltDrive];
                for (int c = 0; c < 2; ++c)
                {
                    const float in = p[xFltDrive] > 0.001f ? std::tanh (x[c] * drive) / (1.0f + 0.5f * p[xFltDrive] * 8.0f * 0.5f) : x[c];
                    x[c] += p[xFltMix] * (filt[c].tick (in) - x[c]);
                }
            }
            } break;
            case kLossy:
            {
            if (on (xLosOn, -1))
            {
                const float gain = std::pow (10.0f, p[xLosGain] / 20.0f);
                for (int c = 0; c < 2; ++c)
                {
                    float dryNow = 0;
                    const float wet = lossy[c].tick (x[c], dryNow, p, sr);
                    x[c] = dryNow + p[xLosMix] * (wet * gain - dryNow);
                }
            }
            } break;
            case kResonator:
            {
            if (on (xResOn, -1))
            {
                static constexpr float chords[7][4] = { { 1, 2, 4, 0.5f }, { 1, 1.5f, 2, 3 }, { 1, 1.1892f, 1.5f, 2 }, { 1, 1.2599f, 1.5f, 2 },
                                                        { 1, 1.3348f, 1.5f, 2 }, { 1, 1.1892f, 1.4142f, 2 }, { 1, 1.4142f, 2.1f, 2.9f } };
                const auto& ratio = chords[std::clamp ((int) p[xResChord], 0, 6)];
                const float fb = 0.55f + 0.445f * p[xResDecay], lp = 1.0f - 0.85f * p[xResDamp];
                for (int c = 0; c < 2; ++c)
                {
                    float sum = 0;
                    const double tune = std::clamp ((double) p[xResTune], 25.0, 4000.0) * (c == 1 ? 1.0 + 0.012 * p[xResSpread] : 1.0);
                    for (int j = 0; j < 4; ++j)
                    {
                        const float y = resLine[c][(size_t) j].ago (std::min (sr / (tune * ratio[j]), sr * 0.049));
                        resLp[c][(size_t) j] += lp * (y - resLp[c][(size_t) j]);
                        resLine[c][(size_t) j].push (std::tanh (x[c] * (1.0f - fb) * 1.5f + fb * resLp[c][(size_t) j]));
                        sum += y;
                    }
                    x[c] += p[xResMix] * (sum * 0.6f - x[c]);
                }
            }
            } break;
            case kFormant:
            {
            if (on (xFmtOn, -1))
                for (int c = 0; c < 2; ++c)
                {
                    float dryNow = 0;
                    const float wet = formant[c].tick (x[c], dryNow, p);
                    x[c] = dryNow + p[xFmtMix] * (wet - dryNow);
                }
            } break;
            default: break;
        }
    }

private:
    float held (int c, double at, int length) const
    {
        const int i = std::clamp ((int) at, 0, std::min (length, sliceSize) - 1);
        return slice[c][(size_t) i];
    }
    float random() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return (float) (rng >> 8) / 16777216.0f; }

    static constexpr int sliceSize = 192000;
    const float* p = nullptr;
    int triggers = 0;
    double beat = 0, delayTarget = 0, monsterTarget = 0;
    bool newNote = false;
    double sr = 44100.0, chorusPhase = 0, delayNow = 0, monsterNow = 0, meltLag = 1, meltOldLag = 1;
    int meltOldCount = 0, meltIn = 0;
    float meltOldLevel = 0;
    bool meltOldActive = false;
    Line flanger[2];
    float eqLow[2] {}, eqHigh[2] {}, phaser[2][12] {}, phaserLast[2] {}, compEnv = 0;
    std::array<float, 2> eqMidFilter[2] {};
    double phaserPhase = 0, flangerPhase = 0;
    uint64_t seenNotes = 0;
    int idle = 0;
    bool armed = true;
    Line robot[2], stutter[2], shred[2], melt[2], chorus[2], monster[2], delay[2], sendDelay[2];
    std::vector<float> slice[2];
    Line resLine[2][4];
    float resLp[2][4] {};
    Lossy lossy[2];
    Formant formant[2];
    Shifter shifter[2];
    Freeze freeze[2];
    Reverb reverb, sendReverb;
    float crushHeld[2] {}, monsterTone[2] {}, ottEnv[2][3] {}, split[2][2] {}, crushCount = 0, crushNext = 1;
    float distLp[2] {}, distDcX[2] {}, distDcY[2] {}, toneA = 1, ottLoA = 0, ottHiA = 0, ottAtk = 0.02f, ottRel = 0.0004f, ottLevel[3] { 1, 1, 1 }, ottGainNow[3] { 1, 1, 1 };
    float compAtk = 0.005f, compRel = 0.0002f, compReduction = 0, eqLowA = 0, eqHighA = 0, eqHpA = 0, eqLpA = 0, eqK = 1.4f, eqG = 0.1f, eqCut[2][4] {};
    float chorusFb[2] {}, delayFilter[2][2] {}, delayLoA = 0, delayHiA = 1, revLoA = 0, revHiA = 1, revFilter[2][2] {};
    double delayWobble = 0;
    Line revPre[2];
    Filter filt[2];
    int stutCount = 0, shredCount = 0, meltCount = 0, shredBack = 1;
    bool stutActive = false, meltActive = false, shredReverse = false, shredOctave = false;
    uint32_t rng = 0x9137u;
};

// The whole chain: every slot in the chosen order.
class Effects
{
public:
    // The first four copies are ready from the start. Later copies are built the first time they are used.
    void prepare (double newRate)
    {
        sr = newRate;
        for (int c = 0; c < fxCopies; ++c)
        {
            units[c].seed = 0x9137u + (uint32_t) c * 7919u;
            units[c].ready = false;
            if (c < 4) units[c].prepare (sr);
        }
        running.fill (false);
    }
    void reset() { for (auto& u : units) if (u.ready) u.reset(); running.fill (false); }
    void stop() { for (auto& u : units) if (u.ready) u.stop(); }

    // l/r: dry mix, processed in place. dl/dr and vl/vr: what the pads send to delay and reverb.
    template <typename BankType>
    void process (float* l, float* r, const float* dl, const float* dr, const float* vl, const float* vr, int n,
                  const FxValues& p, double bpm, int triggers, const BankType& bank, uint64_t notes, bool sounding)
    {
        const auto& rack = bank.rack;
        const auto order = effectOrder (rack, p);
        std::array<bool, numSlots> now {};
        for (int slot : order)
        {
            now[(size_t) slot] = true;
            auto& unit = units[slot / numKinds];
            if (! unit.ready) unit.prepare (sr);
            if (! running[(size_t) slot]) unit.clearKind (slot % numKinds);
        }
        running = now;
        // Drum-mode trigger keys play the first copy only.
        for (int c = 0; c < fxCopies; ++c) if (units[c].ready) units[c].begin (p.data() + c * numFx, bpm, c == 0 ? triggers : 0, notes, sounding, n, bank);

        for (int i = 0; i < n; ++i)
        {
            float x[2] = { l[i], r[i] };
            for (auto& u : units) if (u.ready) u.glide();
            units[0].sends (x, dl[i], dr[i], vl[i], vr[i]);
            for (int slot : order) units[slot / numKinds].step (slot % numKinds, x);
            for (auto& u : units) if (u.ready) u.endSample();
            l[i] = std::isfinite (x[0]) ? x[0] : 0.0f;
            r[i] = std::isfinite (x[1]) ? x[1] : 0.0f;
        }
        for (auto& u : units) if (u.ready) u.publish();
    }
    // Meter values for the screen: 0-2 OTT band gain, 3-5 OTT band level, 6 compressor reduction (dB), 7 compressor level.
    float meter (int copy, int i) const { return units[copy].meter[(size_t) std::clamp (i, 0, 39)].load (std::memory_order_relaxed); }

private:
    EffectUnit units[fxCopies];
    std::array<bool, numSlots> running {};
    double sr = 44100.0;
};
} // namespace gremlin
