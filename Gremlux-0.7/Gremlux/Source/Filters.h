// Filter types shared by the synth filters and the Filter effect. Plain C++17.
#pragma once
#include <array>
#include <vector>
#include "Tables.h"

namespace gremlin
{
// Older saves store these numbers, so new types go on the end.
enum FilterType { fLow12, fBand, fHigh12, fLow24, fHigh24, fNotch, fPeak, fLadder, fCombPlus, fCombMinus, fFormant, fPhaser, fDirty, fUser1, fUser2,
                  fLow6, fHigh6, fBand24, fLowShelf, fHighShelf, fAllpass, fFormantEe, fFormantOo, fAcid, fScream, numFilterTypes };
inline bool isUserFilter (int type) { return type == fUser1 || type == fUser2; }
inline const char* filterName (int i)
{
    static const char* n[] = { "Low 12", "Band", "High 12", "Low 24", "High 24", "Notch", "Peak", "Ladder",
                               "Comb +", "Comb -", "Formant Ah", "Phaser", "Dirty", "User 1", "User 2",
                               "Low 6", "High 6", "Band 24", "Low Shelf", "High Shelf", "Allpass", "Formant Ee", "Formant Oo", "Acid", "Scream" };
    return n[std::clamp (i, 0, numFilterTypes - 1)];
}

struct Svf
{
    float ic1 = 0, ic2 = 0, a1 = 0, a2 = 0, a3 = 0, k = 1;
    void set (float g, float damping)
    {
        k = damping;
        a1 = 1.0f / (1.0f + g * (g + k)); a2 = g * a1; a3 = g * a2;
    }
    void tick (float x, float& low, float& band)
    {
        const float v3 = x - ic2;
        band = a1 * ic1 + a2 * v3;
        low = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * band - ic1;
        ic2 = 2.0f * low - ic2;
    }
};

// One channel of any filter type.
struct Filter
{
    static constexpr int bands = 20, combSize = 4096;
    std::array<Svf, bands> svf;
    std::array<float, bands> gain {};
    std::array<float, 4> stage {};
    std::vector<float> comb = std::vector<float> (combSize, 0.0f);
    int write = 0, type = 0;
    float delay = 100, feedback = 0, coeff = 0, last = 0;

    void reset()
    {
        for (auto& s : svf) s.ic1 = s.ic2 = 0;
        stage = {};
        std::fill (comb.begin(), comb.end(), 0.0f);
        last = 0;
    }

    static float warped (float hz, float sr) { return std::tan ((float) pi * std::clamp (hz, 16.0f, sr * 0.45f) / sr); }

    template <typename BankType>
    void set (int newType, float cutoff, float reso, float sr, const BankType& bank)
    {
        type = newType;
        const float damping = 2.0f - 1.9f * reso;

        if (type == fFormant || type == fFormantEe || type == fFormantOo)
        {
            const float scale = std::clamp (std::sqrt (cutoff / 1500.0f), 0.3f, 3.0f);
            const float vowels[3][3] = { { 730.0f, 1090.0f, 2440.0f }, { 270.0f, 2290.0f, 3010.0f }, { 300.0f, 870.0f, 2240.0f } };
            const float* hz = vowels[type == fFormant ? 0 : type == fFormantEe ? 1 : 2];
            for (int i = 0; i < 3; ++i) svf[(size_t) i].set (warped (hz[i] * scale * (i == 0 ? 1.2f - reso * 0.7f : 0.8f + reso * 0.8f), sr), 0.12f);
        }
        else if (isUserFilter (type))
        {
            const auto& curve = bank.curves[(size_t) (type - fUser1)];
            for (int i = 0; i < bands; ++i)
            {
                const float octave = -4.75f + 0.5f * (float) i;
                const float hz = cutoff * std::exp2 (octave);
                const float index = (octave + 5.0f) / 10.0f * (curvePoints - 1);
                gain[(size_t) i] = hz > sr * 0.45f || hz < 20.0f ? 0.0f : curveGain (curve[(size_t) index]);
                svf[(size_t) i].set (warped (hz, sr), 0.45f - 0.3f * reso);
            }
        }
        else if (type == fCombPlus || type == fCombMinus)
        {
            delay = std::clamp (sr / std::max (cutoff, 20.0f), 2.0f, (float) combSize - 2.0f);
            feedback = (type == fCombPlus ? 1.0f : -1.0f) * (0.3f + 0.67f * reso);
        }
        else if (type == fLow6 || type == fHigh6)
        {
            coeff = 1.0f - std::exp (-2.0f * (float) pi * std::clamp (cutoff, 16.0f, sr * 0.45f) / sr);
        }
        else if (type == fLowShelf || type == fHighShelf)
        {
            coeff = 1.0f - std::exp (-2.0f * (float) pi * std::clamp (cutoff, 16.0f, sr * 0.45f) / sr);
            feedback = std::pow (10.0f, (reso * 24.0f - 6.0f) / 20.0f) - 1.0f;       // reso sets the boost or cut: -6 to +18 dB
        }
        else if (type == fAcid || type == fScream)
        {
            const float g = warped (cutoff, sr);
            svf[0].set (g, type == fAcid ? 0.7f - 0.62f * reso : 1.9f - 1.82f * reso);
            svf[1].set (g, type == fAcid ? 0.9f : 1.2f - 0.5f * reso);
            feedback = reso;
        }
        else if (type == fAllpass)
        {
            svf[0].set (warped (cutoff, sr), damping);
        }
        else if (type == fBand24)
        {
            const float g = warped (cutoff, sr);
            svf[0].set (g, damping);
            svf[1].set (g, damping);
        }
        else if (type == fLadder || type == fPhaser)
        {
            const float g = warped (cutoff, sr);
            coeff = type == fLadder ? g / (1.0f + g) : (g - 1.0f) / (g + 1.0f);
            feedback = type == fLadder ? reso * 3.8f : reso * 0.85f;
        }
        else
        {
            const float g = warped (cutoff, sr);
            svf[0].set (g, type == fLow24 || type == fHigh24 ? 1.6f : damping);
            svf[1].set (g, damping);
        }
    }

