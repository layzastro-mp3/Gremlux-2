// The effects screen: a list on the left, one row per effect on the right, each with its own picture.
#pragma once
#include "Pages.h"

namespace ui
{
inline juce::Colour kindColour (int kind)
{
    static const juce::uint32 c[] = { 0xffe8b04a, 0xffe87a7a, 0xff6fd1c4, 0xffd98ae0, 0xffe0875a, 0xfff2d36b, 0xff8fd96c, 0xff6cc3e8,
                                      0xff8fa8ff, 0xff6fe0b4, 0xff4fd18a, 0xff59c8c8, 0xffc47ae8, 0xffa878e8, 0xff9ad8f5, 0xffa8d85a, 0xff5a9cf0, 0xfff07ab8, 0xffffb347, 0xff7ae0ff };
    return juce::Colour (c[(size_t) kind % (sizeof (c) / sizeof (c[0]))]);
}

// The picture on each effect row. It reads the settings and, for a few effects, live meters.
struct Scope : juce::Component
{
    Scope (GremlinProcessor& p, int slotNumber) : processor (p), slot (slotNumber), kind (slotNumber % numKinds), copy (slotNumber / numKinds), colour (kindColour (slotNumber % numKinds)) {}

    float P (int id) const { return processor.getParam (fxStart + copy * numFx + id); }
    float meter (int i) const { return processor.fxMeter (copy, i); }
    bool live() const { return kind == kOtt || kind == kComp || kind == kLossy; }

    void refresh()
    {
        float sum = 0;
        for (int i : fxInfo()[(size_t) kind].knobs) if (i >= 0) sum = sum * 1.0001f + P (i) * (float) (i + 1);
        if (kind == kFilter) sum += (float) processor.bank()->curves[0][10] + (float) processor.bank()->curves[1][10];
        if (live() || std::abs (sum - seen) > 1.0e-6f) { seen = sum; repaint(); }
    }

    // Plots y = f(x) for x from 0 to 1 across the box.
    template <typename F> void plot (juce::Graphics& g, juce::Rectangle<float> r, int steps, F f, float lo, float hi, float thickness = 2.0f, juce::Colour tint = {}) const
    {
        juce::Path path;
        for (int i = 0; i <= steps; ++i)
        {
            const float x = (float) i / (float) steps, v = juce::jlimit (lo, hi, f (x));
            const juce::Point<float> pt (r.getX() + x * r.getWidth(), r.getBottom() - (v - lo) / (hi - lo) * r.getHeight());
            if (i == 0) path.startNewSubPath (pt); else path.lineTo (pt);
        }
        glowPath (g, path, tint.isTransparent() ? colour : tint, thickness);
    }
    void grid (juce::Graphics& g, juce::Rectangle<float> r, int columns, int rows) const
    {
        g.setColour (soft.withAlpha (0.18f));
        for (int i = 1; i < columns; ++i) g.drawVerticalLine ((int) (r.getX() + r.getWidth() * (float) i / (float) columns), r.getY(), r.getBottom());
        for (int i = 1; i < rows; ++i) g.drawHorizontalLine ((int) (r.getY() + r.getHeight() * (float) i / (float) rows), r.getX(), r.getRight());
    }
    // Vertical bars, one per repeat: used by the echo style effects.
    void bars (juce::Graphics& g, juce::Rectangle<float> r, int count, float decay, bool alternate, float spacing = 1.0f) const
    {
        const float step = r.getWidth() / (float) count;
        float level = 1.0f;
        for (int i = 0; i < count; ++i)
        {
            const float h = level * r.getHeight() * (alternate ? 0.45f : 0.9f);
            const float x = r.getX() + step * (float) i * spacing + 3.0f;
            const bool up = ! alternate || i % 2 == 0;
            g.setColour (colour.withAlpha (0.35f + 0.65f * level));
            g.fillRoundedRectangle (x, up ? (alternate ? r.getCentreY() - h : r.getBottom() - h) : r.getCentreY(), juce::jmax (3.0f, step * 0.55f), h, 2.0f);
            level *= decay;
        }
        if (alternate) { g.setColour (soft.withAlpha (0.3f)); g.drawHorizontalLine ((int) r.getCentreY(), r.getX(), r.getRight()); }
    }
    void caption (juce::Graphics& g, const juce::String& text) const
    {
        g.setColour (soft);
        g.setFont (font (11.0f, false));
        g.drawText (text, getLocalBounds().reduced (6, 3), juce::Justification::bottomLeft);
    }

