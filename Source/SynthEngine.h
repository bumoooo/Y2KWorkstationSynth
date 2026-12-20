#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>

#include <array>
#include <cmath>

#include "Dsp.h"
#include "SynthParams.h"
#include "Wavetables.h"

namespace y2k
{
constexpr int kNumVoices   = 16;
constexpr int kMaxUnison   = 4;
constexpr int kControlSize = 16;   // samples per control block (LFOs, filter coefficients, oscillator increments)

/** Modulation values from the LFOs, already multiplied by their depth (bipolar). */
struct ModBus
{
    float pitch = 0.0f, cutoff = 0.0f, pos = 0.0f, fm = 0.0f, amp = 0.0f;
};

//==============================================================================
class Voice
{
public:
    void prepare (double sr, int maxBlock)
    {
        sampleRate = sr;
        for (auto* e : { &ampEnv, &fltEnv, &modEnv })
            e->setSampleRate (sr);

        const juce::dsp::ProcessSpec spec { sr, (juce::uint32) juce::jmax (1, maxBlock), 2 };
        lp.prepare (spec);  lp.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
        hp.prepare (spec);  hp.setType (juce::dsp::StateVariableTPTFilterType::highpass);
        kill();
    }

    void kill() noexcept
    {
        ampEnv.reset(); fltEnv.reset(); modEnv.reset();
        lp.reset(); hp.reset();
        gate = false; sustained = false; hasPending = false;
        note = -1; snapEnv = 0.0f;
        lastFlt = lastMod = 0.0f;
    }

    bool isActive()  const noexcept { return ampEnv.isActive() || hasPending; }
    bool isGateOn()  const noexcept { return gate; }
    int  getNote()   const noexcept { return note; }
    uint32_t getAge() const noexcept { return age; }
    bool isSustained() const noexcept { return sustained; }
    void setSustained (bool s) noexcept { sustained = s; }

    void setEnvelopes (const SynthParams& p)
    {
        ampEnv.setParameters ({ p.amp.a, p.amp.d, p.amp.s, p.amp.r });
        fltEnv.setParameters ({ p.flt.a, p.flt.d, p.flt.s, p.flt.r });
        modEnv.setParameters ({ p.mod.a, p.mod.d, p.mod.s, p.mod.r });
    }

    /** Start a note. If the voice is still sounding it is faded out over ~1.3 ms first (click-free voice stealing). */
    void trigger (int newNote, float vel, uint32_t newAge, bool retrigger, bool glideFromCurrent, const SynthParams& p) noexcept
    {
        if (retrigger && ampEnv.isActive() && ! hasPending)
        {
            pending = { newNote, vel, newAge, glideFromCurrent };
            hasPending = true;
            releaseAfterStart = false;
            fadeLeft = kFadeSamples;
            return;
        }
        startNow ({ newNote, vel, newAge, glideFromCurrent }, retrigger, p);
    }

    /** Legato pitch change (no envelope retrigger). */
    void changePitch (int newNote, float vel) noexcept
    {
        targetFreq = juce::MidiMessage::getMidiNoteInHertz (newNote);
        note = newNote; velocity = vel; sustained = false;
    }

    void noteOff() noexcept
    {
        if (hasPending) releaseAfterStart = true;   // released during the steal fade: release as soon as the note starts
        gate = false; sustained = false;
        ampEnv.noteOff(); fltEnv.noteOff(); modEnv.noteOff();
    }