    float tick (float x)
    {
        float low = 0, band = 0;
        if (type == fFormant || type == fFormantEe || type == fFormantOo)
        {
            float out = 0;
            for (int i = 0; i < 3; ++i) { svf[(size_t) i].tick (x, low, band); out += band * (i == 0 ? 0.35f : 0.25f); }
            return out;
        }
        if (isUserFilter (type))
        {
            float out = 0;
            for (int i = 0; i < bands; ++i)
                if (gain[(size_t) i] > 0.0f)
                {
                    svf[(size_t) i].tick (x, low, band);
                    out += ((i & 1) ? -0.6f : 0.6f) * gain[(size_t) i] * svf[(size_t) i].k * band;
                }
            return out;
        }
        if (type == fCombPlus || type == fCombMinus)
        {
            float read = (float) write - delay;
            if (read < 0) read += combSize;
            const int i = (int) read;
            const float frac = read - (float) i;
            const float d = comb[(size_t) i] + frac * (comb[(size_t) ((i + 1) % combSize)] - comb[(size_t) i]);
            const float y = x + d * feedback;
            comb[(size_t) write] = std::clamp (y, -8.0f, 8.0f);
            write = (write + 1) % combSize;
            return y * 0.6f;
        }
        if (type == fLadder)
        {
            float y = std::tanh (x - feedback * last);
            for (auto& s : stage) { const float v = (y - s) * coeff; y = v + s; s = y + v; }
            last = y;
            return y * (1.0f + feedback * 0.3f);
        }
        if (type == fPhaser)
        {
            float y = x + feedback * last;
            for (auto& s : stage) { const float out = coeff * y + s; s = y - coeff * out; y = out; }
            last = y;
            return 0.6f * (x + y);
        }

        if (type == fLow6) { last += coeff * (x - last); return last; }
        if (type == fHigh6) { last += coeff * (x - last); return x - last; }
        if (type == fLowShelf) { last += coeff * (x - last); return x + feedback * last; }
        if (type == fHighShelf) { last += coeff * (x - last); return x + feedback * (x - last); }
        if (type == fBand24)
        {
            svf[0].tick (x, low, band);
            float l2 = 0, b2 = 0;
            svf[1].tick (band * svf[0].k, l2, b2);
            return b2 * 1.4f;
        }
        if (type == fAllpass) { svf[0].tick (x, low, band); return x - 2.0f * svf[0].k * band; }
        if (type == fAcid)
        {
            // Resonant 24 dB low-pass with the resonance pushed back through a saturator.
            svf[0].tick (std::tanh (x * 1.5f - feedback * 0.9f * last), low, band);
            svf[1].tick (low, low, band);
            last = low;
            return std::tanh (low * 1.6f) * 0.9f;
        }
        if (type == fScream)
        {
            svf[0].tick (x, low, band);
            const float y = std::tanh (band * (3.0f + 9.0f * feedback));
            svf[1].tick (y, low, band);
            return low * 0.7f;
        }

        svf[0].tick (x, low, band);
        const float high = x - svf[0].k * band - low;
        switch (type)
        {
            case fBand:   return band;
            case fHigh12: return high;
            case fNotch:  return x - svf[0].k * band;
            case fPeak:   return x + band * (2.0f - svf[0].k);
            case fDirty:  return std::tanh (low * 4.0f) * 0.6f;
            case fLow24:  svf[1].tick (low, low, band); return low;
            case fHigh24: { float l2 = 0, b2 = 0; svf[1].tick (high, l2, b2); return high - svf[1].k * b2 - l2; }
            default:      return low;
        }
    }
};
} // namespace gremlin