    void paint (juce::Graphics& g) override
    {
        for (int i = 0; i < numFx; ++i) fxValues[i] = P (i);
        const auto box = getLocalBounds().toFloat();
        g.setColour (deep);
        g.fillRoundedRectangle (box, 6);
        const auto r = box.reduced (8, 10).withTrimmedBottom (8);
        constexpr float pi = juce::MathConstants<float>::pi;
        switch (kind)
        {
            case kDist:
            {
                grid (g, r, 4, 4);
                const float drive = 1.0f + 20.0f * P (xDistDrive), out = std::pow (10.0f, P (xDistOut) / 20.0f);
                plot (g, r, 120, [&] (float x) { return distShape ((int) P (xDistType), (x * 2 - 1) * drive * 0.25f + P (xDistBias) * 0.6f) * 0.8f * out; }, -1.2f, 1.2f);
                caption (g, "transfer curve");
            } break;
            case kCrush:
            {
                const float levels = std::exp2 (juce::jmin (P (xCrushBits), 6.0f)), hold = juce::jmax (1.0f, (1.0f + P (xCrushRate) * 40.0f) / 3.0f);
                grid (g, r, 4, 2);
                plot (g, r, 160, [&] (float x) { return std::sin (x * 2 * pi * 1.5f); }, -1.2f, 1.2f, 1.0f, soft.withAlpha (0.5f));
                plot (g, r, 200, [&] (float x) { const float held = std::floor (x * 200.0f / hold) * hold / 200.0f; return std::round (std::sin (held * 2 * pi * 1.5f) * levels * 0.5f) / (levels * 0.5f); }, -1.2f, 1.2f);
                caption (g, "bits and sample rate");
            } break;
            case kRobot: bars (g, r, 10, 0.4f + 0.55f * P (xRobotFeed), false); caption (g, "metal ringing"); break;
            case kStutter: bars (g, r, 8, 1.0f - 0.4f * P (xStutDecay), false); caption (g, "repeating slice"); break;
            case kShred:
            {
                uint32_t seed = 12345;
                auto rnd = [&] { seed = seed * 1664525u + 1013904223u; return (float) (seed >> 8) / 16777216.0f; };
                float x = r.getX();
                const float width = 10.0f + 30.0f * P (xShredSize);
                while (x < r.getRight() - 6)
                {
                    const float h = r.getHeight() * (0.3f + 0.7f * (1.0f - P (xShredScatter) * rnd()));
                    const bool flipped = rnd() < P (xShredScatter) * P (xShredRev), high = rnd() < P (xShredScatter) * P (xShredOct);
                    g.setColour ((high ? accent : colour).withAlpha (0.8f));
                    juce::Path tri;
                    tri.addTriangle (flipped ? x + width : x, r.getBottom(), flipped ? x : x + width, r.getBottom(), flipped ? x : x + width, r.getBottom() - h);
                    g.fillPath (tri);
                    x += width + 3;
                }
                caption (g, "grains: flipped and octave up");
            } break;
            case kMelt:
            {
                const float time = P (xMeltTime), recover = juce::jmax (0.02f, P (xMeltRecover)), dir = P (xMeltDir), total = time + recover;
                grid (g, r, 4, 2);
                plot (g, r, 140, [&] (float x)
                {
                    const float t = x * total, progress = juce::jmin (1.0f, t / time);
                    const float speed = dir <= 0 ? 1.0f + dir * progress : 1.0f + dir * progress * 1.5f;
                    return t <= time ? speed : speed + (1.0f - speed) * (t - time) / recover;
                }, -0.2f, 2.7f);
                caption (g, "playback speed over time");
            } break;
            case kOtt:
            {
                const char* names[] = { "LOW", "MID", "HIGH" };
                const float depth[3] = { P (xOttLowDepth), P (xOttMidDepth), P (xOttHighDepth) };
                const float colWidth = r.getWidth() / 3.0f;
                for (int b = 0; b < 3; ++b)
                {
                    auto col = juce::Rectangle<float> (r.getX() + colWidth * (float) b + 3, r.getY(), colWidth - 6, r.getHeight() - 14);
                    g.setColour (colour.withAlpha (0.12f + 0.2f * depth[b]));
                    g.fillRoundedRectangle (col, 4);
                    const float level = juce::jlimit (0.0f, 1.0f, std::sqrt (meter (3 + b)) * 1.2f), gainDb = 20.0f * std::log10 (juce::jmax (0.01f, meter (b)));
                    const float fill = col.getHeight() * level;
                    g.setColour (colour);
                    g.fillRoundedRectangle (col.getX() + 4, col.getBottom() - fill, col.getWidth() - 8, fill, 3);
                    g.setColour (white);
                    g.setFont (font (10.0f));
                    g.drawText ((gainDb >= 0 ? "+" : "") + juce::String (juce::roundToInt (gainDb)) + " dB", col.toNearestInt().withHeight (14), juce::Justification::centred);
                    g.setColour (soft);
                    g.setFont (font (10.0f, false));
                    g.drawText (names[b], juce::Rectangle<float> (col.getX(), col.getBottom(), col.getWidth(), 14).toNearestInt(), juce::Justification::centred);
                }
            } break;
            case kComp:
            {
                grid (g, r, 4, 4);
                auto at = [&] (float db) { return juce::Point<float> (r.getX() + (db + 60.0f) / 60.0f * r.getWidth(), r.getBottom() - (juce::jlimit (-60.0f, 12.0f, db) + 60.0f) / 72.0f * r.getHeight()); };
                g.setColour (soft.withAlpha (0.4f));
                g.drawLine (at (-60).x, at (-60).y, at (0).x, at (0).y, 1.0f);
                plot (g, r, 100, [&] (float x) { return compOutDb (fxValues, -60.0f + x * 60.0f); }, -60.0f, 12.0f);
                const float envDb = 20.0f * std::log10 (juce::jmax (1.0e-4f, meter (7)));
                if (envDb > -60.0f) { g.setColour (white); const auto dot = at (envDb); g.fillEllipse (dot.x - 3, dot.y - 3, 6, 6); }
                caption (g, "gain reduction " + juce::String (meter (6), 1) + " dB");
            } break;
            case kEq:
            {
                grid (g, r, 5, 4);
                plot (g, r, 160, [&] (float x) { return eqResponseDb (fxValues, 20.0f * std::pow (1000.0f, x)); }, -20.0f, 20.0f);
                caption (g, "frequency response");
            } break;
            case kChorus:
            {
                grid (g, r, 4, 2);
                const int voices = juce::jlimit (1, 4, (int) P (xChorVoices));
                for (int v = 0; v < voices; ++v)
                    plot (g, r, 120, [&] (float x) { return std::sin (2 * pi * (x * 1.5f + (float) v / (float) voices)) * (0.3f + 0.7f * P (xChorDepth)); }, -1.2f, 1.2f, v == 0 ? 2.0f : 1.2f);
                caption (g, "voices moving apart");
            } break;
            case kPhaser:
            {
                grid (g, r, 3, 3);
                const float centre = P (xPhsCenter) * std::pow (20.0f, 0.5f);
                const int stages = juce::jlimit (2, 12, (int) P (xPhsStages));
                plot (g, r, 200, [&] (float x) { const float f = 20.0f * std::pow (1000.0f, x); return 20.0f * std::log10 (juce::jmax (0.03f, std::abs (std::cos ((float) stages * std::atan (f / centre))))); }, -30.0f, 3.0f);
                caption (g, "notches");
            } break;
            case kFlanger:
            {
                grid (g, r, 3, 3);
                const float tau = (0.001f * P (xFlgDelay) + 0.003f * P (xFlgDepth)), g1 = 0.5f + 0.45f * P (xFlgFeed) * (P (xFlgNeg) > 0.5f ? -1.0f : 1.0f);
                plot (g, r, 240, [&] (float x) { const float f = 20.0f * std::pow (1000.0f, x), w = 2 * pi * f * tau; return 20.0f * std::log10 (juce::jmax (0.05f, std::hypot (1.0f + g1 * std::cos (w), g1 * std::sin (w)) * 0.5f)); }, -24.0f, 6.0f);
                caption (g, "comb filtering");
            } break;
            case kMonster: bars (g, r, 8, 0.35f + 0.6f * P (xMonFeed), P (xMonPing) > 0.5f); caption (g, "feedback repeats"); break;
            case kDelay: bars (g, r, 8, 0.2f + 0.75f * P (xDelFeed), P (xDelPing) > 0.5f); caption (g, P (xDelSync) > 0.5f ? "synced echoes" : juce::String ((int) P (xDelMs)) + " ms echoes"); break;
            case kFreeze:
            {
                uint32_t seed = 99;
                const float count = 28.0f, w = r.getWidth() / count;
                for (int i = 0; i < (int) count; ++i)
                {
                    seed = seed * 1664525u + 1013904223u;
                    const float h = r.getHeight() * (0.2f + 0.8f * (1.0f - (float) i / count) * (0.6f + 0.4f * (float) (seed >> 8) / 16777216.0f));
                    g.setColour (colour.withAlpha (0.5f + 0.5f * P (xFrzBlur)));
                    g.fillRect (r.getX() + w * (float) i + 1, r.getBottom() - h, w - 2, h);
                }
                caption (g, "held spectrum");
            } break;
            case kReverb:
            {
                grid (g, r, 4, 2);
                const int type = (int) P (xRevType);
                const float tail = type == 1 ? 0.2f + 0.8f * P (xRevSize) : type == 7 ? 3.0f : type == 8 ? 1.5f + 2.5f * P (xRevSize) : 0.4f + 2.6f * P (xRevSize);
                const float pre = P (xRevPre) / 1000.0f, total = tail + pre + 0.1f;
                juce::Path fill;
                fill.startNewSubPath (r.getX(), r.getBottom());
                for (int i = 0; i <= 120; ++i)
                {
                    const float t = (float) i / 120.0f * total, local = t - pre;
                    float v = t < pre ? 0.0f : std::exp (-local * 5.0f / tail * (0.6f + 0.8f * P (xRevDamp)));
                    if (type == 7) v = t < pre ? 0.0f : 0.85f;                                                        // infinite
                    else if (type == 5) v = t < pre ? 0.0f : std::sin (juce::MathConstants<float>::pi * juce::jlimit (0.0f, 1.0f, local / (tail * 0.5f))) * 0.9f * std::exp (-local * 1.5f / tail);   // reverse swell
                    else if (type == 6) v = local < 0.08f + 0.35f * P (xRevSize) ? 0.9f : 0.0f;                        // gated
                    else if (type == 3) v *= 0.55f + 0.45f * std::abs (std::sin (local * 60.0f));                      // spring ripple
                    else if (type == 4) v = 0.6f * v + 0.4f * std::exp (-local * 2.5f / tail) * (0.6f + 0.4f * std::sin (local * 30.0f));  // shimmer
                    fill.lineTo (r.getX() + (float) i / 120.0f * r.getWidth(), r.getBottom() - v * r.getHeight() * 0.95f);
                }
                fill.lineTo (r.getRight(), r.getBottom());
                fill.closeSubPath();
                g.setColour (colour.withAlpha (0.5f));
                g.fillPath (fill);
                glowPath (g, fill, colour, 1.5f);
                static const char* reverbNames[] = { "hall decay", "room decay", "plate decay", "spring ripples", "shimmer tail", "reverse swell", "gated tail", "infinite", "cathedral decay" };
                caption (g, reverbNames[juce::jlimit (0, numReverbTypes - 1, type)]);
            } break;
            case kFilter:
            {
                grid (g, r, 5, 3);
                constexpr int n = 2048;
                const auto bank = processor.bank();
                Filter probe;
                probe.set ((int) P (xFltType), P (xFltCutoff), P (xFltReso), 48000.0f, *bank);
                std::vector<std::complex<float>> d (n);
                for (int i = 0; i < n; ++i) d[(size_t) i] = probe.tick (i == 0 ? 0.25f : 0.0f) * 4.0f;
                fft (d.data(), n, false);
                plot (g, r, 160, [&] (float x)
                {
                    const float hz = 20.0f * std::pow (1000.0f, x), bin = hz / 48000.0f * n;
                    const int i = juce::jlimit (1, n / 2 - 1, (int) bin);
                    const float t = juce::jlimit (0.0f, 1.0f, bin - (float) i);
                    return juce::Decibels::gainToDecibels (std::abs (d[(size_t) i]) * (1.0f - t) + std::abs (d[(size_t) i + 1]) * t, -48.0f);
                }, -36.0f, 18.0f);
                caption (g, "frequency response");
            } break;
            case kLossy:
            {
                // Sound going in (dim) and what is left after the bad codec (bright), in 16 bands.
                const float w = r.getWidth() / (float) Lossy::bands;
                for (int b = 0; b < Lossy::bands; ++b)
                {
                    const float before = juce::jlimit (0.0f, 1.0f, meter (8 + b)), after = juce::jlimit (0.0f, 1.0f, meter (24 + b));
                    const float x = r.getX() + w * (float) b + 1.5f;
                    g.setColour (soft.withAlpha (0.25f));
                    g.fillRoundedRectangle (x, r.getBottom() - before * r.getHeight(), w - 3, juce::jmax (1.0f, before * r.getHeight()), 2);
                    g.setColour (colour.withAlpha (0.55f + 0.45f * glowAmount));
                    g.fillRoundedRectangle (x + 2, r.getBottom() - after * r.getHeight(), w - 7, juce::jmax (1.0f, after * r.getHeight()), 2);
                }
                const float cut = r.getX() + r.getWidth() * juce::jlimit (0.0f, 1.0f, std::log2 (P (xLosBand) / 20.0f) / 10.0f);
                g.setColour (white.withAlpha (0.5f));
                g.drawVerticalLine ((int) cut, r.getY(), r.getBottom());
                caption (g, "what the codec keeps");
            } break;
            case kResonator:
            {
                static constexpr float chords[7][4] = { { 1, 2, 4, 0.5f }, { 1, 1.5f, 2, 3 }, { 1, 1.1892f, 1.5f, 2 }, { 1, 1.2599f, 1.5f, 2 },
                                                        { 1, 1.3348f, 1.5f, 2 }, { 1, 1.1892f, 1.4142f, 2 }, { 1, 1.4142f, 2.1f, 2.9f } };
                const auto& ratio = chords[juce::jlimit (0, 6, (int) P (xResChord))];
                const float fb = 0.55f + 0.445f * P (xResDecay);
                grid (g, r, 5, 3);
                plot (g, r, 260, [&] (float x)
                {
                    const float f = 20.0f * std::pow (1000.0f, x);
                    float sum = 0;
                    for (int j = 0; j < 4; ++j) sum += 1.0f / std::sqrt (1.0f + fb * fb - 2.0f * fb * std::cos (2.0f * pi * f / (P (xResTune) * ratio[j])));
                    return 20.0f * std::log10 (juce::jmax (0.05f, sum * (1.0f - fb)));
                }, -20.0f, 12.0f);
                caption (g, "tuned peaks");
            } break;
            case kFormant:
            {
                grid (g, r, 5, 3);
                const float ratio = std::exp2 (P (xFmtShift) / 12.0f);
                auto vowel = [&] (float hz) { return 1.0f * std::exp (-std::pow (std::log2 (hz / 730.0f) / 0.22f, 2.0f)) + 0.7f * std::exp (-std::pow (std::log2 (hz / 1090.0f) / 0.2f, 2.0f))
                                                     + 0.45f * std::exp (-std::pow (std::log2 (hz / 2440.0f) / 0.2f, 2.0f)); };
                plot (g, r, 200, [&] (float x) { return vowel (20.0f * std::pow (1000.0f, x)); }, 0.0f, 1.5f, 1.0f, soft.withAlpha (0.55f));
                plot (g, r, 200, [&] (float x) { return vowel (20.0f * std::pow (1000.0f, x) / ratio); }, 0.0f, 1.5f);
                caption (g, juce::String (P (xFmtShift), 1) + " st vowel shift");
            } break;
            default: break;
        }
    }

