#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

#include "Dsp.h"

namespace y2k
{
//==============================================================================
/** Wide stereo ensemble: three slowly modulated taps per side with decorrelated LFOs. */
class Ensemble
{
public:
    void prepare (double sr)
    {
        sampleRate = sr;
        size = 1;
        while ((double) size < sr * 0.08) size <<= 1;
        mask = size - 1;
        bufL.assign ((size_t) size, 0.0f);
        bufR.assign ((size_t) size, 0.0f);
        writePos = 0;
        for (auto& p : phase) p = 0.0;
        mix.reset (sr, 0.03);
        mix.setCurrentAndTargetValue (0.0f);
    }

    void setParams (float mixAmount, float depthAmount) noexcept { mix.setTargetValue (mixAmount); depth = depthAmount; }

    void process (float* l, float* r, int n) noexcept
    {
        static const double rates[3] = { 0.41, 0.63, 0.89 };
        static const double baseMs[3] = { 9.0, 13.0, 17.0 };
        const float depthSamples = (float) ((0.0006 + 0.0040 * (double) depth) * sampleRate);

        for (int i = 0; i < n; ++i)
        {
            const float inL = l[i], inR = r[i];
            bufL[(size_t) writePos] = inL;
            bufR[(size_t) writePos] = inR;

            float wetL = 0.0f, wetR = 0.0f;
            for (int k = 0; k < 3; ++k)
            {
                const float base = (float) (baseMs[k] * 0.001 * sampleRate);
                const float ph = (float) phase[k];
                const float third = (float) k / 3.0f;
                wetL += tap (bufL, base + depthSamples * std::sin ((float) kTwoPi * (ph + third)));
                wetR += tap (bufR, base + depthSamples * std::sin ((float) kTwoPi * (ph + third + 0.5f)));
                phase[k] += rates[k] / sampleRate;
                if (phase[k] >= 1.0) phase[k] -= 1.0;
            }
            wetL *= (1.0f / 3.0f);
            wetR *= (1.0f / 3.0f);

            const float m = mix.getNextValue();
            const float comp = 1.0f / (1.0f + 0.45f * m);
            // cross-feed a little of the opposite wet signal for extra width
            l[i] = (inL + m * (wetL * 1.1f - wetR * 0.25f)) * comp;
            r[i] = (inR + m * (wetR * 1.1f - wetL * 0.25f)) * comp;

            writePos = (writePos + 1) & mask;
        }
    }

private:
    float tap (const std::vector<float>& b, float delaySamples) const noexcept
    {
        float rp = (float) writePos - delaySamples;
        while (rp < 0.0f) rp += (float) size;
        const int i0 = (int) rp;
        const float fr = rp - (float) i0;
        return b[(size_t) (i0 & mask)] * (1.0f - fr) + b[(size_t) ((i0 + 1) & mask)] * fr;
    }

    double sampleRate = 44100.0, phase[3] {};
    std::vector<float> bufL, bufR;
    int size = 1, mask = 0, writePos = 0;
    float depth = 0.5f;
    juce::SmoothedValue<float> mix;
};

//==============================================================================
/** Ping-pong delay (tempo-sync or free time) with lightly darkened feedback. */
class PingPongDelay
{
public:
    void prepare (double sr)
    {
        sampleRate = sr;
        size = 1;
        while ((double) size < sr * 4.2) size <<= 1;
        mask = size - 1;
        bufL.assign ((size_t) size, 0.0f);
        bufR.assign ((size_t) size, 0.0f);
        writePos = 0;
        lpL = lpR = 0.0f;
        timeMs.reset (sr, 0.1);    timeMs.setCurrentAndTargetValue (375.0f);
        feedback.reset (sr, 0.03); feedback.setCurrentAndTargetValue (0.0f);
        mix.reset (sr, 0.03);      mix.setCurrentAndTargetValue (0.0f);
    }

    void setParams (float timeInMs, float fb, float m) noexcept
    {
        timeMs.setTargetValue (juce::jlimit (1.0f, 4000.0f, timeInMs));
        feedback.setTargetValue (juce::jlimit (0.0f, 0.92f, fb));
        mix.setTargetValue (m);
    }

