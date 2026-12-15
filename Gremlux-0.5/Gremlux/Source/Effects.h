// The master effect chain. Plain C++17. Included by Engine.h.
#pragma once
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
          xRobotKey, numFx };

// The effects themselves. Their position here is the default processing order.
enum FxKind { kDist, kCrush, kRobot, kStutter, kShred, kMelt, kOtt, kComp, kEq, kChorus, kPhaser, kFlanger, kMonster, kDelay, kFreeze, kReverb, numKinds };
struct FxInfo { const char* name; int on; std::array<int, 4> knobs; };        // -1 marks an unused knob
inline const std::array<FxInfo, numKinds>& fxInfo()
{
    static const std::array<FxInfo, numKinds> info {{
        { "Distortion", xDistOn, { xDistDrive, xDistType, xDistMix, -1 } },
        { "Bitcrush", xCrushOn, { xCrushBits, xCrushRate, xCrushMix, -1 } },
        { "Robot Throat", xRobotOn, { xRobotTune, xRobotFeed, xRobotMix, xRobotKey } },
        { "Stutter", xStutOn, { xStutRate, xStutPitch, xStutMix, -1 } },
        { "Shred", xShredOn, { xShredSize, xShredScatter, xShredMix, -1 } },
        { "Melt", xMeltOn, { xMeltTime, xMeltDir, xMeltMix, -1 } },
        { "OTT", xOttOn, { xOttDepth, xOttGain, -1, -1 } },
        { "Compressor", xCompOn, { xCompThresh, xCompRatio, xCompGain, -1 } },
        { "Equalizer", xEqOn, { xEqLow, xEqMid, xEqFreq, xEqHigh } },
        { "Chorus", xChorOn, { xChorRate, xChorDepth, xChorMix, -1 } },
        { "Phaser", xPhsOn, { xPhsRate, xPhsDepth, xPhsFeed, xPhsMix } },
        { "Flanger", xFlgOn, { xFlgRate, xFlgDepth, xFlgFeed, xFlgMix } },
        { "Feedback Monster", xMonOn, { xMonTime, xMonFeed, xMonShift, xMonMix } },
        { "Delay", xDelOn, { xDelTime, xDelFeed, xDelMix, -1 } },
        { "Spectral Freeze", xFrzOn, { xFrzBlur, xFrzMix, -1, -1 } },
        { "Reverb", xRevOn, { xRevSize, xRevDamp, xRevMix, -1 } } }};
    return info;
}
// Each effect can be added up to fxCopies times. A slot is one copy of one effect: copy * numKinds + kind.
// Each copy has its own block of settings; the first block is the one older versions used.
constexpr int fxCopies = 4, numFxAll = numFx * fxCopies, numSlots = numKinds * fxCopies;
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

constexpr int numTriggers = 6;   // drum-mode keys: stutter, melt, shred, freeze, robot, feedback

#define GRM_ON(id)   { id, "On", 0, 1, 0, 0, 2 }
#define GRM_K(id, name, def) { id, name, 0, 1, def, 0, 0 }

