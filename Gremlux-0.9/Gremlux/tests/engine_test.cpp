#include "../Source/Presets.h"
#include <chrono>
#include <cstdio>

using namespace gremlin;

static int failures = 0, checks = 0;
static void check (bool ok, const std::string& what) { ++checks; if (! ok) { std::printf ("FAIL  %s\n", what.c_str()); ++failures; } }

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
    buildWantedPacks (true);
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

    // ---- 0.6 ----
    {
        const std::pair<int, const char*> ids[] = { { xRobotKey, "robotKey" }, { xDistTone, "distTone" }, { xMeltRecover, "meltRecover" }, { xOttHighLvl, "ottHighLvl" },
            { xCompMix, "compMix" }, { xEqLpf, "eqLpf" }, { xChorWidth, "chorWidth" }, { xPhsSpread, "phsSpread" }, { xFlgWidth, "flgWidth" }, { xMonPing, "monPing" },
            { xDelWobble, "delWobble" }, { xRevWidth, "revWidth" }, { xFltOn, "fltOn" }, { xFltMix, "fltMix" } };
        for (auto [index, id] : ids) check (std::string (fxDefs()[(size_t) index].id) == id, std::string ("effect setting order: ") + id);
        for (int i = 0; i < numFx; ++i) check (fxDefs()[(size_t) i].id != nullptr && fxDefs()[(size_t) i].id[0] != 0 && fxDefs()[(size_t) i].lo < fxDefs()[(size_t) i].hi, "effect setting " + std::to_string (i) + " is defined");
        for (const auto& info : fxInfo()) for (int k : info.knobs) check (k < numFx, "effect knob in range");
    }

    // Every effect, with every one of its settings at the lowest and the highest value, stays finite and in range.
    for (int kind = 0; kind < numKinds; ++kind)
    {
        const auto& info = fxInfo()[(size_t) kind];
        for (int extreme = 0; extreme < 2; ++extreme)
        {
            Patch k; k.set ("sustain", 1).set ("wtPos", 0.8f);
            k.values[fxStart + info.on] = 1;
            for (int i : info.knobs) if (i >= 0) k.values[fxStart + i] = extreme ? fxDefs()[(size_t) i].hi : fxDefs()[(size_t) i].lo;
            const auto o = play (k, 55, 512, 1.5);
            check (o.finite && o.peak <= 1.0f, std::string (info.name) + (extreme ? " at maximum" : " at minimum") + " stays finite and in range (peak " + std::to_string (o.peak) + ")");
        }
    }
    // The extra controls do something.
    {
        Patch base; base.set ("sustain", 1).set ("wtPos", 0.8f).set ("cutoff", 18000);
        const auto plain = play (base, 48);
        auto effect = [&] (int on) { Patch k = base; k.values[fxStart + on] = 1; return k; };
        { Patch a = effect (xOttOn), b = a; b.values[fxStart + xOttLowDepth] = 0; b.values[fxStart + xOttLowLvl] = -24;
          check (diff (play (a, 36), play (b, 36)) > 0.01f, "OTT low band controls"); }
        { Patch a = effect (xOttOn), b = a; b.values[fxStart + xOttType] = 1; check (diff (play (a, 48), play (b, 48)) > 0.01f, "OTT soft type"); }
        { Patch a = effect (xFltOn); a.values[fxStart + xFltCutoff] = 300; a.values[fxStart + xFltType] = fLow12;
          const auto o = play (a, 72, 512, 1.0), p = play (base, 72, 512, 1.0);
          check (o.rms < p.rms * 0.5f, "Filter effect low-pass takes out the high note"); }
        for (int type = 0; type < numFilterTypes; ++type)
        {
            if (isUserFilter (type)) continue;
            Patch a = effect (xFltOn); a.values[fxStart + xFltType] = (float) type; a.values[fxStart + xFltCutoff] = 1500; a.values[fxStart + xFltReso] = 0.6f;
            const auto o = play (a, 55, 512, 1.0);
            check (o.finite && o.peak <= 1.0f && o.rms > 0.0005f && diff (o, play (base, 55, 512, 1.0)) > 0.005f, std::string ("filter type ") + filterName (type) + " works as an effect");
            Patch s = base; s.values[sFilter] = (float) type; s.values[sCutoff] = 1500; s.values[sReso] = 0.6f;
            const auto q = play (s, 55, 512, 1.0);
            check (q.finite && q.peak <= 1.0f, std::string ("filter type ") + filterName (type) + " works in the synth");
        }
        { Patch a = effect (xDelOn); a.values[fxStart + xDelMix] = 0.6f; Patch b = a; b.values[fxStart + xDelPing] = 1; b.values[fxStart + xDelSync] = 0; b.values[fxStart + xDelMs] = 200;
          check (diff (play (a, 48, 512, 2.0), play (b, 48, 512, 2.0)) > 0.01f, "delay free time and ping-pong"); }
        { Patch a = effect (xRevOn), b = a; b.values[fxStart + xRevPre] = 120; b.values[fxStart + xRevWidth] = 0;
          check (diff (play (a, 48), play (b, 48)) > 0.01f, "reverb pre-delay and width"); }
        for (auto [id, v] : std::initializer_list<std::pair<int, float>> { { xChorVoices, 4 }, { xPhsStages, 12 }, { xFlgNeg, 1 }, { xCompKnee, 12 }, { xEqHpf, 400 }, { xDistType, 3 }, { xDistType, 5 } })
        {
            const int on = id == xChorVoices ? xChorOn : id == xPhsStages ? xPhsOn : id == xFlgNeg ? xFlgOn : id == xCompKnee ? xCompOn : id == xEqHpf ? xEqOn : xDistOn;
            Patch a = effect (on); a.values[fxStart + xDistDrive] = 0.7f; a.values[fxStart + xCompThresh] = -30; a.values[fxStart + xEqMid] = 6; Patch b = a; b.values[fxStart + id] = v;
            check (diff (play (a, 48), play (b, 48)) > 0.005f, "setting " + std::string (fxDefs()[(size_t) id].id) + " changes the sound");
        }
    }

    // Melt keeps fast arps smooth: no bigger jumps than the same arp without it, and no long silences.
    for (float direction : { -1.0f, 1.0f })
    {
        auto arp = [&] (bool melt)
        {
            Synth s; s.prepare (48000); Patch k;
            k.set ("sustain", 1).set ("release", 0.05f).set ("attack", 0.001f).set ("cutoff", 6000);
            if (melt) { k.values[fxStart + xMeltOn] = 1; k.values[fxStart + xMeltDir] = direction; }
            const int notes[] = { 60, 64, 67, 72, 67, 64 };
            std::vector<float> all;
            for (int n = 0; n < 40; ++n)
            {
                s.noteOn (notes[n % 6], 1, k.values);
                std::vector<float> l (6000), r (6000);
                for (int done = 0; done < 6000; done += 250) s.render (l.data() + done, r.data() + done, 250, k.values, k.bank, 0, 140);
                s.noteOff (notes[n % 6], k.values);
                all.insert (all.end(), l.begin(), l.end());
            }
            float jump = 0; int quiet = 0;
            for (size_t i = 1; i < all.size(); ++i) jump = std::max (jump, std::abs (all[i] - all[i - 1]));
            for (size_t i = 96000; i + 2400 < all.size(); i += 2400) { float pk = 0; for (size_t j = 0; j < 2400; ++j) pk = std::max (pk, std::abs (all[i + j])); if (pk < 0.01f) ++quiet; }
            return std::make_pair (jump, quiet);
        };
        const auto plain = arp (false), melted = arp (true);
        check (melted.first < plain.first * 1.6f, std::string ("melt on an arp makes no big jumps (direction ") + std::to_string (direction) + ")");
        check (melted.second == 0, "melt on an arp has no silent gaps");
    }

    // Every built-in sound: complete, spelled right, and it makes noise.
    {
        const char* categories[] = { "Synth", "Bass", "Lead", "Pluck", "Pad", "Keys", "Arp", "Vocal", "Atmosphere", "Orchestral", "Hyperpop", "Drums", "FX" };
        const int count = factoryCount();
        check (count >= 56, "there are plenty of built-in sounds");
        for (int i = 0; i < count; ++i)
        {
            const std::string name = factoryNames()[(size_t) i];
            const auto before = Patch::unknownIds().size();
            Patch k = factoryPatch (i);
            check (Patch::unknownIds().size() == before, name + " only uses settings that exist");
            const auto& info = factoryInfo (i);
            bool known = false;
            for (auto* c : categories) known = known || std::string (c) == info.category;
            check (known && std::string (info.description).size() > 8, name + " has a category and description");
            const bool kit = k.values[globalStart + gMode] > 0.5f;
            const auto o = play (k, kit ? firstPadNote : 55, 512, 1.5);
            sane (o, name);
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
        check (indexOfParam ("compOn_8") > 0 && indexOfParam ("compOn_9") < 0, "eight copies of each effect");
        // A copy that is only built when it is first used (copy 8) works, with no clicks or non-finite values.
        Patch late = base; late.set ("distOn_8", 1).set ("distDrive_8", 0.8f); late.bank.rack = { 7 * numKinds + kDist };
        sane (play (late, 48), "copy 8 distortion");
        check (diff (play (late, 48), plain) > 0.01f, "copy 8 changes the sound");
        Patch lossyLate = base; lossyLate.set ("losOn_6", 1).set ("losLoss_6", 0.9f); lossyLate.bank.rack = { 5 * numKinds + kLossy };
        sane (play (lossyLate, 48), "copy 6 lossy");
    }

    // 0.8: reverb types, distortion types, Lossy, Resonator, Formant Shift, packs, LFO syncs.
    {
        Patch base; base.set ("sustain", 1).set ("wtPos", 0.8f).set ("release", 0.05f);
        Patch dry = base;
        for (int t = 0; t < numReverbTypes; ++t)
        {
            Patch k = base; k.set ("revOn", 1).set ("revType", (float) t).set ("revMix", 0.6f).set ("revSize", 0.8f);
            const auto o = play (k, 48, 512, 2.0);
            sane (o, "reverb type " + std::to_string (t));
            check (o.rms > 0.005f && o.rms < 0.9f, "reverb type " + std::to_string (t) + " has a sensible level, rms " + std::to_string (o.rms));
            if (t > 0) { Patch h = base; h.set ("revOn", 1).set ("revType", 0).set ("revMix", 0.6f).set ("revSize", 0.8f);
                         check (diff (o, play (h, 48, 512, 2.0)) > 0.005f, "reverb type " + std::to_string (t) + " differs from hall"); }
        }
        for (int t = 1; t < numDistTypes; ++t)
        {
            Patch k = base; k.set ("distOn", 1).set ("distType", (float) t).set ("distDrive", 0.7f);
            Patch z = base; z.set ("distOn", 1).set ("distType", 0).set ("distDrive", 0.7f);
            sane (play (k, 48), std::string ("distortion ") + distName (t));
            check (diff (play (k, 48), play (z, 48)) > 0.003f, std::string ("distortion ") + distName (t) + " differs from soft");
        }
        for (const char* on : { "losOn", "resOn", "fmtOn" })
        {
            Patch k = base; k.set (on, 1);
            sane (play (k, 48, 512, 1.5), std::string (on));
            check (diff (play (k, 48, 512, 1.5), dry.bank.rack.empty() ? play (dry, 48, 512, 1.5) : play (dry, 48, 512, 1.5)) > 0.003f, std::string (on) + " changes the sound");
        }
        // Lossy with nothing to lose, and Formant Shift with no shift, should be close to transparent once lined up.
        {
            Lossy los; los.prepare (); los.clear();
            std::array<float, numFx> v {};
            for (int i = 0; i < numFx; ++i) v[(size_t) i] = fxDefs()[(size_t) i].def;
            v[xLosLoss] = 0; v[xLosBand] = 20000; v[xLosSwirl] = 0; v[xLosSpeed] = 1; v[xLosPacket] = 0; v[xLosChaos] = 0;
            double err = 0, ref = 0;
            for (int i = 0; i < 24000; ++i)
            {
                const float in = 0.5f * std::sin (2.0f * 3.14159f * 440.0f * (float) i / 48000.0f) + 0.2f * std::sin (2.0f * 3.14159f * 3100.0f * (float) i / 48000.0f);
                float d = 0; const float y = los.tick (in, d, v.data(), 48000.0);
                if (i > 6000) { err += (y - d) * (y - d); ref += d * d; }
            }
            check (err < 0.05 * ref, "lossy at zero loss is nearly transparent, error " + std::to_string (err / std::max (1.0e-9, ref)));
            Formant fm; fm.prepare(); fm.clear();
            v[xFmtShift] = 0; v[xFmtWhisper] = 0; v[xFmtBoost] = 0; v[xFmtSmooth] = 0.4f;
            err = ref = 0;
            for (int i = 0; i < 24000; ++i)
            {
                const float in = 0.5f * std::sin (2.0f * 3.14159f * 220.0f * (float) i / 48000.0f) + 0.3f * std::sin (2.0f * 3.14159f * 660.0f * (float) i / 48000.0f);
                float d = 0; const float y = fm.tick (in, d, v.data());
                if (i > 6000) { err += (y - d) * (y - d); ref += d * d; }
            }
            check (err < 0.05 * ref, "formant shift at zero shift is nearly transparent, error " + std::to_string (err / std::max (1.0e-9, ref)));
        }
        // Resonator rings on a tuned note and tracks its Tune knob.
        {
            Patch a = base; a.set ("resOn", 1).set ("resTune", 200).set ("resMix", 1);
            Patch b = a; b.set ("resTune", 311);
            check (diff (play (a, 48), play (b, 48)) > 0.01f, "resonator tune changes the sound");
        }
        // Wavetable packs: every one is alive, finite and different from the others.
        {
            std::vector<double> sums;
            for (int i = 0; i < numPackTables; ++i)
            {
                const auto* t = packTable (i);
                check (t != nullptr, std::string ("pack built: ") + packDefs()[(size_t) i].name);
                if (t == nullptr) continue;
                double e = 0; bool ok = true; double signature = 0;
                for (int f = 0; f < t->numFrames(); ++f)
                    for (int k = 0; k < Wavetable::size; ++k) { const float v = t->frames()[(size_t) f][(size_t) k]; ok = ok && std::isfinite (v); e += (double) v * v; { const double w = std::sin (k * 12.9898 + f * 78.233) * 43758.5453; signature += v * (w - std::floor (w) - 0.5); } }
                check (ok && e > 100.0, std::string ("pack alive: ") + packDefs()[(size_t) i].name);
                for (double other : sums) check (std::abs (other - signature) > 1.0e-5, std::string ("pack distinct: ") + packDefs()[(size_t) i].name);
                sums.push_back (signature);
            }
        }
        // Finer LFO rates and the extra sync divisions exist.
        check (indexOfParam ("lfo1Fine") > 0 && globalDefs()[gLfo1Rate].lo < 0.011f && globalDefs()[gLfo1Rate].hi > 199.0f, "lfo fine and wide rate range");
        for (int s = 0; s < numLfoSyncs; ++s) { Patch k = base; k.set ("lfo1Sync", (float) s); sane (play (k, 48), "lfo sync " + std::to_string (s)); }
        for (int sh = 0; sh < numLfoShapes; ++sh)
        {
            const auto p = lfoPreset (sh); float lo = 1, hi = 0;
            for (int i = 0; i < 64; ++i) { const float v = pointValue (p, (float) i / 64.0f); lo = std::min (lo, v); hi = std::max (hi, v); }
            check (hi - lo > 0.2f && lo >= 0.0f && hi <= 1.0f, std::string ("lfo shape ") + lfoShapeName (sh));
        }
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


    // ---- 0.9: pitch modulation, LFO modes, new sources, unison modes, oscillator routing ----
    {
        auto crossings = [] (const Out& o, size_t from, size_t to)
        { int c = 0; for (size_t i = from + 1; i < to; ++i) if (o.l[i - 1] < 0 && o.l[i] >= 0) ++c; return c; };
        Patch base; base.set ("wtPos", 0).set ("cutoff", 18000).set ("sustain", 1);
        // Env 3 on Coarse pitch with a slow decay: first quarter is higher than the end.
        Patch k = base; k.set ("env3D", 0.3f).set ("env3S", 0).mod (srcEnv3, "tune", 0.25f);
        const auto o = play (k, 57, 512, 2.0);
        const int early = crossings (o, 480, 4800), late = crossings (o, 40000, 44320);
        check (early > late + 5, "envelope 3 sweeps the pitch down (" + std::to_string (early) + " vs " + std::to_string (late) + ")");
        // LFO on Oct (an integer knob) moves the pitch smoothly, not in steps.
        Patch k2 = base; k2.set ("lfo1Sync", 0).set ("lfo1Rate", 4).mod (srcLfo1, "aOct", 0.05f);
        const auto o2 = play (k2, 57, 512, 2.0);
        sane (o2, "LFO on octave");
        check (diff (o2, play (base, 57, 512, 2.0)) > 0.1f, "LFO on octave changes the sound");
        Patch k3 = base; k3.mod (srcLfo1, "fine", 0.5f).set ("lfo1Rate", 3).set ("lfo1Sync", 0);
        sane (play (k3, 57, 512, 2.0), "LFO on fine");
        Patch kb = base; kb.mod (srcLfo1, "bSemi", 0.5f).set ("bOn", 1).set ("lfo1Sync", 0);
        sane (play (kb, 57, 512, 2.0), "LFO on osc B semitone");
        // Unmodulated integer pitch is unchanged by the smoothing.
        Patch ko = base; ko.set ("aOct", 1);
        const auto oo = play (ko, 57, 512, 2.0);
        const int n57 = crossings (oo, 4800, 4800 + 48000 / 2);
        check (std::abs (n57 - 220) <= 3, "octave knob still sets the pitch (" + std::to_string (n57) + ")");
    }
    {
        // LFO play modes. Per-voice LFO on Cutoff-free destination: use wtPos and measure the LFO source directly.
        Patch k; k.set ("lfo1Sync", 0).set ("lfo1Rate", 2).set ("lfo1Trig", 1).set ("sustain", 1);
        Synth s; s.prepare (48000);
        auto at = [&] (Patch& p, double seconds, bool release = false)
        {
            Synth sy; sy.prepare (48000);
            std::vector<float> a (512), b (512);
            sy.noteOn (60, 1, p.values);
            for (int i = 0; i < (int) (seconds * 48000 / 512); ++i)
            {
                if (release && i == 40) sy.noteOff (60, p.values);
                sy.render (a.data(), b.data(), 512, p.values, p.bank, 0, 140);
            }
            return sy.sourceNow(srcLfo1);
        };
        const float free0 = at (k, 0.01);
        Patch d = k; d.set ("lfo1Delay", 1.0f);
        check (std::abs (at (d, 0.5)) < 1.0e-4f, "LFO delay holds the LFO at zero");
        check (std::abs (at (d, 1.6)) > 0.01f, "LFO starts after its delay");
        Patch f = k; f.set ("lfo1Fade", 1.0f);
        check (std::abs (at (f, 0.3)) < std::abs (at (f, 1.6)) + 0.9f && std::isfinite (at (f, 0.3)), "LFO fade-in stays finite");
        Patch os = k; os.set ("lfo1Kind", 1).set ("lfo1Rate", 4);
        const float a1 = at (os, 1.0), a2 = at (os, 2.0);
        check (std::abs (a1 - a2) < 1.0e-3f, "one-shot LFO holds its end value");
        Patch g = k; g.set ("lfo1Kind", 2).set ("lfo1Rate", 1.5f);
        const float g1 = at (g, 2.0, true), g2 = at (g, 3.0, true);
        check (std::abs (g1 - g2) < 1.0e-3f, "gated LFO finishes its cycle then holds");
        Patch rp = k; rp.set ("lfo1RandPh", 1);
        const float r1 = at (rp, 0.05);
        (void) free0; (void) r1; (void) s;
        check (std::isfinite (r1), "random phase LFO is finite");
    }
    {
        // Mod wheel, aftertouch and bend as sources.
        Patch k; k.set ("sustain", 1).mod (srcModWheel, "wtPos", 0.5f).mod (srcAftertouch, "cutoff", -0.5f).mod (srcBend, "noise", 0.5f);
        Synth sy; sy.prepare (48000);
        std::vector<float> a (512), b (512);
        sy.noteOn (60, 1, k.values);
        sy.setModWheel (0.8f); sy.setAftertouch (0.4f); sy.setPitchBend (-1.0f);
        sy.render (a.data(), b.data(), 512, k.values, k.bank, 0, 140);
        check (std::abs (sy.sourceNow(srcModWheel) - 0.8f) < 1.0e-4f, "mod wheel source");
        check (std::abs (sy.sourceNow(srcAftertouch) - 0.4f) < 1.0e-4f, "aftertouch source");
        check (std::abs (sy.sourceNow(srcBend) + 0.5f) < 1.0e-4f, "bend source");
        check (sourceName (srcEnv3) == std::string ("Env 3") && ! isBipolar (srcModWheel) && isBipolar (srcBend), "source names and polarity");
    }
    {
        Patch k; k.set ("unison", 5).set ("detune", 0.6f);
        const auto stack = play (k, 50);
        Patch s = k; s.set ("aUniMode", 1);
        Patch c = k; c.set ("aUniMode", 2);
        sane (stack, "unison stack"); sane (play (s, 50), "unison spread"); sane (play (c, 50), "unison chord");
        check (diff (stack, play (s, 50)) > 0.05f, "spread differs from stack");
        check (diff (stack, play (c, 50)) > 0.05f, "chord differs from stack");
        for (int ch = 0; ch < numChords; ++ch) { Patch q = c; q.set ("aChord", (float) ch); sane (play (q, 50), std::string ("chord ") + chordName (ch)); }
        check (diff (play (c, 50), play (Patch (c).set ("aChord", 3), 50)) > 0.05f, "chord choice changes the sound");
    }
    {
        Patch k; k.set ("bOn", 1).set ("bTune", 7).set ("bWarp", 0).set ("sustain", 1);
        const auto none = play (k, 48);
        for (int r = 1; r < numRoutes; ++r)
        {
            Patch q = k; q.set ("route", (float) r).set ("routeAmt", 0.7f);
            const auto o = play (q, 48);
            sane (o, std::string ("route ") + routeName (r));
            check (diff (o, none) > 0.05f, std::string ("route ") + routeName (r) + " changes the sound");
            Patch z = q; z.set ("routeAmt", 0);
            check (diff (play (z, 48), none) == 0.0f, std::string ("route ") + routeName (r) + " at zero amount is transparent");
        }
        Patch both = k; both.set ("route", 1).set ("routeAmt", 0.8f).set ("fmAmount", 0.5f).set ("fmSource", 1).set ("unison", 3);
        sane (play (both, 48), "FM both ways");
        check (diff (play (both, 48), play (both, 48, 67)) < 0.02f, "routing is independent of buffer size");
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

    std::printf ("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