    /** Adds this voice into L/R. n must be <= kControlSize. */
    void render (float* outL, float* outR, int n, const SynthParams& p, const ModBus& mb, float bendSemis) noexcept
    {
        if (! isActive())
            return;

        // glide (mono only)
        const double glideCoef = (p.mono && p.glide > 0.0005f) ? 1.0 - std::exp (-(double) n / ((double) p.glide * 0.3 * sampleRate)) : 1.0;
        freq += (targetFreq - freq) * glideCoef;
        const double f = freq * std::pow (2.0, ((double) mb.pitch * 2.0 + (double) bendSemis) / 12.0);

        // oscillator increments for this control block
        static const float offsets[4][4] = { { 0, 0, 0, 0 }, { -1, 1, 0, 0 }, { -1, 0, 1, 0 }, { -1.0f, -1.0f / 3.0f, 1.0f / 3.0f, 1.0f } };
        const int nU = juce::jlimit (1, kMaxUnison, p.uniVoices);
        const double ratioA = std::pow (2.0, (double) (p.a.coarse + p.a.fine * 0.01f) / 12.0);
        const double ratioB = std::pow (2.0, (double) (p.b.coarse + p.b.fine * 0.01f) / 12.0);

        double incA[kMaxUnison], incB[kMaxUnison];
        float gL[kMaxUnison], gR[kMaxUnison];
        double maxIncA = 0.0, maxIncB = 0.0;
        const float norm = 1.41421356f / std::sqrt ((float) nU);
        for (int u = 0; u < nU; ++u)
        {
            const float off = offsets[nU - 1][u];
            const double det = std::pow (2.0, (double) (off * p.uniDetune) / 1200.0);
            incA[u] = f * ratioA * det / sampleRate;
            incB[u] = f * ratioB * det / sampleRate;
            maxIncA = std::max (maxIncA, incA[u]);
            maxIncB = std::max (maxIncB, incB[u]);
            const float pan = juce::jlimit (-1.0f, 1.0f, off * p.uniSpread);
            const float ang = (pan + 1.0f) * 0.78539816f;   // equal-power pan
            gL[u] = std::cos (ang) * norm;
            gR[u] = std::sin (ang) * norm;
        }

        const auto& wt = Wavetables::get();
        const int levelA = Wavetables::levelFor (maxIncA);
        const int levelB = Wavetables::levelFor (maxIncB);
        const int tabA = juce::jlimit (0, kNumBanks - 1, p.a.table);
        const int tabB = juce::jlimit (0, kNumBanks - 1, p.b.table);

        const float posA = juce::jlimit (0.0f, 1.0f, p.a.pos + p.modPos * lastMod + mb.pos * 0.5f);
        const float posB = juce::jlimit (0.0f, 1.0f, p.b.pos + p.modPos * lastMod + mb.pos * 0.5f);
        const float fmIndex = juce::jmax (0.0f, p.fmAmt * (1.0f - p.fmEnv + p.fmEnv * lastMod) * (1.0f + mb.fm)) * 1.2f;

        // filters
        const float cutoffHz = p.lpCut * std::exp2 (p.fltEnvAmt * lastFlt * 5.0f + mb.cutoff * 3.0f);
        lp.setCutoffFrequency (juce::jlimit (20.0f, (float) (sampleRate * 0.45), cutoffHz));
        lp.setResonance (0.707f + p.lpRes * p.lpRes * 11.0f + p.lpRes * 1.5f);
        hp.setCutoffFrequency (juce::jlimit (20.0f, 4000.0f, p.hpCut));
        hp.setResonance (0.707f);

        const float velGain = 0.2f + 0.8f * velocity;
        const float tremolo = 1.0f + 0.5f * mb.amp;
        const float snapGain = p.snapAmt * (0.4f + 0.6f * velocity);
        const float snapCoef1 = 1.0f - std::exp ((float) (-kTwoPi * (600.0 * std::pow (2.0, (double) p.snapTone * 5.0)) / sampleRate));
        const float snapCoef2 = snapCoef1 * 0.25f;

        for (int i = 0; i < n; ++i)
        {
            // voice-steal fade / deferred start
            float fade = 1.0f;
            if (hasPending)
            {
                fade = (float) fadeLeft / (float) kFadeSamples;
                if (--fadeLeft <= 0)
                {
                    startNow (pending, true, p);
                    hasPending = false;
                    if (releaseAfterStart) { releaseAfterStart = false; noteOff(); }
                }
            }

            const float ampE = ampEnv.getNextSample();
            lastFlt = fltEnv.getNextSample();
            lastMod = modEnv.getNextSample();

            float sL = 0.0f, sR = 0.0f;
            for (int u = 0; u < nU; ++u)
            {
                const float b = wt.read (tabB, posB, levelB, phaseB[u]);
                double pa = phaseA[u] + (double) (fmIndex * b);
                pa -= std::floor (pa);
                const float a = wt.read (tabA, posA, levelA, pa);

                const float s = a * p.a.level + b * p.b.level;
                sL += s * gL[u];
                sR += s * gR[u];

                phaseA[u] += incA[u]; if (phaseA[u] >= 1.0) phaseA[u] -= 1.0;
                phaseB[u] += incB[u]; if (phaseB[u] >= 1.0) phaseB[u] -= 1.0;
            }

            sL = hp.processSample (0, lp.processSample (0, sL));
            sR = hp.processSample (1, lp.processSample (1, sR));

            const float g = ampE * velGain * tremolo * fade * kVoiceGain;
            float oL = sL * g, oR = sR * g;

            // Attack Snap: ultra-short band-passed noise burst + pitch-dropping micro click, bypassing the filters
            if (snapEnv > 1.0e-4f)
            {
                const float noise = rng.nextBipolar();
                snapLp1 += (noise - snapLp1) * snapCoef1;
                snapLp2 += (noise - snapLp2) * snapCoef2;
                const float band = (snapLp1 - snapLp2) * 2.5f;
                const float click = std::sin ((float) (kTwoPi * clickPhase));
                clickPhase += clickInc; clickPhase -= std::floor (clickPhase);
                clickInc *= 0.9992;
                const float s = (0.8f * band + 0.45f * click) * snapEnv * snapGain * 0.6f * fade;
                oL += s; oR += s;
                snapEnv *= snapDecay;
            }

            outL[i] += oL;
            outR[i] += oR;
        }
    }

private:
    static constexpr int   kFadeSamples = 64;
    static constexpr float kVoiceGain = 0.3f;

