#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace y2k
{
constexpr int kTableSize = 2048;   // samples per single-cycle frame
constexpr int kNumLevels = 11;     // band-limited mip levels (one per octave of pitch)
constexpr int kNumFrames = 16;     // morph frames per bank
constexpr int kNumBanks  = 8;

/** 4-point Catmull-Rom (cubic Hermite) interpolation. p[-1], p[0], p[1], p[2] are neighbouring samples, t in [0,1). */
inline float cubicInterp (const float* p, float t) noexcept
{
    const float a = p[-1], b = p[0], c = p[1], d = p[2];
    return b + 0.5f * t * (c - a + t * (2.0f * a - 5.0f * b + 4.0f * c - d + t * (3.0f * (b - c) + d - a)));
}

/**
    Procedurally generated wavetable banks (no samples are used anywhere): every frame is built from a harmonic
    spectrum and rendered with an inverse FFT at start-up, once per mip level so that high notes read a band-limited copy.
*/
class Wavetables
{
public:
    /** Builds the tables on first use (thread-safe). */
    static const Wavetables& get();

    /** Table for (bank, frame, level). The array has kTableSize + 3 floats: [0] = wrap guard, [1..N] = samples, [N+1], [N+2] = wrap guard. */
    const float* frame (int bank, int frameIndex, int level) const noexcept
    {
        return data.data() + (size_t) (((bank * kNumFrames + frameIndex) * kNumLevels + level) * (kTableSize + 3));
    }

    /** Mip level for a phase increment given in cycles per sample. */
    static int levelFor (double cyclesPerSample) noexcept
    {
        const double x = cyclesPerSample * (double) kTableSize;
        if (x <= 1.0) return 0;
        return std::min ((int) std::ceil (std::log2 (x)), kNumLevels - 1);
    }

    /** Reads the bank at morph position `pos` (0..1) and phase (0..1) with cubic interpolation. */
    float read (int bank, float pos, int level, double phase) const noexcept
    {
        const float fp = std::min (std::max (pos, 0.0f), 1.0f) * (float) (kNumFrames - 1);
        int f0 = (int) fp;
        if (f0 >= kNumFrames - 1) f0 = kNumFrames - 2;
        const float fr = fp - (float) f0;

        const double x = phase * (double) kTableSize;
        int i = (int) x;
        const float t = (float) (x - (double) i);
        i &= (kTableSize - 1);

        const float* a = frame (bank, f0, level) + 1 + i;
        const float* b = frame (bank, f0 + 1, level) + 1 + i;
        const float va = cubicInterp (a, t);
        const float vb = cubicInterp (b, t);
        return va + (vb - va) * fr;
    }

private:
    Wavetables();
    std::vector<float> data;
};
} // namespace y2k