    float fxValues[numFx] {};
    GremlinProcessor& processor;
    int slot, kind, copy;
    juce::Colour colour;
    float seen = -1;
};

// Round power switch in the colour of its effect.
struct Power : juce::ToggleButton
{
    Power (GremlinProcessor& p, int index, juce::Colour c) : colour (c)
    {
        attachment = std::make_unique<APVTS::ButtonAttachment> (p.state, gremlin::paramId (index), *this);
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }
    void paintButton (juce::Graphics& g, bool, bool) override
    {
        auto r = getLocalBounds().toFloat().reduced (3);
        g.setColour (getToggleState() ? colour : deep);
        g.fillRoundedRectangle (r, 6);
        g.setColour (getToggleState() ? deep : soft);
        const auto c = r.getCentre();
        juce::Path arc;
        arc.addCentredArc (c.x, c.y + 1, 7, 7, 0, 0.7f, juce::MathConstants<float>::twoPi - 0.7f, true);
        g.strokePath (arc, juce::PathStrokeType (2.0f));
        g.drawLine (c.x, c.y - 8, c.x, c.y, 2.0f);
    }
    juce::Colour colour;
    std::unique_ptr<APVTS::ButtonAttachment> attachment;
};

// One effect: coloured name tab, picture, its settings, power and remove.
struct Row : Page
{
    static constexpr int width = 1048, tab = 112, scopeX = 120, scopeW = 208, controlsX = 336, cell = 72;