    void process (float* l, float* r, int n) noexcept
    {
        for (int i = 0; i < n; ++i)
        {
            const float d = timeMs.getNextValue() * 0.001f * (float) sampleRate;
            const float fb = feedback.getNextValue();
            const float m = mix.getNextValue();

            const float inL = l[i], inR = r[i];
            const float dl = tap (bufL, d);
            const float dr = tap (bufR, d);

            lpL += (dl - lpL) * 0.65f;
            lpR += (dr - lpR) * 0.65f;

            bufL[(size_t) writePos] = 0.5f * (inL + inR) + lpR * fb;   // ping-pong: each side feeds the other
            bufR[(size_t) writePos] = lpL * fb;

            l[i] = inL + dl * m;
            r[i] = inR + dr * m;

            writePos = (writePos + 1) & mask;
        }
    }

private:
    float tap (const std::vector<float>& b, float delaySamples) const noexcept
    {
        float rp = (float) writePos - delaySamples;
        while (rp < 0.0f) rp += (float) size;
        const int i0 = (int) rp;
        const float fr = rp - (float) i0;
        return b[(size_t) (i0 & mask)] * (1.0f - fr) + b[(size_t) ((i0 + 1) & mask)] * fr;
    }

    double sampleRate = 44100.0;
    std::vector<float> bufL, bufR;
    int size = 1, mask = 0, writePos = 0;
    float lpL = 0.0f, lpR = 0.0f;
    juce::SmoothedValue<float> timeMs, feedback, mix;
};

//==============================================================================
/** Freeverb core run 100 % wet on a copy, blended by us. "Bright" lowers the damping for a glassy digital tail. */
class BrightReverb
{
public:
    void prepare (double sr)
    {
        reverb.setSampleRate (sr);
        reverb.reset();
        mix.reset (sr, 0.03);
        mix.setCurrentAndTargetValue (0.0f);
        lastSize = lastBright = -1.0f;
    }

    void setParams (float size, float bright, float m) noexcept
    {
        mix.setTargetValue (m);
        if (std::abs (size - lastSize) > 1.0e-4f || std::abs (bright - lastBright) > 1.0e-4f)
        {
            lastSize = size; lastBright = bright;
            juce::Reverb::Parameters p;
            p.roomSize = size;
            p.damping  = 0.6f * (1.0f - bright);
            p.wetLevel = 1.0f / 3.0f;     // JUCE scales wet by 3 -> unity
            p.dryLevel = 0.0f;
            p.width    = 1.0f;
            p.freezeMode = 0.0f;
            reverb.setParameters (p);
        }
    }

    void process (float* l, float* r, int n) noexcept
    {
        int done = 0;
        while (done < n)
        {
            const int chunk = std::min (n - done, (int) wetL.size());
            std::copy (l + done, l + done + chunk, wetL.begin());
            std::copy (r + done, r + done + chunk, wetR.begin());
            reverb.processStereo (wetL.data(), wetR.data(), chunk);

            for (int i = 0; i < chunk; ++i)
            {
                const float m = mix.getNextValue();
                l[done + i] += wetL[(size_t) i] * m * 1.6f;
                r[done + i] += wetR[(size_t) i] * m * 1.6f;
            }
            done += chunk;
        }
    }

private:
    juce::Reverb reverb;
    juce::SmoothedValue<float> mix;
    std::array<float, 1024> wetL {}, wetR {};
    float lastSize = -1.0f, lastBright = -1.0f;
};

//==============================================================================
/** Harmonic exciter (saturated high band added back) followed by an "air" high-shelf at 9 kHz. */
class ExciterAir
{
public:
    void prepare (double sr)
    {
        sampleRate = sr;
        for (int c = 0; c < 2; ++c)
        {
            hp1[c].set (sr, 3200.0); hp2[c].set (sr, 3200.0);
            hp1[c].reset(); hp2[c].reset();
            shelf[c].reset();
        }
        lastAir = 1000.0f;
        amount.reset (sr, 0.03);
        amount.setCurrentAndTargetValue (0.0f);
    }

    void setParams (float exciterAmount, float airDb) noexcept
    {
        amount.setTargetValue (exciterAmount);
        if (std::abs (airDb - lastAir) > 0.01f)
        {
            lastAir = airDb;
            for (auto& s : shelf)
            {
                const auto z1 = s.z1, z2 = s.z2;
                s.set (sampleRate, 9000.0, (double) airDb);
                s.z1 = z1; s.z2 = z2;
            }
        }
    }

    void process (float* l, float* r, int n) noexcept
    {
        float* ch[2] = { l, r };
        for (int i = 0; i < n; ++i)
        {
            const float a = amount.getNextValue();
            const float drive = 1.0f + a * 5.0f;
            for (int c = 0; c < 2; ++c)
            {
                const float x = ch[c][i];
                const float band = hp2[c].process (hp1[c].process (x));
                const float sat = std::tanh (band * drive) - band * 0.0f;
                ch[c][i] = shelf[c].process (x + sat * a * 0.55f);
            }
        }
    }

private:
    double sampleRate = 44100.0;
    OnePoleHP hp1[2], hp2[2];
    HighShelf shelf[2];
    float lastAir = 1000.0f;
    juce::SmoothedValue<float> amount;
};
} // namespace y2k