inline const std::array<Def, numFx>& fxDefs()
{
    static const std::array<Def, numFx> d {{
        GRM_ON ("distOn"), GRM_K ("distDrive", "Drive", 0.4f), { "distType", "Type", 0, 2, 0, 0, 1 }, GRM_K ("distMix", "Mix", 1),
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
        { "robotKey", "Keys", 0, 1, 0, 0, 2 } }};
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

struct Reverb
{
    struct Comb { Line line; float store = 0; int length = 1; };
    std::array<std::array<Comb, 6>, 2> combs;
    std::array<std::array<Line, 3>, 2> passes;
    std::array<std::array<int, 3>, 2> passLength {};

    void prepare (double sr)
    {
        static constexpr int c[] = { 1116, 1188, 1277, 1356, 1422, 1491 }, a[] = { 556, 441, 341 };
        for (int ch = 0; ch < 2; ++ch)
        {
            for (int i = 0; i < 6; ++i)
            {
                auto& comb = combs[(size_t) ch][(size_t) i];
                comb.length = (int) ((c[i] + ch * 23) * sr / 44100.0);
                comb.line.resize (comb.length + 4);
                comb.store = 0;
            }
            for (int i = 0; i < 3; ++i)
            {
                passLength[(size_t) ch][(size_t) i] = (int) ((a[i] + ch * 23) * sr / 44100.0);
                passes[(size_t) ch][(size_t) i].resize (passLength[(size_t) ch][(size_t) i] + 4);
            }
        }
    }
    void clear()
    {
        for (auto& ch : combs) for (auto& c : ch) { c.line.clear(); c.store = 0; }
        for (auto& ch : passes) for (auto& p : ch) p.clear();
    }
    float tick (int ch, float x, float size, float damp)
    {
        float out = 0;
        for (auto& c : combs[(size_t) ch])
        {
            const float y = c.line.ago (c.length);
            c.store = y * (1.0f - damp * 0.6f) + c.store * damp * 0.6f;
            c.line.push (x * 0.12f + c.store * (0.7f + 0.28f * size));
            out += y;
        }
        for (int i = 0; i < 3; ++i)
        {
            auto& line = passes[(size_t) ch][(size_t) i];
            const float d = line.ago (passLength[(size_t) ch][(size_t) i]);
            line.push (out + d * 0.5f);
            out = d - out;
        }
        return out;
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

class EffectUnit
{
public:
    uint32_t seed = 0x9137u;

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
        }
        reverb.prepare (sr);
        sendReverb.prepare (sr);
        reset();
    }

    void reset()
    {
        for (int c = 0; c < 2; ++c)
        {
            for (auto* l : { &robot[c], &stutter[c], &shred[c], &melt[c], &chorus[c], &monster[c], &delay[c], &sendDelay[c] }) l->clear();
            shifter[c].clear();
            freeze[c].clear();
            crushHeld[c] = 0; monsterTone[c] = 0;
            for (int b = 0; b < 3; ++b) ottEnv[c][b] = 0;
            split[c][0] = split[c][1] = 0;
        }
        reverb.clear();
        sendReverb.clear();
        crushCount = 0; chorusPhase = 0;
        stutCount = shredCount = meltCount = 0;
        stutActive = meltActive = false;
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
        stutActive = meltActive = false;
        stutCount = shredCount = meltCount = 0;
        armed = false;           // loops wait for the next note
    }

    // Forget one effect's past, for a copy that is being added again.
    void clearKind (int kind)
    {
        for (int c = 0; c < 2; ++c)
            switch (kind)
            {
                case kCrush: crushHeld[c] = 0; break;
                case kRobot: robot[c].clear(); break;
                case kStutter: stutter[c].clear(); stutActive = false; stutCount = 0; break;
                case kShred: shred[c].clear(); shredCount = 0; break;
                case kMelt: melt[c].clear(); meltActive = false; meltCount = 0; break;
                case kOtt: for (int b = 0; b < 3; ++b) ottEnv[c][b] = 0; split[c][0] = split[c][1] = 0; break;
                case kComp: compEnv = 0; break;
                case kEq: eqLow[c] = eqHigh[c] = 0; eqMidFilter[c] = {}; break;
                case kChorus: chorus[c].clear(); break;
                case kPhaser: phaserLast[c] = 0; for (auto& z : phaser[c]) z = 0; break;
                case kFlanger: flanger[c].clear(); break;
                case kMonster: monster[c].clear(); shifter[c].clear(); monsterTone[c] = 0; break;
                case kDelay: delay[c].clear(); break;
                case kFreeze: freeze[c].clear(); break;
                case kReverb: if (c == 0) reverb.clear(); break;
                default: break;
            }
    }

    // Called once per block with this copy's settings.
    void begin (const float* settings, double bpm, int held_, uint64_t notes, bool sounding, int n)
    {
        p = settings;
        triggers = held_;
        beat = sr * 60.0 / std::max (20.0, bpm);
        delayTarget = std::min (beat * fxBeats ((int) p[xDelTime]), sr * 2.9);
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
    }
    void glide()
    {
        delayNow += 0.0008 * (delayTarget - delayNow);
        monsterNow += 0.0008 * (monsterTarget - monsterNow);
    }
    void endSample() { newNote = false; }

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
            const bool dist = on (xDistOn, -1);
            if (dist)
                for (auto& s : x)
                {
                    const float g = 1.0f + 20.0f * p[xDistDrive];
                    const int type = (int) p[xDistType];
                    const float y = type == 0 ? std::tanh (s * g) : type == 1 ? std::clamp (s * g, -0.8f, 0.8f) : std::sin (s * g);
                    s += p[xDistMix] * (y * 0.8f - s);
                }
            } break;
            case kCrush:
            {
            const bool crush = on (xCrushOn, -1);
            if (crush)
            {
                crushCount += 1.0f;
                if (crushCount >= 1.0f + p[xCrushRate] * 40.0f)
                {
                    crushCount = 0;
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
                    for (int c = 0; c < 2; ++c)
                        x[c] += p[xStutMix] * (held (c, at, length) * fade - x[c]);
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
                    shredReverse = random() < p[xShredScatter] * 0.5f;
                    shredOctave = random() < p[xShredScatter] * 0.3f;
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
            // Melt: playback speed slides away from real time, then snaps back. Every new note restarts it.
            {
                for (int c = 0; c < 2; ++c) melt[c].push (x[c]);
                if (mlt && (! meltActive || newNote)) { meltActive = true; meltCount = 0; meltLag = p[xMeltDir] > 0 ? sr * 2.0 : 1.0; }
                if (! mlt) meltActive = false;
                if (meltActive)
                {
                    const double length = sr * p[xMeltTime], back = std::max (0.0, (meltCount - length) / (sr * 0.15));
                    if (back < 1.0)
                    {
                        const double progress = std::min (1.0, meltCount / length);
                        const double speed = p[xMeltDir] <= 0 ? 1.0 + p[xMeltDir] * progress : 1.0 + p[xMeltDir] * progress * 1.5;
                        meltLag = std::clamp (meltLag + 1.0 - speed, 1.0, sr * 5.9);
                        const float fade = speed < 0.05 ? (float) (speed / 0.05) : 1.0f;
                        const float amount = p[xMeltMix] * (float) (1.0 - back);
                        for (int c = 0; c < 2; ++c) x[c] += amount * (melt[c].ago (meltLag) * fade - x[c]);
                        ++meltCount;
                    }
                }
            }
            } break;
            case kOtt:
            {
            const bool ott = on (xOttOn, -1);
            if (ott)
                for (int c = 0; c < 2; ++c)
                {
                    // Three bands, each pulled towards the same loudness from above and below.
                    split[c][0] += (float) (1.0 - std::exp (-2.0 * pi * 160.0 / sr)) * (x[c] - split[c][0]);
                    split[c][1] += (float) (1.0 - std::exp (-2.0 * pi * 2500.0 / sr)) * (x[c] - split[c][1]);
                    const float band[3] = { split[c][0], split[c][1] - split[c][0], x[c] - split[c][1] };
                    float wet = 0;
                    for (int b = 0; b < 3; ++b)
                    {
                        const float level = std::abs (band[b]);
                        ottEnv[c][b] += (level > ottEnv[c][b] ? 0.02f : 0.0004f) * (level - ottEnv[c][b]);
                        const float g = ottEnv[c][b] > 0.001f ? std::clamp (std::pow (0.22f / ottEnv[c][b], 0.7f), 0.1f, 6.0f) : 1.0f;
                        wet += band[b] * g;
                    }
                    x[c] += p[xOttDepth] * (wet * (0.3f + 1.2f * p[xOttGain]) - x[c]);
                }
            } break;
            case kComp:
            {
            if (on (xCompOn, -1))
            {
                const float level = std::max (std::abs (x[0]), std::abs (x[1]));
                compEnv += (float) (1.0 - std::exp (-1.0 / (sr * (level > compEnv ? 0.004 : 0.12)))) * (level - compEnv);
                const float db = 20.0f * std::log10 (compEnv + 1.0e-6f);
                const float over = std::max (0.0f, db - p[xCompThresh]);
                const float g = std::pow (10.0f, (p[xCompGain] - over * (1.0f - 1.0f / p[xCompRatio])) / 20.0f);
                x[0] *= g; x[1] *= g;
            }
            } break;
            case kEq:
            {
            if (on (xEqOn, -1))
            {
                auto gain = [&] (int param) { return std::pow (10.0f, p[param] / 20.0f) - 1.0f; };
                const float g = (float) std::tan (pi * std::min ((double) p[xEqFreq], sr * 0.45) / sr), k = 1.4f;
                const float a1 = 1.0f / (1.0f + g * (g + k)), a2 = g * a1;
                for (int c = 0; c < 2; ++c)
                {
                    eqLow[c] += (float) (1.0 - std::exp (-2.0 * pi * 200.0 / sr)) * (x[c] - eqLow[c]);
                    eqHigh[c] += (float) (1.0 - std::exp (-2.0 * pi * 4000.0 / sr)) * (x[c] - eqHigh[c]);
                    auto& z = eqMidFilter[c];
                    const float v3 = x[c] - z[1], band = a1 * z[0] + a2 * v3, low = z[1] + a2 * z[0] + g * a2 * v3;
                    z[0] = 2.0f * band - z[0]; z[1] = 2.0f * low - z[1];
                    x[c] += gain (xEqLow) * eqLow[c] + gain (xEqHigh) * (x[c] - eqHigh[c]) + gain (xEqMid) * k * band;
                }
            }
            } break;
            case kChorus:
            {
            const bool chor = on (xChorOn, -1);
            if (chor)
            {
                chorusPhase += p[xChorRate] / sr;
                chorusPhase -= std::floor (chorusPhase);
                for (int c = 0; c < 2; ++c)
                {
                    chorus[c].push (x[c]);
                    const double mod = std::sin (2.0 * pi * (chorusPhase + c * 0.25));
                    x[c] += p[xChorMix] * 0.6f * chorus[c].ago (sr * (0.015 + 0.008 * p[xChorDepth] * mod));
                }
            }
            } break;
            case kPhaser:
            {
            if (on (xPhsOn, -1))
            {
                phaserPhase += p[xPhsRate] / sr; phaserPhase -= std::floor (phaserPhase);
                for (int c = 0; c < 2; ++c)
                {
                    const double sweep = 0.5 + 0.5 * p[xPhsDepth] * std::sin (2.0 * pi * (phaserPhase + c * 0.2));
                    const double t = std::tan (pi * 200.0 * std::pow (20.0, sweep) / sr);
                    const float a = (float) ((t - 1.0) / (t + 1.0));
                    float y = x[c] + p[xPhsFeed] * 0.85f * phaserLast[c];
                    for (auto& z : phaser[c]) { const float o = a * y + z; z = y - a * o; y = o; }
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
                for (int c = 0; c < 2; ++c)
                {
                    const double sweep = 0.5 + 0.5 * std::sin (2.0 * pi * (flangerPhase + c * 0.25));
                    const float d = flanger[c].ago (sr * (0.0006 + 0.006 * p[xFlgDepth] * sweep));
                    flanger[c].push (std::clamp (x[c] + d * p[xFlgFeed] * 0.92f, -4.0f, 4.0f));
                    x[c] += p[xFlgMix] * (0.6f * (x[c] + d) - x[c]);
                }
            }
            } break;
            case kMonster:
            {
            const bool mon = on (xMonOn, 5);
            // Feedback Monster: every repeat is pitch-shifted and distorted.
            for (int c = 0; c < 2; ++c)
            {
                float d = monster[c].ago (monsterNow);
                if (mon)
                {
                    d = shifter[c].tick (d, p[xMonShift], sr);
                    monsterTone[c] += 0.5f * (d - monsterTone[c]);
                    monster[c].push (x[c] + std::tanh (monsterTone[c] * 1.6f) * p[xMonFeed] * 0.8f);
                    x[c] += p[xMonMix] * d;
                }
                else
                    monster[c].push (0.0f);
            }
            } break;
            case kDelay:
            {
            const bool del = on (xDelOn, -1);
            for (int c = 0; c < 2; ++c)
            {
                const float d = delay[c].ago (delayNow);
                delay[c].push (del ? x[c] + d * p[xDelFeed] * 0.95f : 0.0f);
                if (del) x[c] += p[xDelMix] * d;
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
            const float wetL = rev ? reverb.tick (0, x[0], p[xRevSize], p[xRevDamp]) : 0.0f;
            const float wetR = rev ? reverb.tick (1, x[1], p[xRevSize], p[xRevDamp]) : 0.0f;
            if (rev) { x[0] += p[xRevMix] * (wetL - x[0] * 0.5f); x[1] += p[xRevMix] * (wetR - x[1] * 0.5f); }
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
    double sr = 44100.0, chorusPhase = 0, delayNow = 0, monsterNow = 0, meltLag = 1;
    Line flanger[2];
    float eqLow[2] {}, eqHigh[2] {}, phaser[2][6] {}, phaserLast[2] {}, compEnv = 0;
    std::array<float, 2> eqMidFilter[2] {};
    double phaserPhase = 0, flangerPhase = 0;
    uint64_t seenNotes = 0;
    int idle = 0;
    bool armed = true;
    Line robot[2], stutter[2], shred[2], melt[2], chorus[2], monster[2], delay[2], sendDelay[2];
    std::vector<float> slice[2] { std::vector<float> (sliceSize, 0.0f), std::vector<float> (sliceSize, 0.0f) };
    Shifter shifter[2];
    Freeze freeze[2];
    Reverb reverb, sendReverb;
    float crushHeld[2] {}, monsterTone[2] {}, ottEnv[2][3] {}, split[2][2] {}, crushCount = 0;
    int stutCount = 0, shredCount = 0, meltCount = 0, shredBack = 1;
    bool stutActive = false, meltActive = false, shredReverse = false, shredOctave = false;
    uint32_t rng = 0x9137u;
};

// The whole chain: every slot in the chosen order.
class Effects
{
public:
    void prepare (double sr)
    {
        for (int c = 0; c < fxCopies; ++c) { units[c].seed = 0x9137u + (uint32_t) c * 7919u; units[c].prepare (sr); }
        running.fill (false);
    }
    void reset() { for (auto& u : units) u.reset(); running.fill (false); }
    void stop() { for (auto& u : units) u.stop(); }

    // l/r: dry mix, processed in place. dl/dr and vl/vr: what the pads send to delay and reverb.
    void process (float* l, float* r, const float* dl, const float* dr, const float* vl, const float* vr, int n,
                  const FxValues& p, double bpm, int triggers, const std::vector<int>& rack, uint64_t notes, bool sounding)
    {
        const auto order = effectOrder (rack, p);
        std::array<bool, numSlots> now {};
        for (int slot : order)
        {
            now[(size_t) slot] = true;
            if (! running[(size_t) slot]) units[slot / numKinds].clearKind (slot % numKinds);
        }
        running = now;
        // Drum-mode trigger keys play the first copy only.
        for (int c = 0; c < fxCopies; ++c) units[c].begin (p.data() + c * numFx, bpm, c == 0 ? triggers : 0, notes, sounding, n);

        for (int i = 0; i < n; ++i)
        {
            float x[2] = { l[i], r[i] };
            for (auto& u : units) u.glide();
            units[0].sends (x, dl[i], dr[i], vl[i], vr[i]);
            for (int slot : order) units[slot / numKinds].step (slot % numKinds, x);
            for (auto& u : units) u.endSample();
            l[i] = std::isfinite (x[0]) ? x[0] : 0.0f;
            r[i] = std::isfinite (x[1]) ? x[1] : 0.0f;
        }
    }

private:
    EffectUnit units[fxCopies];
    std::array<bool, numSlots> running {};
};
} // namespace gremlin