    static int columns() { return (width - 56 - controlsX) / cell; }
    static int heightFor (int slot)
    {
        int n = 0;
        for (int i : fxInfo()[(size_t) (slot % numKinds)].knobs) n += i >= 0;
        return n <= columns() ? 106 : 192;
    }

    Row (GremlinProcessor& p, int slotNumber, std::function<void (int)> removeSlot)
        : Page (p), slot (slotNumber), kind (slotNumber % numKinds), copy (slotNumber / numKinds), colour (kindColour (slotNumber % numKinds))
    {
        const auto& info = fxInfo()[(size_t) kind];
        const int base = fxStart + copy * numFx;
        scope = add (new Scope (p, slot), scopeX, 8, scopeW, heightFor (slot) - 16);
        add (new Power (p, base + info.on, colour), width - 46, 10, 38, 38);
        auto* x = button ("remove", width - 50, 54, 46, [removeSlot, slotNumber] { removeSlot (slotNumber); }, 20);
        x->setColour (juce::TextButton::textColourOffId, soft);
        int n = 0;
        for (int i : info.knobs)
        {
            if (i < 0) continue;
            const auto& d = fxDefs()[(size_t) i];
            const int cx = controlsX + (n % columns()) * cell, cy = 8 + (n / columns()) * 92;
            ++n;
            if (d.kind == 2) toggle (base + i, d.name, cx, cy + 30, cell - 2);
            else if (! choicesFor (d.id).isEmpty())
            {
                auto* name = add (new juce::Label ({}, d.name), cx, cy + 8, cell - 2, 16);
                name->setFont (font (12.0f));
                name->setJustificationType (juce::Justification::centred);
                choice (base + i, cx + 1, cy + 30, cell - 4);
            }
            else knob (base + i, d.name, cx, cy, cell - 2, 84);
        }
    }

    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();
        g.setColour (panel);
        g.fillRoundedRectangle (r, 8);
        const bool on = processor.getParam (fxStart + copy * numFx + fxInfo()[(size_t) kind].on) > 0.5f;
        juce::Path banner;
        banner.addRoundedRectangle (0.0f, 8.0f, (float) tab, 34.0f, 5.0f);
        g.setColour (on ? colour : colour.withAlpha (0.35f));
        g.fillPath (banner);
        g.setColour (deep);
        g.setFont (font (14.0f));
        g.drawText (juce::String (fxInfo()[(size_t) kind].name).toUpperCase() + (copy > 0 ? " " + juce::String (copy + 1) : juce::String()),
                    juce::Rectangle<int> (8, 8, tab - 12, 34), juce::Justification::centredLeft);
    }
    void refresh() override { scope->refresh(); repaint (0, 0, tab, 46); }

