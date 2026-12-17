// FFT, wavetables and drawable curves. Plain C++17.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstdint>
#include <memory>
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

constexpr int numFactoryTables = 7, numUserTables = 4, numTables = numFactoryTables + numUserTables;

inline const char* tableName (int i)
{
    static const char* names[] = { "Basic", "Pulse", "Vowel", "Metal", "Digital", "Organ", "Glitch",
                                   "User 1", "User 2", "User 3", "User 4" };
    return names[std::clamp (i, 0, numTables - 1)];
}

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
