#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <climits>
#include <cmath>

namespace y2k
{
/**
    Tempo-synced arpeggiator that sits in front of the synth engine: it swallows the incoming note on/off messages,
    keeps the held notes and emits its own sample-accurate note on/off events.
    Patterns: 0 Up, 1 Down, 2 Up/Down, 3 Random.
*/
class Arpeggiator
{
public:
    struct Params
    {
        bool   on = false;
        int    pattern = 0;
        double beats = 0.25;     // step length in quarter notes
        int    octaves = 1;      // 1..4
        float  gate = 0.6f;      // fraction of the step the note is held
    };

    void prepare (double sr)
    {
        sampleRate = sr;
        reset();
    }

    void reset()
    {
        held.fill (false);
        vel.fill (0.0f);
        sounding = -1;
        stepCountdown = 0.0;
        gateCountdown = 0.0;
        stepIndex = -1;
        direction = 1;
        lastHeldCount = 0;
        wasOn = false;
    }

    void process (const juce::MidiBuffer& in, juce::MidiBuffer& out, int numSamples, double bpm, const Params& p)
    {
        out.clear();

        if (! p.on)
        {
            if (wasOn)
            {
                if (sounding >= 0) out.addEvent (juce::MidiMessage::noteOff (1, sounding), 0);
                reset();
            }
            out.addEvents (in, 0, numSamples, 0);
            return;
        }
        wasOn = true;

        stepSamples = std::max (1.0, sampleRate * 60.0 / std::max (20.0, bpm) * p.beats);

        int pos = 0;
        for (const auto meta : in)
        {
            const int t = juce::jlimit (0, numSamples, meta.samplePosition);
            run (pos, t, out, p);
            pos = t;

            const auto m = meta.getMessage();
            if (m.isNoteOn())
            {
                held[(size_t) m.getNoteNumber()] = true;
                vel[(size_t) m.getNoteNumber()] = m.getFloatVelocity();
                if (lastHeldCount == 0)           // first key of a new phrase: restart the pattern right now
                {
                    stepIndex = -1; direction = 1;
                    stepCountdown = 0.0;
                }
                lastHeldCount = countHeld();
            }
            else if (m.isNoteOff())
            {
                held[(size_t) m.getNoteNumber()] = false;
                lastHeldCount = countHeld();
                if (lastHeldCount == 0 && sounding >= 0)
                {
                    out.addEvent (juce::MidiMessage::noteOff (1, sounding), t);
                    sounding = -1;
                }
            }
            else if (m.isAllNotesOff() || m.isAllSoundOff())
            {
                held.fill (false);
                lastHeldCount = 0;
                if (sounding >= 0) { out.addEvent (juce::MidiMessage::noteOff (1, sounding), t); sounding = -1; }
            }
            else
                out.addEvent (m, t);              // pitch bend, CC, ... pass through
        }
        run (pos, numSamples, out, p);
    }

private:
    int countHeld() const
    {
        int n = 0;
        for (bool b : held) n += b ? 1 : 0;
        return n;
    }

    int buildSequence (int octaves)
    {
        int n = 0;
        for (int o = 0; o < octaves; ++o)
            for (int note = 0; note < 128; ++note)
                if (held[(size_t) note] && note + 12 * o <= 127 && n < (int) seq.size())
                    seq[(size_t) n++] = note + 12 * o;
        return n;
    }

    void run (int from, int to, juce::MidiBuffer& out, const Params& p)
    {
        int pos = from;
        while (pos < to)
        {
            const bool haveNotes = lastHeldCount > 0;
            const int untilGateOff = sounding >= 0 ? std::max (0, (int) std::ceil (gateCountdown)) : INT_MAX;
            const int untilStep    = haveNotes     ? std::max (0, (int) std::ceil (stepCountdown)) : INT_MAX;
            const int adv = std::min ({ to - pos, untilGateOff, untilStep });

            pos += adv;
            stepCountdown -= adv;
            gateCountdown -= adv;

            bool acted = false;

            if (sounding >= 0 && gateCountdown <= 0.0)
            {
                out.addEvent (juce::MidiMessage::noteOff (1, sounding), pos);
                sounding = -1;
                acted = true;
            }

            if (haveNotes && stepCountdown <= 0.0)
            {
                const int len = buildSequence (p.octaves);
                if (len > 0)
                {
                    stepIndex = nextIndex (stepIndex, len, p.pattern);
                    const int note = seq[(size_t) stepIndex];
                    if (sounding >= 0)
                        out.addEvent (juce::MidiMessage::noteOff (1, sounding), pos);
                    out.addEvent (juce::MidiMessage::noteOn (1, note, vel[(size_t) baseNote (note)]), pos);
                    sounding = note;
                    gateCountdown = stepSamples * (double) p.gate;
                    stepCountdown += stepSamples;
                    acted = true;
                }
                else
                    stepCountdown = stepSamples;
            }

            if (adv == 0 && ! acted)
                break;   // nothing to do; avoid spinning
        }
    }

    int baseNote (int note) const
    {
        // velocity of the key the (octave-shifted) note originates from
        for (int o = 3; o >= 0; --o)
        {
            const int n = note - 12 * o;
            if (n >= 0 && n < 128 && held[(size_t) n]) return n;
        }
        return note & 127;
    }

    int nextIndex (int current, int len, int pattern)
    {
        if (len <= 1) return 0;
        switch (pattern)
        {
            case 1:  return current <= 0 || current >= len ? len - 1 : current - 1;             // down
            case 2:                                                                             // up/down (no repeated end notes)
            {
                if (current < 0 || current >= len) { direction = 1; return 0; }
                int i = current + direction;
                if (i >= len)     { direction = -1; i = len - 2; }
                else if (i < 0)   { direction = 1;  i = 1; }
                return juce::jlimit (0, len - 1, i);
            }
            case 3:  return rng.nextInt (len);                                                  // random
            default: return (current + 1) % len;                                                // up
        }
    }

    double sampleRate = 44100.0, stepSamples = 11025.0;
    std::array<bool, 128> held {};
    std::array<float, 128> vel {};
    std::array<int, 512> seq {};
    int sounding = -1, stepIndex = -1, direction = 1, lastHeldCount = 0;
    double stepCountdown = 0.0, gateCountdown = 0.0;
    bool wasOn = false;
    juce::Random rng { 1234 };
};
} // namespace y2k