    struct Pending { int note = 0; float vel = 0; uint32_t age = 0; bool glide = false; };

    void startNow (const Pending& s, bool retrigger, const SynthParams& p) noexcept
    {
        const double target = juce::MidiMessage::getMidiNoteInHertz (s.note);
        if (! s.glide || freq <= 0.0 || ! p.mono)
            freq = target;
        targetFreq = target;
        note = s.note; velocity = s.vel; age = s.age;
        sustained = false; gate = true;

        if (! retrigger)
            return;

        const int nU = juce::jlimit (1, kMaxUnison, p.uniVoices);
        for (int u = 0; u < kMaxUnison; ++u)
        {
            // one voice: phase-aligned for a tight, punchy attack; several: scattered phases for thickness
            phaseA[u] = nU > 1 ? (double) rng.nextFloat() : 0.0;
            phaseB[u] = nU > 1 ? (double) rng.nextFloat() : 0.0;
        }

        lp.reset(); hp.reset();
        ampEnv.reset(); fltEnv.reset(); modEnv.reset();
        setEnvelopes (p);
        ampEnv.noteOn(); fltEnv.noteOn(); modEnv.noteOn();
        lastFlt = lastMod = 0.0f;

        // Snap setup
        snapEnv = p.snapAmt > 0.001f ? 1.0f : 0.0f;
        const double t = (double) juce::jlimit (5.0f, 30.0f, p.snapTime) * 0.001 * sampleRate;
        snapDecay = (float) std::exp (-5.52 / t);   // -48 dB over the snap time
        snapLp1 = snapLp2 = 0.0f;
        clickPhase = 0.0;
        clickInc = juce::jlimit (200.0, 2400.0, targetFreq * 4.0) / sampleRate;
    }

    double sampleRate = 44100.0;

    juce::ADSR ampEnv, fltEnv, modEnv;
    juce::dsp::StateVariableTPTFilter<float> lp, hp;
    FastRandom rng;

    double phaseA[kMaxUnison] {}, phaseB[kMaxUnison] {};
    double freq = 0.0, targetFreq = 0.0;
    float velocity = 0.0f, lastFlt = 0.0f, lastMod = 0.0f;
    int note = -1;
    bool gate = false, sustained = false;
    uint32_t age = 0;

    Pending pending;
    bool hasPending = false, releaseAfterStart = false;
    int fadeLeft = 0;

    float snapEnv = 0.0f, snapDecay = 0.99f, snapLp1 = 0.0f, snapLp2 = 0.0f;
    double clickPhase = 0.0, clickInc = 0.0;
};

//==============================================================================
/** 16 voices with voice stealing, Mono/Legato (+glide), sustain pedal, pitch bend and two global LFOs. */
class SynthEngine
{
public:
    void prepare (double sr, int maxBlock)
    {
        sampleRate = sr;
        for (auto& v : voices) v.prepare (sr, maxBlock);
        for (auto& l : lfos) l.reset();
        monoMode = false;
        allNotesOff (true);
    }

    /** Must be called before the MIDI of a block is handled, so notes always use the current mode. */
    void setMono (bool shouldBeMono)
    {
        if (shouldBeMono != monoMode)
        {
            monoMode = shouldBeMono;
            allNotesOff (false);
        }
    }

    void handleMidi (const juce::MidiMessage& m, const SynthParams& p)
    {
        if (m.isNoteOn())                                   noteOn (m.getNoteNumber(), m.getFloatVelocity(), p);
        else if (m.isNoteOff())                             noteOff (m.getNoteNumber());
        else if (m.isAllNotesOff() || m.isAllSoundOff())    allNotesOff (m.isAllSoundOff());
        else if (m.isPitchWheel())                          bend = (float) (m.getPitchWheelValue() - 8192) / 8192.0f * 2.0f;
        else if (m.isSustainPedalOn())                      sustainDown = true;
        else if (m.isSustainPedalOff())                     releaseSustain();
    }

