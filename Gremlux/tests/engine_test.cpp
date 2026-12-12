#include "../Source/Presets.h"
#include <chrono>
#include <cstdio>

using namespace gremlin;

static int failures = 0;
static void check (bool ok, const std::string& what) { if (! ok) { std::printf ("FAIL  %s\n", what.c_str()); ++failures; } }

struct Out { std::vector<float> l, r; float peak = 0, rms = 0; bool finite = true; };

// Plays a note for half the time, then releases it.
static Out play (const Patch& k, int note, int block = 512, double seconds = 1.0, int trigger = -1)
{
    Synth s; s.prepare (48000.0);
    Out o; const size_t n = (size_t) (48000 * seconds);
    o.l.resize (n); o.r.resize (n);
    s.noteOn (note, 1.0f, k.values);
    bool released = false, triggered = false;
    for (size_t i = 0; i < n;)
    {
        size_t len = std::min ((size_t) block, n - i);
        for (size_t edge : { n / 4, n / 2 }) if (i < edge) len = std::min (len, edge - i);
        if (trigger >= 0 && ! triggered && i >= n / 4) { s.noteOn (trigger, 1.0f, k.values); triggered = true; }
        if (! released && i >= n / 2) { s.noteOff (note, k.values); released = true; }
        s.render (o.l.data() + i, o.r.data() + i, (int) len, k.values, k.bank, (double) i / 48000.0 * 140.0 / 60.0, 140.0);
        i += len;
    }
    double sum = 0;
    for (size_t i = 0; i < n; ++i)
        for (float v : { o.l[i], o.r[i] })
        {
            o.finite = o.finite && std::isfinite (v);
            o.peak = std::max (o.peak, std::abs (v));
            sum += (double) v * v;
        }
    o.rms = (float) std::sqrt (sum / (double) (2 * n));
    return o;
}

static float diff (const Out& a, const Out& b)
{
    float d = 0;
    for (size_t i = 0; i < a.l.size(); ++i) d = std::max ({ d, std::abs (a.l[i] - b.l[i]), std::abs (a.r[i] - b.r[i]) });
    return d;
}

static void sane (const Out& o, const std::string& name)
{
    check (o.finite && o.peak <= 1.0f, name + " stays finite and in range");
    check (o.rms > 0.001f, name + " makes sound (rms " + std::to_string (o.rms) + ")");
}

int main()
{
    Patch init;
    {
        Patch k; k.set ("wtPos", 0).set ("cutoff", 18000);
        const auto o = play (k, 69, 512, 2.0);
        int crossings = 0;
        for (size_t i = 1; i < 48000; ++i) if (o.l[i - 1] < 0 && o.l[i] >= 0) ++crossings;
        check (std::abs (crossings - 440) <= 2, "A4 is 440 Hz, got " + std::to_string (crossings));
        check (std::abs (o.l.back()) < 1.0e-4f, "released note goes silent");
    }
    for (int i = 0; i < (int) factoryNames().size(); ++i)
    {
        const auto k = factoryPatch (i);
        const bool kit = i >= 12;
        for (int n = 0; n < (kit ? numPads : 1); ++n)
            sane (play (k, kit ? firstPadNote + n : 48), std::string (factoryNames()[(size_t) i]) + (kit ? " pad " + std::to_string (n + 1) : ""));
        const auto a = play (k, kit ? 36 : 48);
        check (diff (a, play (k, kit ? 36 : 48)) == 0.0f, std::string (factoryNames()[(size_t) i]) + " renders the same twice");
        const float d = diff (a, play (k, kit ? 36 : 48, 67));
        check (d < 0.02f, std::string (factoryNames()[(size_t) i]) + " is independent of buffer size, diff " + std::to_string (d));
    }
    for (int t = 0; t < numTables; ++t) { Patch k; k.set ("table", (float) t).set ("wtPos", 0.6f); sane (play (k, 52), std::string ("table ") + tableName (t)); }
    for (int w = 1; w < 6; ++w) { Patch k; k.set ("warpType", (float) w).set ("warp", 0.8f); sane (play (k, 52), std::string ("warp ") + warpName (w)); }
    for (int f = 0; f < numFilterTypes; ++f)
        for (float cutoff : { 30.0f, 1000.0f, 20000.0f })
        {
            Patch k; k.set ("filterType", (float) f).set ("cutoff", cutoff).set ("resonance", 1).set ("noise", 1).set ("drive", 1);
            const auto o = play (k, 40);
            check (o.finite && o.peak <= 1.0f, std::string ("filter ") + filterName (f) + " is stable at " + std::to_string (cutoff));
            if (cutoff == 1000.0f) sane (o, std::string ("filter ") + filterName (f));
        }

    Patch dry; dry.set ("wtPos", 0.5f).set ("sustain", 1).mod (srcLfo1, "wtPos", 0.4f);
    const auto clean = play (dry, 45, 512, 3.0);
    const int switches[] = { xDistOn, xCrushOn, xRobotOn, xStutOn, xShredOn, xMeltOn, xOttOn, xChorOn, xMonOn, xDelOn, xFrzOn, xRevOn };
    Patch all = dry;
    for (int s : switches)
    {
        Patch k = dry; k.values[fxStart + s] = 1; all.values[fxStart + s] = 1;
        const auto o = play (k, 45, 512, 3.0);
        sane (o, fxDefs()[(size_t) s].id);
        check (diff (o, clean) > 0.01f, std::string (fxDefs()[(size_t) s].id) + " changes the sound");
    }
    sane (play (all, 45), "all effects at once");

    {
        Patch k = factoryPatch (12);
        k.set ("p1_decay", 3.0f);
        const auto base = play (k, 36, 512, 2.0);
        for (int t = 0; t < numTriggers; ++t)
            check (diff (base, play (k, 36, 512, 2.0, firstTriggerNote + t)) > 0.005f, "trigger key " + std::to_string (t) + " does something");
        Patch chaos; chaos.set ("chaosAmount", 1).set ("chaosPitch", 1);
        Patch other = chaos; other.set ("chaosSeed", 2);
        check (diff (play (chaos, 57), play (other, 57)) > 0.05f, "a new seed changes the pattern");
    }

    Synth s; s.prepare (48000);
    Patch heavy = factoryPatch (1);
    for (int i = 0; i < Synth::numVoices; ++i) s.noteOn (40 + i, 1, heavy.values);
    std::vector<float> l (512), r (512);
    auto time = [&] (const char* what)
    {
        const auto start = std::chrono::steady_clock::now();
        for (int i = 0; i < 469; ++i) s.render (l.data(), r.data(), 512, heavy.values, heavy.bank, i * 0.02, 140);
        std::printf ("CPU %s: %.0f%% of one core\n", what, std::chrono::duration<double> (std::chrono::steady_clock::now() - start).count() / 5.0 * 100);
    };
    time ("16 notes x 7 unison");
    heavy.set ("unison", 1).set ("ottOn", 0).set ("revOn", 0); time ("16 plain notes");
    heavy.set ("filterType", fUser1); time ("16 notes, user filter");

    std::printf ("%d failures\n", failures);
    return failures == 0 ? 0 : 1;
}