    int slot, kind, copy;
    juce::Colour colour;
    Scope* scope = nullptr;
};

// The list on the left: light, name and a handle. Click to jump to an effect, drag the handle to reorder.
struct RackList : juce::Component
{
    static constexpr int rowH = 28;
    struct Owner { virtual ~Owner() = default; virtual const std::vector<int>& rack() const = 0; virtual void jump (int index) = 0; virtual void reorder (int from, int to) = 0; };

    explicit RackList (GremlinProcessor& p, Owner& o) : processor (p), owner (o) {}

    void paint (juce::Graphics& g) override
    {
        const auto& rack = owner.rack();
        for (int i = 0; i < (int) rack.size(); ++i)
        {
            const int kind = rack[(size_t) i] % numKinds, copy = rack[(size_t) i] / numKinds;
            const bool on = processor.getParam (fxStart + copy * numFx + fxInfo()[(size_t) kind].on) > 0.5f;
            const auto row = juce::Rectangle<int> (0, i * rowH, getWidth(), rowH - 2);
            g.setColour (i == dragging ? deep : panel.darker (on ? 0.0f : 0.25f));
            g.fillRoundedRectangle (row.toFloat(), 4);
            g.setColour (on ? kindColour (kind) : deep);
            g.fillRoundedRectangle (juce::Rectangle<float> (7.0f, (float) row.getY() + 8.0f, 12.0f, 10.0f), 2);
            g.setColour (on ? white : soft.withAlpha (0.7f));
            g.setFont (font (13.0f, on));
            g.drawText (juce::String (fxInfo()[(size_t) kind].name).toUpperCase() + (copy > 0 ? " " + juce::String (copy + 1) : juce::String()), row.withTrimmedLeft (28).withTrimmedRight (26), juce::Justification::centredLeft);
            g.setColour (soft);
            g.setFont (font (15.0f, false));
            g.drawText (juce::String::charToString (0x2195), row.withTrimmedLeft (row.getWidth() - 26), juce::Justification::centred);
        }
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        const int i = e.y / rowH;
        if (i < 0 || i >= (int) owner.rack().size()) return;
        if (e.x > getWidth() - 30) { dragging = i; repaint(); return; }
        if (e.x < 26)
        {
            const int slot = owner.rack()[(size_t) i];
            const int on = fxStart + slot / numKinds * numFx + fxInfo()[(size_t) (slot % numKinds)].on;
            processor.setParam (on, processor.getParam (on) > 0.5f ? 0.0f : 1.0f);
            repaint();
            return;
        }
        owner.jump (i);
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (dragging < 0) return;
        const int target = juce::jlimit (0, (int) owner.rack().size() - 1, e.y / rowH);
        if (target != dragging) { owner.reorder (dragging, target); dragging = target; repaint(); }
    }
    void mouseUp (const juce::MouseEvent&) override { dragging = -1; repaint(); }

