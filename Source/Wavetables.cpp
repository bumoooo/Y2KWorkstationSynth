#include "Wavetables.h"

#include <juce_dsp/juce_dsp.h>
#include <cstdint>

namespace y2k
{
namespace
{
constexpr double kPi = 3.14159265358979323846;

struct Coef { double re = 0.0, im = 0.0; };   // waveform = sum_h ( re_h cos(2 pi h t) + im_h sin(2 pi h t) )

Coef lerpCoef (const Coef& a, const Coef& b, double t) { return { a.re + (b.re - a.re) * t, a.im + (b.im - a.im) * t }; }

uint32_t hash32 (uint32_t x)
{
    x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16;
    return x;
}
double rnd01 (uint32_t a, uint32_t b) { return (double) hash32 (a * 2654435761U ^ hash32 (b + 0x9e3779b9U)) / 4294967296.0; }

//==============================================================================
// Bank 0 - Analog morph: saw -> square -> 25 % pulse -> triangle
Coef analogKey (int key, int h)
{
    const double u = 1.0 / (double) h;
    switch (key)
    {
        case 0:  return { 0.0, u };                                                       // saw
        case 1:  return { 0.0, (h & 1) ? 2.0 * u : 0.0 };                                // square
        case 2:  return { 2.0 * u * std::sin (kPi * h * 0.25), 0.0 };                    // 25 % pulse
        default: return { 0.0, (h & 1) ? 1.273 * u * u * ((h % 4 == 1) ? 1.0 : -1.0) : 0.0 };   // triangle
    }
}
Coef bankAnalog (double m, int h)
{
    const double t = m * 3.0;
    const int k = std::min (2, (int) t);
    return lerpCoef (analogKey (k, h), analogKey (k + 1, h), t - k);
}

// Bank 1 - Glass / bell: sparse partial clusters whose spacing widens with the morph (more "metallic")
Coef bankGlass (double m, int h)
{
    const double spacing = 1.5 + 2.2 * m;
    const double x = (double) h / spacing;
    const double d = std::abs (x - std::round (x)) * spacing;
    const double w = std::exp (-d * d / (2.0 * 0.30 * 0.30));
    double amp = std::pow ((double) h, -0.6) * (0.04 + w);
    if (h == 1) amp *= 2.0;
    amp *= 1.0 + m * std::min (h, 40) / 20.0;
    return { 0.0, amp };
}

// Bank 2 - Vowel formants A-E-I-O-U on a glottal-style source
Coef bankVox (double m, int h)
{
    static const double F[5][3] = { { 730, 1090, 2440 }, { 530, 1840, 2480 }, { 270, 2290, 3010 }, { 570, 840, 2410 }, { 300, 870, 2240 } };
    static const double bw[3] = { 90.0, 120.0, 170.0 }, gain[3] = { 1.0, 0.7, 0.4 };
    const double t = m * 4.0;
    const int k = std::min (3, (int) t);
    const double fr = t - k;
    const double fh = (double) h * 130.0;
    double sum = 0.01;
    for (int j = 0; j < 3; ++j)
    {
        const double fj = F[k][j] + (F[k + 1][j] - F[k][j]) * fr;
        const double z = (fh - fj) / bw[j];
        sum += gain[j] * std::exp (-0.5 * z * z);
    }
    return { 0.0, std::pow ((double) h, -1.1) * sum };
}

// Bank 3 - Digital organ: drawbar registrations (flute -> full -> bright) plus a little digital sparkle
Coef bankOrgan (double m, int h)
{
    static const int    hn[10]  = { 1, 2, 3, 4, 5, 6, 8, 10, 12, 16 };
    static const double r0[10]  = { 1.0, 0.35, 0.10, 0.05, 0, 0, 0, 0, 0, 0 };
    static const double r1[10]  = { 1.0, 0.90, 0.70, 0.80, 0.50, 0.50, 0.35, 0.20, 0.15, 0.10 };
    static const double r2[10]  = { 0.5, 0.80, 0.90, 1.00, 1.00, 1.00, 0.90, 0.70, 0.60, 0.50 };
    double amp = 0.0;
    for (int i = 0; i < 10; ++i)
        if (hn[i] == h)
            amp = (m < 0.5) ? r0[i] + (r1[i] - r0[i]) * (m * 2.0) : r1[i] + (r2[i] - r1[i]) * ((m - 0.5) * 2.0);
    if (h == 20 || h == 24 || h == 28 || h == 32) amp += 0.12 * m;
    return { 0.0, amp };
}

// Bank 4 - Bright synth strings: saw with a sweeping low-pass slope, presence bump and "ensemble" phase scatter
Coef bankStrings (double m, int h)
{
    const double hc = 4.0 * (1.0 + 14.0 * m);
    const double z = ((double) h - 1.6 * hc) / (0.5 * hc + 1.0);
    double amp = (1.0 / (double) h) / std::sqrt (1.0 + ((double) h / hc) * ((double) h / hc));
    amp *= 1.0 + 0.5 * std::exp (-0.5 * z * z);
    amp *= 1.0 + 0.3 * std::cos (2.0 * kPi * (double) h / (5.0 + 8.0 * m));
    const double phi = h == 1 ? 0.0 : 0.9 * (rnd01 ((uint32_t) h, 4) - 0.5) * kPi;
    return { amp * std::sin (phi), amp * std::cos (phi) };
}

// Bank 5 - FM tines: exact spectrum of sin(t + beta sin t) -> J(k-1) + (-1)^k J(k+1); morph = modulation index
Coef bankFmTines (double m, int h)
{
    if (h > 90) return {};
    const double beta = 0.15 + m * 5.5;
    const double j0 = std::cyl_bessel_j ((double) (h - 1), beta);
    const double j1 = std::cyl_bessel_j ((double) (h + 1), beta);
    return { 0.0, j0 + ((h & 1) ? -j1 : j1) };
}

// Bank 6 - PWM pulse: duty cycle sweeps 50 % -> 5 %
Coef bankPwm (double m, int h)
{
    const double u = 1.0 / (double) h;
    const double d = 0.5 - 0.45 * m;
    return { 2.0 * u * std::sin (kPi * (double) h * d), 0.2 * u };
}

// Bank 7 - Digital pad: moving spectral band with scattered phases (glassy, vaguely vocal, very "2000s")
Coef bankDigitalPad (double m, int h)
{
    const double c = 2.0 + 38.0 * m, w = 2.5 + 10.0 * m;
    const double z = ((double) h - c) / w;
    const double amp = std::pow ((double) h, -0.9) * (0.35 + 0.65 * std::exp (-0.5 * z * z));
    const double phi = 2.0 * kPi * rnd01 ((uint32_t) h, 7);
    return { amp * std::cos (phi), amp * std::sin (phi) };
}

Coef bankCoef (int bank, double m, int h)
{
    switch (bank)
    {
        case 0:  return bankAnalog (m, h);
        case 1:  return bankGlass (m, h);
        case 2:  return bankVox (m, h);
        case 3:  return bankOrgan (m, h);
        case 4:  return bankStrings (m, h);
        case 5:  return bankFmTines (m, h);
        case 6:  return bankPwm (m, h);
        default: return bankDigitalPad (m, h);
    }
}
} // namespace

//==============================================================================
const Wavetables& Wavetables::get()
{
    static const Wavetables instance;   // C++11 guarantees thread-safe initialisation
    return instance;
}

Wavetables::Wavetables()
{
    constexpr int N = kTableSize;
    data.assign ((size_t) kNumBanks * kNumFrames * kNumLevels * (N + 3), 0.0f);

    juce::dsp::FFT fft (11);   // 2^11 = 2048
    static_assert (kTableSize == 2048, "FFT order is hard-wired to 11");
    std::vector<float> buf ((size_t) N * 2);
    std::vector<double> re ((size_t) N / 2), im ((size_t) N / 2);

    for (int bank = 0; bank < kNumBanks; ++bank)
    {
        for (int frame = 0; frame < kNumFrames; ++frame)
        {
            const double m = (double) frame / (double) (kNumFrames - 1);

            for (int h = 1; h < N / 2; ++h)
            {
                const auto c = bankCoef (bank, m, h);
                re[(size_t) h] = c.re;
                im[(size_t) h] = c.im;
            }

            float gain = 1.0f;

            for (int level = 0; level < kNumLevels; ++level)
            {
                const int maxH = level == 0 ? (N / 2 - 1) : std::max (1, (N / 2) >> level);

                std::fill (buf.begin(), buf.end(), 0.0f);
                for (int h = 1; h <= maxH; ++h)
                {
                    buf[(size_t) (2 * h)]     = (float) (re[(size_t) h] * 0.5);
                    buf[(size_t) (2 * h + 1)] = (float) (-im[(size_t) h] * 0.5);
                }
                fft.performRealOnlyInverseTransform (buf.data());

                if (level == 0)
                {
                    // One gain per frame (measured on the full-bandwidth table) so every level of a frame is equally loud,
                    // and every frame sits at a similar loudness: target RMS 0.4 with a peak cap.
                    double sum = 0.0, peak = 1.0e-9;
                    for (int i = 0; i < N; ++i)
                    {
                        sum += (double) buf[(size_t) i] * buf[(size_t) i];
                        peak = std::max (peak, (double) std::abs (buf[(size_t) i]));
                    }
                    const double rms = std::sqrt (sum / N) + 1.0e-12;
                    gain = (float) std::min (0.4 / rms, 1.6 / peak);
                }

                float* t = data.data() + (size_t) (((bank * kNumFrames + frame) * kNumLevels + level) * (N + 3));
                for (int i = 0; i < N; ++i)
                    t[1 + i] = buf[(size_t) i] * gain;
                t[0]     = t[N];        // wrap guards for the cubic interpolator
                t[N + 1] = t[1];
                t[N + 2] = t[2];
            }
        }
    }
}
} // namespace y2k
