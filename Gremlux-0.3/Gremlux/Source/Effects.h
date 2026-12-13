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
          xRevOn, xRevSize, xRevDamp, xRevMix, numFx };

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
        GRM_ON ("revOn"), GRM_K ("revSize", "Size", 0.6f), GRM_K ("revDamp", "Damp", 0.4f), GRM_K ("revMix", "Mix", 0.25f) }};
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

class Effects
{
public:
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
        rng = 0x9137u;
        delayNow = monsterNow = 0;
    }

    // l/r: dry mix, processed in place. dl/dr and vl/vr: what the pads send to delay and reverb.
    void process (float* l, float* r, const float* dl, const float* dr, const float* vl, const float* vr, int n,
                  const std::array<float, numFx>& p, double bpm, int triggers)
    {
        const double beat = sr * 60.0 / std::max (20.0, bpm);
        auto on = [&] (int param, int trigger) { return p[(size_t) param] > 0.5f || (trigger >= 0 && (triggers & (1 << trigger))); };
        const bool dist = on (xDistOn, -1), crush = on (xCrushOn, -1), rob = on (xRobotOn, 4), stut = on (xStutOn, 0),
                   shr = on (xShredOn, 2), mlt = on (xMeltOn, 1), ott = on (xOttOn, -1), chor = on (xChorOn, -1),
                   mon = on (xMonOn, 5), del = on (xDelOn, -1), frz = on (xFrzOn, 3), rev = on (xRevOn, -1);

        const double delayTarget = std::min (beat * fxBeats ((int) p[xDelTime]), sr * 2.9);
        const double monsterTarget = std::min (beat * fxBeats ((int) p[xMonTime]), sr * 2.9);
        if (delayNow <= 0) delayNow = delayTarget;
        if (monsterNow <= 0) monsterNow = monsterTarget;

        for (int i = 0; i < n; ++i)
        {
            float x[2] = { l[i], r[i] };
            delayNow += 0.0008 * (delayTarget - delayNow);
            monsterNow += 0.0008 * (monsterTarget - monsterNow);

            // Sends from the pads, fed back into the chain so trigger effects catch them too.
            for (int c = 0; c < 2; ++c)
            {
                const float d = sendDelay[c].ago (delayNow);
                sendDelay[c].push ((c == 0 ? dl[i] : dr[i]) + d * p[xDelFeed]);
                x[c] += d + sendReverb.tick (c, c == 0 ? vl[i] : vr[i], p[xRevSize], p[xRevDamp]);
            }

            if (dist)
                for (auto& s : x)
                {
                    const float g = 1.0f + 20.0f * p[xDistDrive];
                    const int type = (int) p[xDistType];
                    const float y = type == 0 ? std::tanh (s * g) : type == 1 ? std::clamp (s * g, -0.8f, 0.8f) : std::sin (s * g);
                    s += p[xDistMix] * (y * 0.8f - s);
                }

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

            if (rob)
                for (int c = 0; c < 2; ++c)
                {
                    const float d = robot[c].ago (sr / p[xRobotTune] * (c == 0 ? 1.0 : 1.01));
                    robot[c].push (std::clamp (x[c] + d * p[xRobotFeed] * 0.97f, -4.0f, 4.0f));
                    x[c] += p[xRobotMix] * ((x[c] - d) * 0.6f - x[c]);
                }

            // Stutter: record always, and while engaged loop the slice captured at the start.
            {
                const int length = (int) std::clamp (beat * fxBeats ((int) p[xStutRate]) * 0.5, 64.0, sr * 0.95);
                if (stut && ! stutActive) { stutActive = true; stutCount = 0; }
                if (! stut && stutActive) stutActive = false;
                if (stutActive && stutCount >= length)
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

            // Melt: playback speed slides away from real time, like a tape stopping or spinning up.
            {
                for (int c = 0; c < 2; ++c) melt[c].push (x[c]);
                if (mlt && ! meltActive) { meltActive = true; meltCount = 0; meltLag = p[xMeltDir] > 0 ? sr * 2.0 : 1.0; }
                if (! mlt) meltActive = false;
                if (meltActive)
                {
                    const double progress = std::min (1.0, meltCount / (sr * p[xMeltTime]));
                    const double speed = p[xMeltDir] <= 0 ? 1.0 + p[xMeltDir] * progress : 1.0 + p[xMeltDir] * progress * 1.5;
                    meltLag = std::clamp (meltLag + 1.0 - speed, 1.0, sr * 5.9);
                    const float fade = speed < 0.05 ? (float) (speed / 0.05) : 1.0f;
                    for (int c = 0; c < 2; ++c) x[c] += p[xMeltMix] * (melt[c].ago (meltLag) * fade - x[c]);
                    ++meltCount;
                }
            }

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

            for (int c = 0; c < 2; ++c)
            {
                const float d = delay[c].ago (delayNow);
                delay[c].push (del ? x[c] + d * p[xDelFeed] * 0.95f : 0.0f);
                if (del) x[c] += p[xDelMix] * d;
            }

            for (int c = 0; c < 2; ++c) x[c] += p[xFrzMix] * (freeze[c].tick (x[c], frz, p[xFrzBlur]) - x[c]);

            const float wetL = rev ? reverb.tick (0, x[0], p[xRevSize], p[xRevDamp]) : 0.0f;
            const float wetR = rev ? reverb.tick (1, x[1], p[xRevSize], p[xRevDamp]) : 0.0f;
            if (rev) { x[0] += p[xRevMix] * (wetL - x[0] * 0.5f); x[1] += p[xRevMix] * (wetR - x[1] * 0.5f); }

            l[i] = std::isfinite (x[0]) ? x[0] : 0.0f;
            r[i] = std::isfinite (x[1]) ? x[1] : 0.0f;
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
    double sr = 44100.0, chorusPhase = 0, delayNow = 0, monsterNow = 0, meltLag = 1;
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
} // namespace gremlin
