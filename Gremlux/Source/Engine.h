// Gremlin DSP engine. Plain C++17, no JUCE, so it can be tested on its own.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace gremlin
{
constexpr double pi = 3.14159265358979323846;

struct Params
{
    float wtPos = 0.66f, fmAmount = 0.0f, fmRatio = 2.0f, noise = 0.0f;
    float cutoff = 12000.0f, resonance = 0.15f;
    int filterType = 0;                       // 0 LP, 1 BP, 2 HP
    float attack = 0.005f, decay = 0.2f, sustain = 0.8f, release = 0.2f;
    float drive = 0.0f, gain = 0.8f;
    float chaosAmount = 0.0f;
    int chaosRate = 2;                        // index into chaosBeats()
    int chaosSeed = 1;
    bool chaosPitch = false, chaosWave = true, chaosFm = true, chaosFilter = true;
};

inline double chaosBeats (int index)
{
    static constexpr double beats[] = { 1.0, 0.5, 0.25, 0.125, 1.0 / 3.0, 1.0 / 6.0 };
    return beats[std::clamp (index, 0, 5)];
}

// Same (seed, step, lane) always gives the same value in [-1, 1].
inline float chaosValue (int seed, int64_t step, int lane)
{
    uint64_t x = static_cast<uint64_t> (step) * uint64_t { 0x9E3779B97F4A7C15ull }
               ^ (uint64_t) seed * 0xBF58476D1CE4E5B9ull
               ^ (uint64_t) (lane + 1) * 0x94D049BB133111EBull;
    x ^= x >> 30; x *= 0xBF58476D1CE4E5B9ull;
    x ^= x >> 27; x *= 0x94D049BB133111EBull;
    x ^= x >> 31;
    return (float) ((double) (x >> 11) / 9007199254740992.0 * 2.0 - 1.0);
}

// Five frames (sine, triangle, saw, square, vocal-ish), band-limited per octave.
class Wavetable
{
public:
    static constexpr int size = 2048, frames = 5, levels = 11;

    Wavetable()
    {
        std::vector<float> sine (size);
        for (int i = 0; i < size; ++i)
            sine[(size_t) i] = (float) std::sin (2.0 * pi * i / size);

        for (int f = 0; f < frames; ++f)
            for (int l = 0; l < levels; ++l)
            {
                auto& t = data[(size_t) f][(size_t) l];
                t.assign (size, 0.0f);
                const int maxHarmonic = std::min (1024 >> l, size / 2 - 1);

                for (int h = 1; h <= std::max (1, maxHarmonic); ++h)
                {
                    const float a = amplitude (f, h);
                    if (std::abs (a) > 0.0f)
                        for (int i = 0; i < size; ++i)
                            t[(size_t) i] += a * sine[(size_t) ((i * h) & (size - 1))];
                }
            }

        // Normalise each frame by its full-bandwidth peak.
        for (auto& frame : data)
        {
            float peak = 0.0f;
            for (float v : frame[0]) peak = std::max (peak, std::abs (v));
            for (auto& table : frame)
                for (float& v : table) v /= peak;
        }
    }

    // phase in [0, 1), pos in [0, 1] morphs across the frames.
    float read (double phase, float pos, double frequency, double sampleRate) const
    {
        int level = 0;
        double top = 1023.0 * frequency;
        while (level < levels - 1 && top > sampleRate * 0.5) { top *= 0.5; ++level; }

        const float framePos = std::clamp (pos, 0.0f, 1.0f) * (frames - 1);
        const int f0 = std::min ((int) framePos, frames - 2);
        const float mix = framePos - (float) f0;

        const double index = phase * size;
        const int i0 = (int) index & (size - 1), i1 = (i0 + 1) & (size - 1);
        const float frac = (float) (index - std::floor (index));

        auto lookup = [&] (int f)
        {
            const auto& t = data[(size_t) f][(size_t) level];
            return t[(size_t) i0] + frac * (t[(size_t) i1] - t[(size_t) i0]);
        };
        const float a = lookup (f0);
        return a + mix * (lookup (f0 + 1) - a);
    }

private:
    static float amplitude (int frame, int h)
    {
        const bool odd = (h & 1) != 0;
        switch (frame)
        {
            case 0:  return h == 1 ? 1.0f : 0.0f;
            case 1:  return odd ? ((h / 2) % 2 == 0 ? 1.0f : -1.0f) / (float) (h * h) : 0.0f;
            case 2:  return 1.0f / (float) h;
            case 3:  return odd ? 1.0f / (float) h : 0.0f;
            default:
            {
                auto bump = [h] (double centre) { return std::exp (-std::pow ((h - centre) / 2.0, 2.0)); };
                return h <= 40 ? (float) (bump (1) + 0.8 * bump (9) + 0.6 * bump (23)) : 0.0f;
            }
        }
    }

    std::array<std::array<std::vector<float>, levels>, frames> data;
};

class Synth
{
public:
    static constexpr int numVoices = 16;

    Synth() { table(); }                      // build tables off the audio thread

    void prepare (double newSampleRate)
    {
        sampleRate = newSampleRate;
        smoothing = (float) (1.0 - std::exp (-1.0 / (0.004 * sampleRate)));
        reset();
    }

    void reset()
    {
        for (auto& v : voices) v = Voice();
        snap = true;
        sustainDown = false;
        bend = 0.0f;
    }

    void noteOn (int note, float velocity, const Params& p)
    {
        Voice* chosen = nullptr;
        for (auto& v : voices)
            if (v.stage == Stage::idle) { chosen = &v; break; }

        if (chosen == nullptr)
            chosen = &*std::min_element (voices.begin(), voices.end(),
                                         [] (const Voice& a, const Voice& b) { return a.age < b.age; });

        if (chosen->stage == Stage::idle)     // a stolen voice keeps its state to avoid clicks
        {
            *chosen = Voice();
            chosen->noiseState = 0x12345u + (uint32_t) (note * 7919 + p.chaosSeed * 31);
        }

        chosen->note = note;
        chosen->velocity = velocity;
        chosen->stage = Stage::attack;
        chosen->held = true;
        chosen->age = ++noteCounter;
    }

    void noteOff (int note)
    {
        for (auto& v : voices)
            if (v.note == note && v.held)
            {
                v.held = false;
                if (! sustainDown && v.stage != Stage::idle) v.stage = Stage::release;
            }
    }

    void setSustainPedal (bool down)
    {
        sustainDown = down;
        if (! down)
            for (auto& v : voices)
                if (! v.held && v.stage != Stage::idle) v.stage = Stage::release;
    }

    void setPitchBend (float semitones) { bend = semitones; }
    void allNotesOff() { for (auto& v : voices) { v.held = false; if (v.stage != Stage::idle) v.stage = Stage::release; } }

    // ppq is the song position in quarter notes at the first sample.
    void render (float* out, int numSamples, const Params& p, double ppq, double bpm)
    {
        const double ppqPerSample = bpm / 60.0 / sampleRate;

        for (int n = 0; n < numSamples; ++n)
        {
            const auto step = (int64_t) std::floor ((ppq + n * ppqPerSample) / chaosBeats (p.chaosRate) + 1.0e-7);
            auto chaos = [&] (bool enabled, int lane)
            {
                return enabled ? p.chaosAmount * chaosValue (p.chaosSeed, step, lane) : 0.0f;
            };

            // Pitch jumps land on musical intervals; amount sets how often they happen.
            float jump = 0.0f;
            if (p.chaosPitch && std::abs (chaosValue (p.chaosSeed, step, 4)) < p.chaosAmount)
            {
                static constexpr float intervals[] = { -12, -7, -5, 3, 7, 12 };
                const float r = (chaosValue (p.chaosSeed, step, 0) + 1.0f) * 0.5f;
                jump = intervals[std::min ((int) (r * 6.0f), 5)];
            }

            const Target target {
                std::clamp (p.wtPos + chaos (p.chaosWave, 1), 0.0f, 1.0f),
                std::clamp (p.fmAmount + chaos (p.chaosFm, 2), 0.0f, 1.0f),
                std::clamp (p.cutoff * std::exp2 (4.0f * chaos (p.chaosFilter, 3)), 20.0f, (float) (sampleRate * 0.45)),
                jump, p.noise, p.resonance, p.drive, p.gain
            };

            if (snap) { current = target; snap = false; }
            else      current.approach (target, smoothing);

            float mix = 0.0f;
            for (auto& v : voices)
                if (v.stage != Stage::idle)
                    mix += renderVoice (v, p);

            mix *= 0.35f;
            const float driven = std::tanh (mix * (1.0f + 12.0f * current.drive));
            mix += current.drive * (driven - mix);
            out[n] = std::clamp (mix * current.gain, -1.0f, 1.0f);
        }
    }

private:
    enum class Stage { idle, attack, decay, release };

    struct Voice
    {
        Stage stage = Stage::idle;
        int note = -1;
        bool held = false;
        float velocity = 0.0f, env = 0.0f, ic1 = 0.0f, ic2 = 0.0f;
        double phase = 0.0, modPhase = 0.0;
        uint32_t noiseState = 1;
        uint64_t age = 0;
    };

    struct Target
    {
        float wtPos, fm, cutoff, jump, noise, resonance, drive, gain;

        void approach (const Target& t, float k)
        {
            auto go = [k] (float& a, float b) { a += k * (b - a); };
            go (wtPos, t.wtPos); go (fm, t.fm); go (cutoff, t.cutoff); go (jump, t.jump);
            go (noise, t.noise); go (resonance, t.resonance); go (drive, t.drive); go (gain, t.gain);
        }
    };

    static const Wavetable& table() { static const Wavetable t; return t; }

    float renderVoice (Voice& v, const Params& p)
    {
        const float sr = (float) sampleRate;

        if (v.stage == Stage::attack)
        {
            v.env += 1.0f / std::max (1.0f, p.attack * sr);
            if (v.env >= 1.0f) { v.env = 1.0f; v.stage = Stage::decay; }
        }
        else if (v.stage == Stage::decay)
            v.env += (p.sustain - v.env) * (1.0f - std::exp (-4.6f / std::max (1.0f, p.decay * sr)));
        else
            v.env *= std::exp (-6.9f / std::max (1.0f, p.release * sr));

        if (v.env < 1.0e-4f && (v.stage == Stage::release || (v.stage == Stage::decay && p.sustain <= 0.0f)))
        {
            v.stage = Stage::idle;
            return 0.0f;
        }

        const double freq = 440.0 * std::exp2 ((v.note - 69 + bend + current.jump) / 12.0);
        const float modulator = (float) std::sin (2.0 * pi * v.modPhase);
        double phase = v.phase + 1.2 * current.fm * modulator;
        phase -= std::floor (phase);
        float x = table().read (phase, current.wtPos, freq, sampleRate);

        v.phase += freq / sampleRate;                v.phase -= std::floor (v.phase);
        v.modPhase += freq * p.fmRatio / sampleRate; v.modPhase -= std::floor (v.modPhase);

        v.noiseState ^= v.noiseState << 13;
        v.noiseState ^= v.noiseState >> 17;
        v.noiseState ^= v.noiseState << 5;
        x += current.noise * ((float) (v.noiseState >> 8) / 8388608.0f - 1.0f);

        // State-variable filter (trapezoidal), stable under fast modulation.
        const float g = std::tan ((float) pi * current.cutoff / sr);
        const float k = 2.0f - 1.9f * current.resonance;
        const float a1 = 1.0f / (1.0f + g * (g + k)), a2 = g * a1, a3 = g * a2;
        const float v3 = x - v.ic2;
        const float band = a1 * v.ic1 + a2 * v3;
        const float low = v.ic2 + a2 * v.ic1 + a3 * v3;
        v.ic1 = 2.0f * band - v.ic1;
        v.ic2 = 2.0f * low - v.ic2;

        const float filtered = p.filterType == 0 ? low : p.filterType == 1 ? band : x - k * band - low;
        return filtered * v.env * v.velocity;
    }

    std::array<Voice, numVoices> voices;
    Target current {};
    double sampleRate = 44100.0;
    float smoothing = 0.01f, bend = 0.0f;
    bool snap = true, sustainDown = false;
    uint64_t noteCounter = 0;
};
} // namespace gremlin
