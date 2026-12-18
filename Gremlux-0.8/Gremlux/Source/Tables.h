// FFT, wavetables and drawable curves. Plain C++17.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstdint>
#include <atomic>
#include <memory>
#include <mutex>
#include <vector>

namespace gremlin
{
constexpr double pi = 3.14159265358979323846;

// In-place radix-2 FFT; size must be a power of two. The inverse is not scaled.
inline void fft (std::complex<float>* d, int n, bool inverse)
{
    for (int i = 1, j = 0; i < n; ++i)
    {
        int bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap (d[i], d[j]);
    }
    for (int len = 2; len <= n; len <<= 1)
    {
        const double angle = (inverse ? 2.0 : -2.0) * pi / len;
        const std::complex<double> step (std::cos (angle), std::sin (angle));
        for (int i = 0; i < n; i += len)
        {
            std::complex<double> w (1.0, 0.0);
            for (int k = 0; k < len / 2; ++k)
            {
                const auto a = d[i + k];
                const auto b = d[i + k + len / 2] * std::complex<float> ((float) w.real(), (float) w.imag());
                d[i + k] = a + b;
                d[i + k + len / 2] = a - b;
                w *= step;
            }
        }
    }
}

// A stack of single-cycle frames with band-limited copies for each octave.
class Wavetable
{
public:
    static constexpr int size = 2048, levels = 11, maxFrames = 64;
    using Frame = std::vector<float>;

    Wavetable() : Wavetable (std::vector<Frame> { Frame (size, 0.0f) }) {}

    explicit Wavetable (std::vector<Frame> source) : raw (std::move (source))
    {
        if (raw.empty()) raw.push_back (Frame (size, 0.0f));
        if ((int) raw.size() > maxFrames) raw.resize (maxFrames);

        std::vector<std::complex<float>> spectrum (size), work (size);
        for (auto& frame : raw)
        {
            frame.resize (size, 0.0f);
            for (auto& v : frame) v = std::isfinite (v) ? std::clamp (v, -4.0f, 4.0f) : 0.0f;

            for (int i = 0; i < size; ++i) spectrum[(size_t) i] = frame[(size_t) i];
            fft (spectrum.data(), size, false);
            spectrum[0] = 0.0f;

            std::array<Frame, levels> mips;
            for (int l = 0; l < levels; ++l)
            {
                const int top = std::max (1, std::min (1024 >> l, size / 2 - 1));
                work = spectrum;
                for (int h = top + 1; h <= size - top - 1; ++h) work[(size_t) h] = 0.0f;
                fft (work.data(), size, true);
                mips[(size_t) l].resize (size);
                for (int i = 0; i < size; ++i) mips[(size_t) l][(size_t) i] = work[(size_t) i].real() / size;
            }
            data.push_back (std::move (mips));
        }
    }

    int numFrames() const { return (int) raw.size(); }
    const std::vector<Frame>& frames() const { return raw; }

    static int levelFor (double frequency, double sampleRate)
    {
        int level = 0;
        double top = 1023.0 * frequency;
        while (level < levels - 1 && top > sampleRate * 0.5) { top *= 0.5; ++level; }
        return level;
    }

