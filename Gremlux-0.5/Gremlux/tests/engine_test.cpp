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
    const int switches[] = { xDistOn, xCrushOn, xRobotOn, xStutOn, xShredOn, xMeltOn, xOttOn, xChorOn, xMonOn, xDelOn, xFrzOn, xRevOn,
                             xCompOn, xEqOn, xPhsOn, xFlgOn };
    Patch all = dry;
    for (int s : switches)
    {
        Patch k = dry; k.values[fxStart + s] = 1; all.values[fxStart + s] = 1;
        if (s == xEqOn) { k.set ("eqLow", 9).set ("eqHigh", -9); }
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
        for (int mode : { 1, 2 })
        {
            Patch chaos; chaos.set ("lfo4Mode", (float) mode).set ("lfo4Sync", 7).mod (srcLfo4, mode == 1 ? "wtPos" : "tune", 0.4f);
            Patch other = chaos; other.set ("lfo4Seed", 77);
            check (diff (play (chaos, 57), play (other, 57)) > 0.05f, "a new chaos seed changes the pattern");
            check (diff (play (chaos, 57), play (chaos, 57)) == 0.0f, "the same chaos seed repeats");
        }
    }

    // Notes arriving between control ticks must still sound (0.2 dropped most of them).
    for (int offset = 0; offset < 48; ++offset)
    {
        Synth sy; sy.prepare (48000);
        std::vector<float> a (12000), b (12000);
        sy.render (a.data(), b.data(), offset, init.values, init.bank, 0, 140);
        sy.noteOn (60, 1, init.values);
        sy.render (a.data(), b.data(), 12000, init.values, init.bank, 0, 140);
        float peak = 0;
        for (size_t i = 2000; i < a.size(); ++i) peak = std::max (peak, std::abs (a[i]));
        check (peak > 0.01f, "note at sample offset " + std::to_string (offset));
    }

    {
        Patch base; base.set ("sustain", 1);
        const auto plain = play (base, 48);
        Patch two = base; two.set ("bOn", 1).set ("bTable", 3).set ("bTune", 7);
        sane (play (two, 48), "two oscillators");
        check (diff (play (two, 48), plain) > 0.02f, "osc B changes the sound");
        Patch off = base; off.set ("aOn", 0);
        check (play (off, 48).peak < 1.0e-4f, "both oscillators off is silent");
        Patch fm = base; fm.set ("fmSource", 1).set ("fmAmount", 0.5f).set ("bTune", 12);
        check (diff (play (fm, 48), plain) > 0.02f, "osc B can FM osc A while muted");

        auto sample = std::make_shared<Sample>();
        sample->data.resize (24000);
        for (size_t i = 0; i < sample->data.size(); ++i) sample->data[i] = 0.8f * std::sin ((float) i * 0.0343f * (1.0f + (float) i / 24000.0f));
        for (int mode : { 1, 2 })
            for (int osc : { 0, 1 })
            {
                Patch k = base; k.bank.samples[0] = sample;
                k.set ("aOn", osc == 0).set ("bOn", osc == 1).set (osc == 0 ? "aMode" : "bMode", (float) mode).set (osc == 0 ? "aSample" : "bSample", 0).set (osc == 0 ? "wtPos" : "bPos", 0.2f);
                const std::string what = std::string (mode == 1 ? "sample" : "granular") + " osc " + std::to_string (osc);
                sane (play (k, 60), what);
                sane (play (k, 36), what + " low");
                sane (play (k, 96), what + " high");
                Patch unison = k; unison.set (osc == 0 ? "unison" : "bUnison", 7);
                sane (play (unison, 60), what + " unison");
                Patch empty = k; empty.bank.samples[0] = nullptr;
                check (play (empty, 60).peak < 1.0e-4f, what + " with no file is silent");
            }
        for (int type = 0; type < 5; ++type)
        {
            Patch k = base; k.set ("aOn", 0).set ("noise", 0.8f).set ("noiseType", (float) type).set ("noiseSample", 0);
            k.bank.samples[0] = sample;
            sane (play (k, 60), "noise type " + std::to_string (type));
        }
    }

    // ---- 0.4 ----
    {
        Patch base; base.set ("sustain", 1).set ("wtPos", 0.8f).set ("cutoff", 600);
        const auto plain = play (base, 48);
        auto differs = [&] (Patch k, const char* what) { const auto o = play (k, 48); sane (o, what); check (diff (o, plain) > 0.01f, std::string (what) + " changes the sound"); };
        { Patch k = base; k.set ("f1A", 0); differs (k, "taking osc A off filter 1"); }
        { Patch k = base; k.set ("f2A", 1).set ("cutoff2", 3000); differs (k, "filter 2 in parallel"); }
        { Patch p = base; p.set ("f2A", 1).set ("cutoff2", 3000); Patch q = p; q.set ("series", 1);
          check (diff (play (p, 48), play (q, 48)) > 0.01f, "series differs from parallel"); }
        { Patch k = base; k.set ("keytrack", 1); const auto a = play (k, 72), b = play (base, 72); check (diff (a, b) > 0.01f, "filter keytracking"); }
        for (const char* id : { "aOct", "aSemi" }) { Patch k = base; k.set (id, 1); differs (k, id); }
        { Patch open = base; open.set ("cutoff", 18000); Patch k = open; k.mod (srcKey, "wtPos", -0.5f); const auto a = play (k, 72), b = play (open, 72); check (diff (a, b) > 0.01f, "keytrack as a mod source"); }

        // rack order matters
        Patch a = base; a.set ("distOn", 1).set ("distDrive", 0.8f).set ("delOn", 1);
        Patch b = a; a.bank.rack = { kDist, kDelay }; b.bank.rack = { kDelay, kDist };
        check (diff (play (a, 48), play (b, 48)) > 0.01f, "effect order changes the sound");

        // scale lock: C# in C major plays C, and drums are left alone
        check (snapToScale (61, 0, 1) != 61, "wrong notes move into the scale");
        check (snapToScale (60, 0, 1) == 60 && snapToScale (61, 0, 0) == 61, "right notes and Off are untouched");
        { Patch k = base; k.set ("scale", 1); check (diff (play (k, 61), play (base, snapToScale (61, 0, 1))) == 0.0f, "scale lock is applied to the synth"); }
        { Patch k = factoryPatch (12); Patch l = k; l.set ("scale", 1); l.set ("key", 1);
          for (int n = 0; n < numPads; ++n) check (diff (play (k, firstPadNote + n), play (l, firstPadNote + n)) == 0.0f, "scale lock leaves pad " + std::to_string (n + 1) + " alone"); }

        for (int mode : { 1, 2 })
        {
            Patch k = base; k.set ("voiceMode", (float) mode).set ("glide", 0.2f);
            sane (play (k, 48, 512, 1.0, 60), mode == 1 ? "mono with glide" : "legato with glide");
            check (diff (play (k, 48, 512, 1.0, 60), play (base, 48, 512, 1.0, 60)) > 0.02f, "mono/legato differs from poly");
        }
    }

    // A second copy of an effect has its own settings and runs as its own effect.
    {
        Patch base; base.set ("sustain", 1).set ("wtPos", 0.8f);
        const auto plain = play (base, 48);
        Patch one = base; one.set ("distOn", 1).set ("distDrive", 0.5f);
        Patch two = one; two.set ("distOn_2", 1).set ("distDrive_2", 0.9f);
        two.bank.rack = { kDist, numKinds + kDist };
        sane (play (two, 48), "two distortions");
        check (diff (play (two, 48), play (one, 48)) > 0.01f, "a second distortion changes the sound");
        Patch only2 = base; only2.set ("distOn_2", 1).set ("distDrive_2", 0.9f); only2.bank.rack = { numKinds + kDist };
        check (diff (play (only2, 48), plain) > 0.01f, "copy 2 works on its own");
        Patch d1 = base; d1.set ("delOn", 1).set ("delMix", 0.6f);
        Patch d2 = d1; d2.set ("delOn_2", 1).set ("delMix_2", 0.6f).set ("delTime_2", 4); d2.bank.rack = { kDelay, numKinds + kDelay };
        check (diff (play (d1, 48, 512, 2.0), play (d2, 48, 512, 2.0)) > 0.01f, "two delays");
        check (indexOfParam ("compOn_4") > 0 && indexOfParam ("compOn_5") < 0, "four copies of each effect");
    }

    // Melt must not mute later notes, and nothing may keep sounding after the song stops.
    for (const char* effect : { "meltOn", "stutOn", "freezeOn" })
    {
        const int index = std::string (effect) == "freezeOn" ? fxStart + xFrzOn : indexOfParam (effect);
        check (index >= 0, std::string ("found ") + effect);
        Patch k; k.set ("sustain", 1); k.values[index] = 1;
        Synth sy; sy.prepare (48000);
        std::vector<float> a (48000), b (48000);
        auto run = [&] (int seconds) { float peak = 0; for (int t = 0; t < seconds; ++t) { sy.render (a.data(), b.data(), 48000, k.values, k.bank, 0, 140); }
                                       for (size_t i = 24000; i < a.size(); ++i) { peak = std::max (peak, std::abs (a[i])); }
                                       return peak; };
        sy.noteOn (60, 1, k.values); run (2);
        sy.transportStopped();
        check (run (8) < 0.01f, std::string (effect) + " goes quiet after stop");
        sy.noteOn (64, 1, k.values);
        check (run (1) > 0.01f, std::string (effect) + " still lets the next note play");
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
