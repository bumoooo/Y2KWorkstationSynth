#pragma once

namespace y2k
{
struct OscParams
{
    int   table = 0;
    float pos = 0.0f, coarse = 0.0f, fine = 0.0f, level = 1.0f;
};

struct EnvParams
{
    float a = 0.003f, d = 0.4f, s = 0.7f, r = 0.3f;
};

struct LfoParams
{
    int   shape = 0, dest = 0;
    float rateHz = 5.0f;
    bool  sync = false;
    float beats = 1.0f;
    float depth = 0.0f;
};

/** Snapshot of everything the synth engine needs, read once per audio block. */
struct SynthParams
{
    OscParams a, b;
    float fmAmt = 0.0f, fmEnv = 0.5f, modPos = 0.0f;
    int   uniVoices = 1;
    float uniDetune = 12.0f, uniSpread = 0.6f;
    float snapAmt = 0.0f, snapTime = 12.0f, snapTone = 0.6f;
    float lpCut = 12000.0f, lpRes = 0.1f, hpCut = 20.0f, fltEnvAmt = 0.0f;
    EnvParams amp, flt, mod;
    LfoParams lfo[2];
    bool  mono = false;
    float glide = 0.0f;
};
} // namespace y2k