    void render (float* outL, float* outR, int numSamples, const SynthParams& p, double bpm, double ppqStart)
    {
        for (auto& v : voices) v.setEnvelopes (p);

        int done = 0;
        while (done < numSamples)
        {
            const int c = std::min (kControlSize, numSamples - done);
            const double ppq = ppqStart >= 0.0 ? ppqStart + (double) done * bpm / (60.0 * sampleRate) : -1.0;

            ModBus mb;
            for (int i = 0; i < 2; ++i)
            {
                const float v = lfos[i].advance (c, p.lfo[i], sampleRate, bpm, ppq) * p.lfo[i].depth;
                switch (p.lfo[i].dest)
                {
                    case 1: mb.pitch  += v; break;
                    case 2: mb.cutoff += v; break;
                    case 3: mb.pos    += v; break;
                    case 4: mb.fm     += v; break;
                    case 5: mb.amp    += v; break;
                    default: break;
                }
            }
            lastMod = mb;

            for (auto& v : voices)
                v.render (outL + done, outR + done, c, p, mb, bend);
            done += c;
        }
    }

    int getActiveVoiceCount() const noexcept
    {
        int n = 0;
        for (auto& v : voices) n += v.isActive() ? 1 : 0;
        return n;
    }

    const ModBus& getLastMod() const noexcept { return lastMod; }

private:
    void noteOn (int note, float vel, const SynthParams& p)
    {
        ++ageCounter;

        if (monoMode)
        {
            auto& v = voices[0];
            removeFromStack (note);
            stack[(size_t) stackSize++] = note;

            if (v.isActive() && v.isGateOn())
                v.changePitch (note, vel);                                        // legato: glide, keep envelopes running
            else
                v.trigger (note, vel, ageCounter, true, v.isActive(), p);
            return;
        }

        Voice* target = nullptr;
        for (auto& v : voices)                                                    // same note again -> reuse its voice
            if (v.getNote() == note && v.isActive()) { target = &v; break; }

        if (target == nullptr)
            for (auto& v : voices)
                if (! v.isActive()) { target = &v; break; }

        if (target == nullptr)                                                    // voice stealing: released voices first, oldest first
        {
            for (auto& v : voices)
                if (! v.isGateOn() && (target == nullptr || v.getAge() < target->getAge())) target = &v;
            if (target == nullptr)
                for (auto& v : voices)
                    if (target == nullptr || v.getAge() < target->getAge()) target = &v;
        }

        target->trigger (note, vel, ageCounter, true, false, p);
    }

    void noteOff (int note)
    {
        if (monoMode)
        {
            const bool wasTop = stackSize > 0 && stack[(size_t) (stackSize - 1)] == note;
            removeFromStack (note);
            auto& v = voices[0];
            if (stackSize > 0)
            {
                if (wasTop && v.isActive())
                    v.changePitch (stack[(size_t) (stackSize - 1)], 0.8f);       // fall back to the previous held note
            }
            else if (sustainDown)  v.setSustained (true);
            else                   v.noteOff();
            return;
        }

        for (auto& v : voices)
            if (v.getNote() == note && v.isGateOn())
            {
                if (sustainDown) v.setSustained (true);
                else             v.noteOff();
            }
    }

    void releaseSustain()
    {
        sustainDown = false;
        for (auto& v : voices)
            if (v.isSustained()) v.noteOff();
    }

    void allNotesOff (bool immediate)
    {
        stackSize = 0;
        sustainDown = false;
        for (auto& v : voices)
        {
            if (immediate) v.kill();
            else if (v.isActive()) v.noteOff();
        }
    }

    void removeFromStack (int note)
    {
        int w = 0;
        for (int i = 0; i < stackSize; ++i)
            if (stack[(size_t) i] != note) stack[(size_t) w++] = stack[(size_t) i];
        stackSize = w;
    }

    std::array<Voice, kNumVoices> voices;
    Lfo lfos[2];
    ModBus lastMod;
    std::array<int, 256> stack {};
    int stackSize = 0;
    bool monoMode = false, sustainDown = false;
    float bend = 0.0f;   // semitones
    uint32_t ageCounter = 0;
    double sampleRate = 44100.0;
};
} // namespace y2k