    // phase in [0, 1), pos in [0, 1] morphs across the frames.
    float read (double phase, float pos, int level) const
    {
        const int count = (int) data.size();
        const float framePos = std::clamp (pos, 0.0f, 1.0f) * (float) (count - 1);
        const int f0 = std::min ((int) framePos, std::max (0, count - 2));
        const float mix = framePos - (float) f0;

        const double index = phase * size;
        const int whole = (int) index;
        const int i0 = whole & (size - 1), i1 = (i0 + 1) & (size - 1);
        const float frac = (float) (index - whole);

        auto lookup = [&] (int f)
        {
            const auto& t = data[(size_t) f][(size_t) level];
            return t[(size_t) i0] + frac * (t[(size_t) i1] - t[(size_t) i0]);
        };
        const float a = lookup (f0);
        return count > 1 ? a + mix * (lookup (f0 + 1) - a) : a;
    }

private:
    std::vector<Frame> raw;
    std::vector<std::array<Frame, levels>> data;
};

inline void normalise (Wavetable::Frame& f)
{
    float mean = 0.0f, peak = 0.0f;
    for (float v : f) mean += v;
    mean /= (float) f.size();
    for (float& v : f) { v -= mean; peak = std::max (peak, std::abs (v)); }
    if (peak > 1.0e-6f) for (float& v : f) v /= peak;
}

template <typename Fn>
Wavetable::Frame additive (Fn amplitude, int harmonics)
{
    std::vector<std::complex<float>> s (Wavetable::size);
    for (int h = 1; h <= harmonics; ++h)
    {
        const float a = amplitude (h);
        s[(size_t) h] = { 0.0f, -a };
        s[(size_t) (Wavetable::size - h)] = { 0.0f, a };
    }
    fft (s.data(), Wavetable::size, true);
    Wavetable::Frame f (Wavetable::size);
    for (int i = 0; i < Wavetable::size; ++i) f[(size_t) i] = s[(size_t) i].real();
    normalise (f);
    return f;
}

constexpr int numFactoryTables = 7, numUserTables = 4;

inline std::shared_ptr<const Wavetable> makeFactoryTable (int which)
{
    std::vector<Wavetable::Frame> frames;
    auto bump = [] (float h, float centre, float width) { return std::exp (-std::pow ((h - centre) / width, 2.0f)); };
    uint32_t seed = 0x6b8b4567u + (uint32_t) which;
    auto random = [&seed] { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return (float) (seed >> 8) / 16777216.0f; };

    if (which == 0)       // sine, triangle, saw, square, vocal
    {
        frames.push_back (additive ([] (int h) { return h == 1 ? 1.0f : 0.0f; }, 1));
        frames.push_back (additive ([] (int h) { return (h & 1) ? ((h / 2) % 2 == 0 ? 1.0f : -1.0f) / (float) (h * h) : 0.0f; }, 1023));
        frames.push_back (additive ([] (int h) { return 1.0f / (float) h; }, 1023));
        frames.push_back (additive ([] (int h) { return (h & 1) ? 1.0f / (float) h : 0.0f; }, 1023));
        frames.push_back (additive ([&] (int h) { return bump ((float) h, 1, 2) + 0.8f * bump ((float) h, 9, 2) + 0.6f * bump ((float) h, 23, 2); }, 40));
    }
    else
    {
        for (int f = 0; f < 16; ++f)
        {
            const float t = (float) f / 15.0f;
            if (which == 1)
            {
                Wavetable::Frame w (Wavetable::size);
                for (int i = 0; i < Wavetable::size; ++i) w[(size_t) i] = i < Wavetable::size * (0.5f - 0.47f * t) ? 1.0f : -1.0f;
                normalise (w);
                frames.push_back (w);
            }
            else if (which == 2)
                frames.push_back (additive ([&] (int h) { return 0.3f / (float) h + bump ((float) h, 3 + 9 * t, 1.5f)
                                                                 + 0.7f * bump ((float) h, 24 - 13 * t, 2.5f); }, 60));
            else if (which == 3)
                frames.push_back (additive ([&] (int h) { return (h == 1 || h % (3 + f) == 0 || h % 7 == 0) ? 1.0f / std::sqrt ((float) h) : 0.0f; }, 80));
            else if (which == 4)
            {
                Wavetable::Frame w (Wavetable::size);
                const float steps = 3.0f + 29.0f * t;
                for (int i = 0; i < Wavetable::size; ++i)
                    w[(size_t) i] = std::round (std::sin (2.0f * (float) pi * (float) i / Wavetable::size * (1.0f + std::floor (t * 3.0f))) * steps) / steps;
                normalise (w);
                frames.push_back (w);
            }
            else if (which == 5)
                frames.push_back (additive ([&] (int h) { return (h == 1 || h == 2 || h == 4) ? 1.0f - 0.2f * (float) (h - 1) * (1 - t)
                                                               : (h == 3 || h == 6 || h == 8 || h == 12 || h == 16) ? t : 0.0f; }, 16));
            else
            {
                Wavetable::Frame w (Wavetable::size);
                float held = 0.0f;
                const int hold = 8 + (int) (random() * 120.0f);
                for (int i = 0; i < Wavetable::size; ++i)
                {
                    if (i % hold == 0) held = random() * 2.0f - 1.0f;
                    w[(size_t) i] = held * t + std::sin (2.0f * (float) pi * (float) i / Wavetable::size) * (1.0f - t);
                }
                normalise (w);
                frames.push_back (w);
            }
        }
    }
    return std::make_shared<const Wavetable> (std::move (frames));
}

inline std::shared_ptr<const Wavetable> factoryTable (int which)
{
    static const auto tables = []
    {
        std::array<std::shared_ptr<const Wavetable>, numFactoryTables> t;
        for (int i = 0; i < numFactoryTables; ++i) t[(size_t) i] = makeFactoryTable (i);
        return t;
    }();
    return tables[(size_t) std::clamp (which, 0, numFactoryTables - 1)];
}


// ---- Wavetable packs: generated on demand, never stored ----
constexpr int numClassicTables = numFactoryTables + numUserTables;
constexpr int numPackTables = 121;
constexpr int numTables = numClassicTables + numPackTables;
constexpr int numPackCategories = 10;
inline const char* packCategory (int i) { static const char* c[] = { "Analog", "FM", "Vocal", "Harmonic", "Metal", "Digital", "Bass", "Hyper", "Organic", "Random" }; return c[std::clamp (i, 0, numPackCategories - 1)]; }

enum PackGen { gSawSq, gPwm, gSync, gStack, gFm, gFmFb, gVowel, gComb, gOddEven, gPrimes, gSeries, gBell, gFold, gCheb, gQuant, gRandSpec, gPd, gRing, gPluck, gBloom, gOrgan, gGrowl, gWobble, gTilt, gScream, gNoiseMix, gStairs, gPulseTrain };
struct PackDef { const char* category; const char* name; int gen; float a, b; int seed; };
inline const std::array<PackDef, numPackTables>& packDefs()
{
    static const std::array<PackDef, numPackTables> d {{
        { "Analog", "Saw to Square", gSawSq, 0.0f, 0.0f, 0 },
        { "Analog", "Saw to Square Odd", gSawSq, 1.0f, 0.0f, 0 },
        { "Analog", "PWM Wide", gPwm, 0.5f, 0.08f, 0 },
        { "Analog", "PWM Narrow", gPwm, 0.25f, 0.02f, 0 },
        { "Analog", "PWM Pinch", gPwm, 0.05f, 0.5f, 0 },
        { "Analog", "Hard Sync Low", gSync, 3.0f, 0.0f, 0 },
        { "Analog", "Hard Sync High", gSync, 7.0f, 0.0f, 0 },
        { "Analog", "Sync Square", gSync, 5.0f, 1.0f, 0 },
        { "Analog", "Super Soft", gStack, 0.4f, 0.0f, 0 },
        { "Analog", "Super Wide", gStack, 1.2f, 0.0f, 0 },
        { "Analog", "Super Wild", gStack, 3.0f, 0.0f, 0 },
        { "Analog", "Tilt Down", gTilt, 1.0f, 0.0f, 0 },
        { "Analog", "Tilt Steep", gTilt, 2.0f, 0.0f, 0 },
        { "FM", "FM 1 to 1", gFm, 1.0f, 3.0f, 0 },
        { "FM", "FM 1 to 2", gFm, 2.0f, 4.0f, 0 },
        { "FM", "FM 1 to 3", gFm, 3.0f, 5.0f, 0 },
        { "FM", "FM 1 to 4", gFm, 4.0f, 3.0f, 0 },
        { "FM", "FM 1 to 5", gFm, 5.0f, 6.0f, 0 },
        { "FM", "FM 1 to 7", gFm, 7.0f, 8.0f, 0 },
        { "FM", "FM Deep 2", gFm, 2.0f, 12.0f, 0 },
        { "FM", "FM Deep 3", gFm, 3.0f, 14.0f, 0 },
        { "FM", "FM Glass 6", gFm, 6.0f, 5.0f, 0 },
        { "FM", "FM Rough 9", gFm, 9.0f, 7.0f, 0 },
        { "FM", "Feedback Light", gFmFb, 0.9f, 0.0f, 0 },
        { "FM", "Feedback Medium", gFmFb, 1.7f, 0.0f, 0 },
        { "FM", "Feedback Heavy", gFmFb, 2.6f, 0.0f, 0 },
        { "FM", "Feedback Wreck", gFmFb, 3.4f, 0.0f, 0 },
        { "Vocal", "Ah to Eh", gVowel, 0.0f, 1.0f, 0 },
        { "Vocal", "Eh to Ee", gVowel, 1.0f, 2.0f, 0 },
        { "Vocal", "Ee to Oh", gVowel, 2.0f, 3.0f, 0 },
        { "Vocal", "Oh to Oo", gVowel, 3.0f, 4.0f, 0 },
        { "Vocal", "Oo to Ah", gVowel, 4.0f, 0.0f, 0 },
        { "Vocal", "Ah to Ee", gVowel, 0.0f, 2.0f, 0 },
        { "Vocal", "Ah to Oo", gVowel, 0.0f, 4.0f, 0 },
        { "Vocal", "Eh to Oh", gVowel, 1.0f, 3.0f, 0 },
        { "Vocal", "Ee to Oo", gVowel, 2.0f, 4.0f, 0 },
        { "Vocal", "Oh to Eh", gVowel, 3.0f, 1.0f, 0 },
        { "Vocal", "Oo to Ee", gVowel, 4.0f, 2.0f, 0 },
        { "Vocal", "Ee to Ah", gVowel, 2.0f, 0.0f, 0 },
        { "Harmonic", "Comb Slow", gComb, 1.0f, 0.05f, 0 },
        { "Harmonic", "Comb Mid", gComb, 1.0f, 0.12f, 0 },
        { "Harmonic", "Comb Fast", gComb, 1.0f, 0.3f, 0 },
        { "Harmonic", "Comb Wide", gComb, 1.0f, 0.5f, 0 },
        { "Harmonic", "Odd Grows Even", gOddEven, 0.0f, 0.0f, 0 },
        { "Harmonic", "Even Fades Out", gOddEven, 1.0f, 0.0f, 0 },
        { "Harmonic", "Primes Soft", gPrimes, 1.0f, 0.0f, 0 },
        { "Harmonic", "Primes Bright", gPrimes, 0.4f, 0.0f, 0 },
        { "Harmonic", "Primes Dark", gPrimes, 1.6f, 0.0f, 0 },
        { "Harmonic", "Fibonacci", gSeries, 0.0f, 0.0f, 0 },
        { "Harmonic", "Squares", gSeries, 1.0f, 0.0f, 0 },
        { "Harmonic", "Triangular", gSeries, 2.0f, 0.0f, 0 },
        { "Harmonic", "Octaves", gSeries, 3.0f, 0.0f, 0 },
        { "Metal", "Bell Classic", gBell, 0.0f, 1.0f, 0 },
        { "Metal", "Bell Hollow", gBell, 1.0f, 1.0f, 0 },
        { "Metal", "Bell Shiny", gBell, 2.0f, 1.0f, 0 },
        { "Metal", "Bell Long", gBell, 0.0f, 0.4f, 0 },
        { "Metal", "Gong", gBell, 1.0f, 0.3f, 0 },
        { "Metal", "Ring Mod 3", gRing, 3.0f, 0.0f, 0 },
        { "Metal", "Ring Mod 5", gRing, 5.0f, 0.0f, 0 },
        { "Metal", "Ring Mod 8", gRing, 8.0f, 0.0f, 0 },
        { "Metal", "Ring Mod 13", gRing, 13.0f, 0.0f, 0 },
        { "Metal", "Pulse Train Light", gPulseTrain, 6.0f, 0.0f, 0 },
        { "Metal", "Pulse Train Dense", gPulseTrain, 16.0f, 0.0f, 0 },
        { "Metal", "Pulse Train Clang", gPulseTrain, 11.0f, 0.0f, 0 },
        { "Digital", "Fold Mild", gFold, 3.0f, 0.0f, 0 },
        { "Digital", "Fold Hard", gFold, 8.0f, 0.0f, 0 },
        { "Digital", "Fold Insane", gFold, 18.0f, 0.0f, 0 },
        { "Digital", "Chebyshev 6", gCheb, 6.0f, 0.0f, 0 },
        { "Digital", "Chebyshev 12", gCheb, 12.0f, 0.0f, 0 },
        { "Digital", "Chebyshev 24", gCheb, 24.0f, 0.0f, 0 },
        { "Digital", "Quantize Sine", gQuant, 0.0f, 3.0f, 0 },
        { "Digital", "Quantize Saw", gQuant, 1.0f, 3.0f, 0 },
        { "Digital", "Quantize Tri", gQuant, 2.0f, 2.5f, 0 },
        { "Digital", "Quantize Brutal", gQuant, 1.0f, 2.0f, 0 },
        { "Digital", "Phase Dist Low", gPd, 3.0f, 0.0f, 0 },
        { "Digital", "Phase Dist High", gPd, 11.0f, 0.0f, 0 },
        { "Digital", "Phase Dist Sharp", gPd, 8.0f, 1.0f, 0 },
        { "Digital", "Stairs 6", gStairs, 6.0f, 0.0f, 0 },
        { "Digital", "Stairs 12", gStairs, 12.0f, 0.0f, 0 },
        { "Bass", "Growl Slow", gGrowl, 8.0f, 0.0f, 0 },
        { "Bass", "Growl Mid", gGrowl, 16.0f, 0.0f, 0 },
        { "Bass", "Growl Wide", gGrowl, 28.0f, 0.0f, 0 },
        { "Bass", "Growl Dirty", gGrowl, 40.0f, 0.0f, 0 },
        { "Bass", "Wobble Short", gWobble, 6.0f, 0.0f, 0 },
        { "Bass", "Wobble Mid", gWobble, 12.0f, 0.0f, 0 },
        { "Bass", "Wobble Long", gWobble, 24.0f, 0.0f, 0 },
        { "Bass", "Wobble Talk", gWobble, 34.0f, 0.0f, 0 },
        { "Bass", "Scream Low", gScream, 2.0f, 0.0f, 0 },
        { "Bass", "Scream High", gScream, 6.0f, 0.0f, 0 },
        { "Hyper", "Candy Saw", gStack, 0.8f, 0.0f, 0 },
        { "Hyper", "Sugar Pluck", gPluck, 10.0f, 0.0f, 0 },
        { "Hyper", "Glass Pad", gBell, 2.0f, 0.6f, 0 },
        { "Hyper", "Laser Sync", gSync, 11.0f, 0.0f, 0 },
        { "Hyper", "Screamer", gScream, 10.0f, 0.0f, 0 },
        { "Hyper", "Vox Glitch", gVowel, 0.0f, 3.0f, 0 },
        { "Hyper", "Chrome Fold", gFold, 5.0f, 0.0f, 0 },
        { "Hyper", "Bubble FM", gFm, 3.0f, 9.0f, 0 },
        { "Hyper", "Pixel Quant", gQuant, 2.0f, 4.0f, 0 },
        { "Hyper", "Sparkle Primes", gPrimes, 0.3f, 0.0f, 0 },
        { "Organic", "Pluck Soft", gPluck, 30.0f, 0.0f, 0 },
        { "Organic", "Pluck Bright", gPluck, 14.0f, 0.0f, 0 },
        { "Organic", "Pluck Glassy", gPluck, 6.0f, 0.0f, 0 },
        { "Organic", "Brass Bloom", gBloom, 14.0f, 0.0f, 0 },
        { "Organic", "Brass Stab", gBloom, 8.0f, 0.0f, 0 },
        { "Organic", "Reed Bloom", gBloom, 22.0f, 0.0f, 0 },
        { "Organic", "Flute Bloom", gBloom, 5.0f, 0.0f, 0 },
        { "Organic", "Organ Drawbars A", gOrgan, 0.0f, 0.0f, 11 },
        { "Organic", "Organ Drawbars B", gOrgan, 0.0f, 0.0f, 23 },
        { "Organic", "Organ Drawbars C", gOrgan, 0.0f, 0.0f, 37 },
        { "Random", "Random Spectrum 1", gRandSpec, 0.6799999999999999f, 0.0f, 101 },
        { "Random", "Random Spectrum 2", gRandSpec, 0.86f, 0.0f, 202 },
        { "Random", "Random Spectrum 3", gRandSpec, 1.04f, 0.0f, 303 },
        { "Random", "Random Spectrum 4", gRandSpec, 1.22f, 0.0f, 404 },
        { "Random", "Random Spectrum 5", gRandSpec, 1.4f, 0.0f, 505 },
        { "Random", "Random Spectrum 6", gRandSpec, 1.58f, 0.0f, 606 },
        { "Random", "Random Spectrum 7", gRandSpec, 1.76f, 0.0f, 707 },
        { "Random", "Random Spectrum 8", gRandSpec, 1.94f, 0.0f, 808 },
        { "Random", "Glitch Hold 5", gNoiseMix, 24.0f, 0.0f, 5 },
        { "Random", "Glitch Hold 9", gNoiseMix, 60.0f, 0.0f, 9 },
        { "Random", "Glitch Hold 13", gNoiseMix, 6.0f, 0.0f, 13 },
        { "Random", "Glitch Hold 17", gNoiseMix, 110.0f, 0.0f, 17 } }};
    return d;
}

inline const char* tableName (int i)
{
    static const char* names[] = { "Basic", "Pulse", "Vowel", "Metal", "Digital", "Organ", "Glitch", "User 1", "User 2", "User 3", "User 4" };
    if (i >= numClassicTables) return packDefs()[(size_t) std::min (i - numClassicTables, numPackTables - 1)].name;
    return names[std::clamp (i, 0, numClassicTables - 1)];
}
inline const char* tableCategory (int i)
{
    if (i < numFactoryTables) return "Classic";
    if (i < numClassicTables) return "User";
    return packDefs()[(size_t) std::min (i - numClassicTables, numPackTables - 1)].category;
}

// One frame of a pack table. "t" runs from 0 to 1 across the frames.
inline Wavetable::Frame packFrame (const PackDef& d, float t, int frame)
{
    constexpr int N = Wavetable::size;
    constexpr float tau = 2.0f * (float) pi;
    auto hash = [] (uint32_t x) { x ^= x << 13; x ^= x >> 17; x ^= x << 5; x *= 2654435761u; x ^= x >> 15; return (float) (x & 0xffffff) / 16777216.0f; };
    auto bump = [] (float h, float centre, float width) { return std::exp (-std::pow ((h - centre) / width, 2.0f)); };
    auto lerp = [] (float a, float b, float x) { return a + (b - a) * x; };
    auto build = [&] (auto fn)       // fn: x in [0,1) to a value
    {
        Wavetable::Frame w ((size_t) N);
        for (int i = 0; i < N; ++i) w[(size_t) i] = fn ((float) i / N);
        normalise (w);
        return w;
    };
    // Sine series with a phase for each harmonic.
    auto series = [&] (auto amp, auto phase, int harmonics)
    {
        std::vector<std::complex<float>> s ((size_t) N);
        for (int h = 1; h <= harmonics; ++h)
        {
            const float a = amp (h);
            s[(size_t) h] = std::polar (a, phase (h) - (float) pi * 0.5f);
            s[(size_t) (N - h)] = std::conj (s[(size_t) h]);
        }
        fft (s.data(), N, true);
        Wavetable::Frame f ((size_t) N);
        for (int i = 0; i < N; ++i) f[(size_t) i] = s[(size_t) i].real();
        normalise (f);
        return f;
    };
    auto flat = [] (int) { return 0.0f; };
    auto isPrime = [] (int n) { if (n < 2) return false; for (int k = 2; k * k <= n; ++k) if (n % k == 0) return false; return true; };
    const float a = d.a, b = d.b;
    const uint32_t seed = (uint32_t) d.seed * 7919u + 13u;

    switch (d.gen)
    {
        case gSawSq:   return series ([&] (int h) { return (h & 1) ? 1.0f / h : (d.a > 0.5f ? 1.0f - t : t) / (float) h; }, flat, 600);
        case gPwm:     return build ([&] (float x) { return x < lerp (a, b, t) ? 1.0f : -1.0f; });
        case gSync:    return build ([&] (float x) { const float ph = std::fmod (x * (1.0f + t * a), 1.0f); return b > 0.5f ? (ph < 0.5f ? 1.0f : -1.0f) : 2.0f * ph - 1.0f; });
        case gStack:   return series ([] (int h) { return 1.0f / (float) h; }, [&] (int h) { return t * a * tau * hash ((uint32_t) h * 31u + 7u); }, 500);
        case gFm:      return build ([&] (float x) { return std::sin (tau * x + t * b * std::sin (tau * std::round (a) * x)); });
        case gFmFb:
        {
            Wavetable::Frame w ((size_t) N);
            float prev = 0.0f;
            for (int pass = 0; pass < 2; ++pass)
                for (int i = 0; i < N; ++i) { prev = std::sin (tau * (float) i / N + t * a * prev); w[(size_t) i] = prev; }
            normalise (w);
            return w;
        }
        case gVowel:
        {
            static constexpr float v[5][3] = { { 730, 1090, 2440 }, { 530, 1840, 2480 }, { 270, 2290, 3010 }, { 570, 840, 2410 }, { 300, 870, 2240 } };
            const int from = (int) a, to = (int) b;
            float f[3];
            for (int i = 0; i < 3; ++i) f[i] = lerp (v[from][i], v[to][i], t);
            return series ([&] (int h) { return 0.15f / (float) h + bump ((float) h, f[0] / 120.0f, 1.5f) + 0.7f * bump ((float) h, f[1] / 120.0f, 2.2f) + 0.4f * bump ((float) h, f[2] / 120.0f, 3.0f); }, flat, 100);
        }
        case gComb:    return series ([&] (int h) { return (0.5f + 0.5f * std::cos (tau * (float) h * (0.02f + t * b))) / (float) h; }, flat, 300);
        case gOddEven: return series ([&] (int h) { const float w = (h & 1) ? (a > 0.5f ? 1.0f - t : 1.0f) : (a > 0.5f ? 1.0f : t); return w / (float) h; }, flat, 300);
        case gPrimes:  return series ([&] (int h) { return (h == 1 || (isPrime (h) && h < 3 + (int) (t * 90.0f))) ? 1.0f / std::pow ((float) h, a) : 0.0f; }, flat, 100);
        case gSeries:
        {
            auto member = [&] (int h)
            {
                const int m = (int) a;
                if (m == 0) { int x = 1, y = 2; while (y < h) { const int z = x + y; x = y; y = z; } return h == 1 || h == 2 || y == h; }
                if (m == 1) { const int r = (int) std::round (std::sqrt ((float) h)); return r * r == h; }
                if (m == 2) { int k = 1, s = 1; while (s < h) { ++k; s += k; } return s == h; }
                return (h & (h - 1)) == 0;
            };
            const int top = 4 + (int) (t * 60.0f);
            return series ([&] (int h) { return member (h) && h <= top * (a == 3 ? 4 : 1) ? 1.0f / std::sqrt ((float) h) : 0.0f; }, flat, 300);
        }
        case gBell:
        {
            static const std::vector<int> sets[3] = { { 1, 2, 3, 4, 5, 6, 8, 10, 12 }, { 1, 3, 4, 6, 7, 9, 11, 14 }, { 1, 2, 5, 7, 8, 11, 13, 17 } };
            const auto& s = sets[(size_t) a];
            std::vector<float> weight (64, 0.0f);
            for (size_t i = 0; i < s.size(); ++i) weight[(size_t) s[i]] = (1.0f / (1.0f + (float) i * 0.5f)) * std::max (0.0f, 1.0f - t * b * (float) i / (float) s.size());
            return series ([&] (int h) { return h < 64 ? weight[(size_t) h] : 0.0f; }, [&] (int h) { return tau * hash ((uint32_t) h) * 0.2f; }, 63);
        }
        case gFold:    return build ([&] (float x) { return std::sin ((1.0f + t * a) * std::sin (tau * x)); });
        case gCheb:    { const float n = 1.0f + std::floor (t * a); return build ([&] (float x) { return std::cos (n * std::acos (std::clamp (std::sin (tau * x), -1.0f, 1.0f))); }); }
        case gQuant:
        {
            const float steps = lerp (24.0f, b, t);
            return build ([&] (float x)
            {
                const float base = a < 0.5f ? std::sin (tau * x) : a < 1.5f ? 2.0f * x - 1.0f : 1.0f - 4.0f * std::abs (x - 0.5f);
                return std::round (base * steps) / steps;
            });
        }
        case gRandSpec:
        {
            std::vector<float> r1 (64), r2 (64);
            for (int h = 1; h < 64; ++h) { r1[(size_t) h] = std::pow (hash (seed + (uint32_t) h), 2.0f); r2[(size_t) h] = std::pow (hash (seed * 3u + (uint32_t) h + 500u), 2.0f); }
            return series ([&] (int h) { return lerp (r1[(size_t) h], r2[(size_t) h], t) / std::pow ((float) h, a * 0.5f); }, [&] (int h) { return tau * hash (seed + 99u + (uint32_t) h); }, 63);
        }
        case gPd:      return build ([&] (float x) { const float win = b > 0.5f ? (1.0f - x) * (1.0f - x) : 1.0f - x; return win * std::sin (tau * x * (1.0f + t * a)); });
        case gRing:    return build ([&] (float x) { return lerp (std::sin (tau * x), std::sin (tau * x) * std::sin (tau * std::round (a) * x), t); });
        case gPluck:   return series ([&] (int h) { return std::exp (-t * (float) h / (a * 0.35f)) / (float) h; }, flat, 300);
        case gBloom:   return series ([&] (int h) { return bump ((float) h, 1.0f + t * a, 2.5f + t * 2.0f) + 0.2f / (float) h; }, flat, 120);
        case gOrgan:
        {
            static constexpr int bars[] = { 1, 2, 3, 4, 5, 6, 8 };
            std::vector<float> w1 (64, 0.0f), w2 (64, 0.0f);
            for (int h : bars) { w1[(size_t) h] = hash (seed + (uint32_t) h); w2[(size_t) h] = hash (seed + 70u + (uint32_t) h); }
            w1[1] = w2[1] = 1.0f;
            return series ([&] (int h) { return h < 64 ? lerp (w1[(size_t) h], w2[(size_t) h], t) : 0.0f; }, flat, 8);
        }
        case gGrowl:   return series ([&] (int h) { return (1.0f / (float) h) * (1.0f + 4.0f * bump ((float) h, 2.0f + t * a, 2.0f)) * ((h & 1) ? 1.0f : 0.6f); }, flat, 200);
        case gWobble:  return series ([&] (int h) { return (1.0f / (float) h) * (0.2f + 3.0f * bump ((float) h, 1.0f + t * a, 1.2f)); }, flat, 200);
        case gTilt:    return series ([&] (int h) { return std::pow ((float) h, -(0.2f + a * (2.0f * (1.0f - t)))); }, flat, 400);
        case gScream:  return build ([&] (float x) { return std::sin ((float) pi * (1.0f + t * a) * (2.0f * x - 1.0f)); });
        case gNoiseMix:
        {
            const int hold = std::max (2, (int) a);
            std::vector<float> held ((size_t) N);
            float v = 0;
            for (int i = 0; i < N; ++i) { if (i % hold == 0) v = hash (seed + (uint32_t) (i / hold)) * 2.0f - 1.0f; held[(size_t) i] = v; }
            return build ([&] (float x) { return held[(size_t) std::min (N - 1, (int) (x * N))] * t + std::sin (tau * x) * (1.0f - t); });
        }
        case gStairs:  return build ([&] (float x) { const float steps = lerp (3.0f, a, t); return std::floor (x * steps) / steps * 2.0f - 1.0f; });
        default:
        {
            const float count = 1.0f + std::floor (t * a);
            return build ([&] (float x) { return std::fmod (x * count, 1.0f) < 0.07f ? 1.0f : 0.0f; });
        }
    }
    (void) frame;
}

inline std::shared_ptr<const Wavetable> makePackTable (int k)
{
    std::vector<Wavetable::Frame> frames;
    for (int f = 0; f < 16; ++f) frames.push_back (packFrame (packDefs()[(size_t) k], (float) f / 15.0f, f));
    return std::make_shared<const Wavetable> (std::move (frames));
}

// Pack tables are built by a background thread the first time a sound asks for one; until then the audio uses Basic.
struct PackRegistry
{
    std::array<std::atomic<const Wavetable*>, numPackTables> built {};
    std::array<std::atomic<bool>, numPackTables> wanted {}, busy {};
    std::mutex lock;
    std::vector<std::shared_ptr<const Wavetable>> owned;      // never freed: the audio thread may still be reading
};
inline PackRegistry& packRegistry() { static PackRegistry r; return r; }
inline const Wavetable* packTable (int k)
{
    auto& r = packRegistry();
    k = std::clamp (k, 0, numPackTables - 1);
    const auto* t = r.built[(size_t) k].load (std::memory_order_acquire);
    if (t == nullptr) r.wanted[(size_t) k].store (true, std::memory_order_relaxed);
    return t;
}
// Builds whatever has been asked for. Returns how many it built.
inline int buildWantedPacks (bool everything = false)
{
    auto& r = packRegistry();
    int count = 0;
    for (int k = 0; k < numPackTables; ++k)
    {
        if (r.built[(size_t) k].load() != nullptr || ! (everything || r.wanted[(size_t) k].load())) continue;
        if (r.busy[(size_t) k].exchange (true)) continue;
        auto table = makePackTable (k);
        { std::lock_guard<std::mutex> g (r.lock); r.owned.push_back (table); }
        r.built[(size_t) k].store (table.get(), std::memory_order_release);
        r.busy[(size_t) k].store (false);
        ++count;
    }
    return count;
}

// Slice any mono recording into frames. Multiples of 2048 are used as they are.
inline std::shared_ptr<const Wavetable> tableFromSamples (const std::vector<float>& s)
{
    constexpr int n = Wavetable::size;
    std::vector<Wavetable::Frame> frames;
    if (s.size() < 2) return std::make_shared<const Wavetable>();

    const bool exact = s.size() % n == 0;
    const int count = exact ? (int) std::min<size_t> (s.size() / n, Wavetable::maxFrames)
                            : (int) std::clamp<size_t> (s.size() / n, 1, Wavetable::maxFrames);
    for (int f = 0; f < count; ++f)
    {
        Wavetable::Frame w (n);
        const size_t start = exact ? (size_t) f * n
                                   : (count > 1 ? (size_t) f * (s.size() - std::min<size_t> (n, s.size())) / (size_t) (count - 1) : 0);
        for (int i = 0; i < n; ++i)
        {
            if (s.size() >= (size_t) n) w[(size_t) i] = s[std::min (start + (size_t) i, s.size() - 1)];
            else                        // a very short file is stretched to one cycle
            {
                const double x = (double) i * (double) s.size() / n;
                const size_t a = (size_t) x, b = (a + 1) % s.size();
                w[(size_t) i] = s[a] + (float) (x - (double) a) * (s[b] - s[a]);
            }
        }
        if (! exact && s.size() > (size_t) n)   // fade the seam so it loops cleanly
            for (int i = 0; i < 64; ++i)
            {
                const float g = (float) i / 64.0f;
                w[(size_t) i] *= g;
                w[(size_t) (n - 1 - i)] *= g;
            }
        normalise (w);
        frames.push_back (std::move (w));
    }
    return std::make_shared<const Wavetable> (std::move (frames));
}

// Editable curves: points from x = 0 to 1; "curve" bends the line leaving that point.
struct Point { float x = 0, y = 0, curve = 0; };
using Points = std::vector<Point>;

inline float pointValue (const Points& p, float x)
{
    if (p.empty()) return 0.0f;
    if (x <= p.front().x) return p.front().y;
    for (size_t i = 1; i < p.size(); ++i)
        if (x < p[i].x)
        {
            const auto &a = p[i - 1], &b = p[i];
            float t = (x - a.x) / std::max (1.0e-6f, b.x - a.x);
            if (std::abs (a.curve) > 0.001f) t = std::pow (t, std::exp2 (a.curve * 3.0f));
            return a.y + (b.y - a.y) * t;
        }
    return p.back().y;
}

inline void renderPoints (const Points& p, float* out, int n)
{
    for (int i = 0; i < n; ++i) out[i] = std::clamp (pointValue (p, (float) i / (float) n), 0.0f, 1.0f);
}

// Fewest points that stay within "tolerance" of the samples (Douglas-Peucker).
inline Points pointsFromSamples (const float* s, int n, float tolerance, int maxPoints = 64)
{
    for (;; tolerance *= 1.5f)
    {
        std::vector<char> keep ((size_t) n, 0);
        keep[0] = keep[(size_t) n - 1] = 1;
        std::vector<std::pair<int, int>> todo { { 0, n - 1 } };
        while (! todo.empty())
        {
            const auto [a, b] = todo.back();
            todo.pop_back();
            int worst = -1; float error = tolerance;
            for (int i = a + 1; i < b; ++i)
            {
                const float e = std::abs (s[i] - (s[a] + (s[b] - s[a]) * (float) (i - a) / (float) (b - a)));
                if (e > error) { error = e; worst = i; }
            }
            if (worst >= 0) { keep[(size_t) worst] = 1; todo.push_back ({ a, worst }); todo.push_back ({ worst, b }); }
        }
        Points p;
        for (int i = 0; i < n; ++i)
            if (keep[(size_t) i]) p.push_back ({ i == n - 1 ? 1.0f : (float) i / (float) n, s[i], 0.0f });
        if ((int) p.size() <= maxPoints) return p;
    }
}

// Custom filter: gain (0..1) from five octaves below the cutoff to five above.
constexpr int curvePoints = 64, numUserFilters = 2;
using FilterCurve = std::array<float, curvePoints>;

// Turn an impulse response (any short WAV) into a filter curve.
inline FilterCurve curveFromImpulse (const std::vector<float>& s, double sampleRate)
{
    constexpr int n = 8192;
    std::vector<std::complex<float>> d (n);
    for (size_t i = 0; i < std::min<size_t> (s.size(), n); ++i) d[i] = s[i];
    fft (d.data(), n, false);

    FilterCurve c {};
    float peak = 1.0e-9f;
    for (int p = 0; p < curvePoints; ++p)
    {
        auto bin = [&] (double point) { return (int) std::clamp (1000.0 * std::pow (2.0, point / (curvePoints - 1) * 10.0 - 5.0) / sampleRate * n, 1.0, n / 2 - 1.0); };
        const int lo = bin (p - 0.5), hi = std::max (lo, bin (p + 0.5));
        float sum = 0.0f;
        for (int b = lo; b <= hi; ++b) sum += std::abs (d[(size_t) b]);
        c[(size_t) p] = sum / (float) (hi - lo + 1);
        peak = std::max (peak, c[(size_t) p]);
    }
    for (float& v : c)      // store on a 48 dB scale
        v = std::clamp (1.0f + 20.0f * std::log10 (std::max (v / peak, 1.0e-6f)) / 48.0f, 0.0f, 1.0f);
    return c;
}

inline float curveGain (float stored) { return stored <= 0.001f ? 0.0f : std::pow (10.0f, (stored - 1.0f) * 48.0f / 20.0f); }
} // namespace gremlin
