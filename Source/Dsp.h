#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>
#include <cstdint>

#include "SynthParams.h"

namespace y2k
{
constexpr double kTwoPi = 6.283185307179586476925286766559;

/** Tiny xorshift RNG (real-time safe, deterministic). */
struct FastRandom
{
    uint32_t s = 0x1234abcdU;
    uint32_t nextU32() noexcept { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float nextFloat() noexcept { return (float) (nextU32() >> 8) * (1.0f / 16777216.0f); }          // [0,1)
    float nextBipolar() noexcept { return nextFloat() * 2.0f - 1.0f; }                              // [-1,1)
};

/** RBJ high-shelf biquad. */
struct HighShelf
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;

    void set (double sampleRate, double freq, double gainDb, double q = 0.707) noexcept
    {
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w0 = kTwoPi * freq / sampleRate;
        const double cw = std::cos (w0), sw = std::sin (w0);
        const double alpha = sw / (2.0 * q);
        const double sA = 2.0 * std::sqrt (A) * alpha;
        const double nb0 = A * ((A + 1) + (A - 1) * cw + sA);
        const double nb1 = -2.0 * A * ((A - 1) + (A + 1) * cw);
        const double nb2 = A * ((A + 1) + (A - 1) * cw - sA);
        const double na0 = (A + 1) - (A - 1) * cw + sA;
        const double na1 = 2.0 * ((A - 1) - (A + 1) * cw);
        const double na2 = (A + 1) - (A - 1) * cw - sA;
        b0 = (float) (nb0 / na0); b1 = (float) (nb1 / na0); b2 = (float) (nb2 / na0);
        a1 = (float) (na1 / na0); a2 = (float) (na2 / na0);
    }

    void reset() noexcept { z1 = z2 = 0.0f; }

    float process (float x) noexcept
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
};

/** One-pole high-pass. */
struct OnePoleHP
{
    float a = 0.0f, lp = 0.0f;
    void set (double sampleRate, double fc) noexcept { a = 1.0f - std::exp ((float) (-kTwoPi * fc / sampleRate)); }
    void reset() noexcept { lp = 0.0f; }
    float process (float x) noexcept { lp += a * (x - lp); return x - lp; }
};

//==============================================================================
/** Global LFO: free-running (Hz) or locked to the host tempo / timeline (note divisions). */
class Lfo
{
public:
    void reset() noexcept { phase = 0.0; held = 0.0f; }

    /** Advance by n samples and return the bipolar value (-1..1) at the end. ppq < 0 means "no host position available". */
    float advance (int n, const LfoParams& p, double sampleRate, double bpm, double ppq) noexcept
    {
        double newPhase;
        if (p.sync && ppq >= 0.0)
            newPhase = std::fmod (ppq / (double) p.beats, 1.0);
        else
        {
            const double cps = p.sync ? bpm / 60.0 / (double) p.beats : (double) p.rateHz;
            newPhase = phase + cps / sampleRate * (double) n;
            newPhase -= std::floor (newPhase);
        }

        if (newPhase < phase)            // wrapped -> new sample & hold value
            held = rng.nextBipolar();
        phase = newPhase;

        const float ph = (float) phase;
        switch (p.shape)
        {
            case 0:  return std::sin ((float) kTwoPi * ph);
            case 1:  return 4.0f * std::abs (ph - 0.5f) - 1.0f;
            case 2:  return 2.0f * ph - 1.0f;
            case 3:  return ph < 0.5f ? 1.0f : -1.0f;
            default: return held;
        }
    }

private:
    double phase = 0.0;
    float held = 0.0f;
    FastRandom rng;
};
} // namespace y2k