    GremlinProcessor& processor;
    Owner& owner;
    int dragging = -1;
};

// The effect chain: add, remove, reorder. Sound runs from the top of the list to the bottom.
struct FxPage : Page, RackList::Owner
{
    explicit FxPage (GremlinProcessor& p) : Page (p), list (p, *this)
    {
        addButton.onClick = [this] { menu(); };
        addAndMakeVisible (addButton);
        addButton.setBounds (10, 10, 192, 30);
        listView.setViewedComponent (&list, false);
        listView.setScrollBarsShown (true, false);
        addAndMakeVisible (listView);
        listView.setBounds (10, 48, 196, 346);
        view.setViewedComponent (&canvas, false);
        view.setScrollBarsShown (true, false);
        addAndMakeVisible (view);
        view.setBounds (212, 0, 1068, 400);
        rebuild();
    }

    const std::vector<int>& rack() const override { return shown; }
    void jump (int index) override { if (index >= 0 && index < (int) tops.size()) view.setViewPosition (0, tops[(size_t) index]); }
    void reorder (int from, int to) override { move (from, to); rebuild(); }

    std::vector<int> current() const
    {
        ParamValues v;
        for (int i = 0; i < numFxAll; ++i) v[fxStart + i] = processor.getParam (fxStart + i);
        return GremlinProcessor::shownRack (v, *processor.bank());
    }
    void store (const std::vector<int>& r) { processor.editBank ([&] (Bank& b) { b.rack = r; }); }
    void move (int from, int to)
    {
        auto r = current();
        if (from < 0 || to < 0 || from >= (int) r.size() || to >= (int) r.size() || from == to) return;
        const int slot = r[(size_t) from];
        r.erase (r.begin() + from);
        r.insert (r.begin() + to, slot);
        store (r);
    }
    // This only changes the data; the timer redraws afterwards, so a row never deletes itself in the middle of its own click.
    void remove (int slot)
    {
        auto r = current();
        const auto at = std::find (r.begin(), r.end(), slot);
        if (at == r.end()) return;
        const int first = fxStart + slot / numKinds * numFx;
        const auto& info = fxInfo()[(size_t) (slot % numKinds)];
        processor.setParam (first + info.on, 0);
        processor.editBank ([&] (Bank& b)       // its modulation goes with it
        {
            b.mods.erase (std::remove_if (b.mods.begin(), b.mods.end(), [&] (const auto& m)
            {
                for (int k : info.knobs) if (k >= 0 && m.dest == first + k) return true;
                return false;
            }), b.mods.end());
        });
        r.erase (at);
        store (r);
    }
    void menu()
    {
        juce::PopupMenu m;
        const auto r = current();
        juce::Component::SafePointer<FxPage> safe (this);
        for (int k = 0; k < numKinds; ++k)
        {
            int free = -1, count = 0;
            for (int c = fxCopies - 1; c >= 0; --c)
                if (std::find (r.begin(), r.end(), c * numKinds + k) == r.end()) free = c;
                else ++count;
            const auto label = juce::String (fxInfo()[(size_t) k].name) + (count > 0 ? "  (" + juce::String (count) + " added)" : juce::String());
            m.addItem (label, free >= 0, false, [safe, k, free]
            {
                if (safe == nullptr) return;
                const int first = fxStart + free * numFx;
                const auto& info = fxInfo()[(size_t) k];
                for (int i : info.knobs) if (i >= 0) safe->processor.setParam (first + i, fxDefs()[(size_t) i].def);    // a new copy starts fresh
                auto next = safe->current();
                next.push_back (free * numKinds + k);
                safe->store (next);
                safe->processor.setParam (first + info.on, 1);
            });
        }
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&addButton));
    }

    void rebuild()
    {
        shown = current();
        rows.clear();
        tops.clear();
        int y = 4;
        for (int slot : shown)
        {
            auto* row = rows.add (new Row (processor, slot, [this] (int s) { remove (s); }));
            canvas.addAndMakeVisible (row);
            row->setBounds (0, y, Row::width, Row::heightFor (slot));
            tops.push_back (y - 4);
            y += Row::heightFor (slot) + 6;
        }
        canvas.setSize (Row::width + 4, juce::jmax (396, y));
        list.setSize (listView.getWidth() - 4, juce::jmax (1, (int) shown.size()) * RackList::rowH);
        list.repaint();
    }
    void refresh() override
    {
        if (shown != current()) rebuild();
        for (auto* row : rows) row->refresh();
        list.repaint();
    }

    RackList list;
    juce::Viewport listView, view;
    juce::Component canvas;
    juce::TextButton addButton { "+  Add FX" };
    juce::OwnedArray<Row> rows;
    std::vector<int> shown, tops;
};
} // namespace ui
