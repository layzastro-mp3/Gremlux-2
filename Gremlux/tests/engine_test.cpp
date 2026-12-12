#include "../Source/Engine.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>

using namespace gremlin;

static int failures = 0;
static void check (bool ok, const char* what) { std::printf ("%s  %s\n", ok ? "PASS" : "FAIL", what); if (! ok) ++failures; }

static std::vector<float> run (const Params& p, int block, double seconds = 2.0, int note = 57)
{
    Synth s; s.prepare (48000.0);
    s.noteOn (note, 1.0f, p);
    std::vector<float> out ((size_t) (48000 * seconds));
    for (size_t i = 0; i < out.size(); i += (size_t) block)
        s.render (out.data() + i, (int) std::min<size_t> ((size_t) block, out.size() - i), p,
                  (double) i / 48000.0 * 140.0 / 60.0, 140.0);
    return out;
}

static float difference (const std::vector<float>& a, const std::vector<float>& b)
{
    float d = 0.0f;
    for (size_t i = 0; i < a.size(); ++i) d = std::max (d, std::abs (a[i] - b[i]));
    return d;
}

int main()
{
    Params p;
    p.filterType = 0; p.wtPos = 0.0f; p.cutoff = 18000.0f;
    auto sine = run (p, 512, 1.0, 69);
    int crossings = 0;
    for (size_t i = 1; i < sine.size(); ++i) if (sine[i - 1] < 0 && sine[i] >= 0) ++crossings;
    check (std::abs (crossings - 440) <= 1, "A4 plays at 440 Hz");

    p.chaosAmount = 1.0f; p.chaosPitch = true; p.noise = 0.2f; p.fmAmount = 0.3f;
    const auto a = run (p, 512);
    check (difference (a, run (p, 512)) == 0.0f, "same seed renders identically");
    check (difference (a, run (p, 67)) < 1.0e-3f, "buffer size does not change the pattern");
    Params q = p; q.chaosSeed = 2;
    check (difference (a, run (q, 512)) > 0.05f, "a new seed gives a new pattern");

    bool safe = true;
    for (int type = 0; type < 3; ++type)
        for (int note : { 0, 60, 127 })
        {
            Params x = p; x.filterType = type; x.resonance = 1.0f; x.drive = 1.0f; x.noise = 1.0f; x.gain = 1.5f;
            for (float v : run (x, 256, 0.5, note)) safe = safe && std::isfinite (v) && std::abs (v) <= 1.0f;
        }
    check (safe, "extreme settings stay finite and within range");

    Synth s; s.prepare (48000.0);
    s.noteOn (60, 1.0f, p);
    std::vector<float> buf (48000);
    s.render (buf.data(), 4800, p, 0.0, 140.0);
    s.noteOff (60);
    s.render (buf.data(), 48000, p, 0.0, 140.0);
    check (std::abs (buf.back()) < 1.0e-6f, "released note goes silent");

    s.reset();
    for (int i = 0; i < Synth::numVoices; ++i) s.noteOn (40 + i, 1.0f, p);
    const auto start = std::chrono::steady_clock::now();
    for (int i = 0; i < 10; ++i) s.render (buf.data(), 48000, p, i * 1.0, 140.0);
    const double took = std::chrono::duration<double> (std::chrono::steady_clock::now() - start).count();
    std::printf ("16 voices: %.1f%% of one core\n", took / 10.0 * 100.0);
    return failures == 0 ? 0 : 1;
}
