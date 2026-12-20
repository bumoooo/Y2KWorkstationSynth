#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace y2k
{
// Parameter IDs (the string equals the identifier name).
namespace id
{
#define Y2K_ID(name) inline constexpr const char* name = #name;
    // Oscillators
    Y2K_ID(aTable) Y2K_ID(aPos) Y2K_ID(aCoarse) Y2K_ID(aFine) Y2K_ID(aLevel)
    Y2K_ID(bTable) Y2K_ID(bPos) Y2K_ID(bCoarse) Y2K_ID(bFine) Y2K_ID(bLevel)
    // Cross FM + unison
    Y2K_ID(fmAmt) Y2K_ID(fmEnv) Y2K_ID(modPos)
    Y2K_ID(uniVoices) Y2K_ID(uniDetune) Y2K_ID(uniSpread)
    // Attack snap transient
    Y2K_ID(snapAmt) Y2K_ID(snapTime) Y2K_ID(snapTone)
    // Filters
    Y2K_ID(lpCut) Y2K_ID(lpRes) Y2K_ID(hpCut) Y2K_ID(fltEnvAmt)
    // Envelopes
    Y2K_ID(ampA) Y2K_ID(ampD) Y2K_ID(ampS) Y2K_ID(ampR)
    Y2K_ID(fltA) Y2K_ID(fltD) Y2K_ID(fltS) Y2K_ID(fltR)
    Y2K_ID(modA) Y2K_ID(modD) Y2K_ID(modS) Y2K_ID(modR)
    // LFOs
    Y2K_ID(lfo1Shape) Y2K_ID(lfo1Dest) Y2K_ID(lfo1Rate) Y2K_ID(lfo1Sync) Y2K_ID(lfo1Div) Y2K_ID(lfo1Depth)
    Y2K_ID(lfo2Shape) Y2K_ID(lfo2Dest) Y2K_ID(lfo2Rate) Y2K_ID(lfo2Sync) Y2K_ID(lfo2Div) Y2K_ID(lfo2Depth)
    // Arpeggiator
    Y2K_ID(arpOn) Y2K_ID(arpPattern) Y2K_ID(arpRate) Y2K_ID(arpOct) Y2K_ID(arpGate)
    // Voice
    Y2K_ID(mono) Y2K_ID(glide) Y2K_ID(master)
    // FX
    Y2K_ID(ensMix) Y2K_ID(ensDepth)
    Y2K_ID(dlySync) Y2K_ID(dlyTime) Y2K_ID(dlyDiv) Y2K_ID(dlyFb) Y2K_ID(dlyMix)
    Y2K_ID(revSize) Y2K_ID(revBright) Y2K_ID(revMix)
    Y2K_ID(excite) Y2K_ID(air)
#undef Y2K_ID
}

inline const juce::StringArray& tableNames()
{
    static const juce::StringArray n { "Analog", "Glass Bell", "Vox Formant", "Digi Organ", "Synth Strings", "FM Tines", "PWM Pulse", "Digital Pad" };
    return n;
}

inline const juce::StringArray& lfoShapeNames()  { static const juce::StringArray n { "Sine", "Triangle", "Saw", "Square", "S&H" }; return n; }
inline const juce::StringArray& lfoDestNames()   { static const juce::StringArray n { "Off", "Pitch", "Cutoff", "WT Pos", "FM Amt", "Amp" }; return n; }
inline const juce::StringArray& arpPatternNames(){ static const juce::StringArray n { "Up", "Down", "Up/Down", "Random" }; return n; }
inline const juce::StringArray& unisonNames()    { static const juce::StringArray n { "1", "2", "3", "4" }; return n; }
inline const juce::StringArray& octaveCountNames(){ static const juce::StringArray n { "1 Oct", "2 Oct", "3 Oct", "4 Oct" }; return n; }

// Note divisions shared by the LFOs, the arpeggiator and the delay.
inline const juce::StringArray& divisionNames()
{
    static const juce::StringArray n { "1 Bar", "1/2", "1/4", "1/4D", "1/8", "1/8D", "1/8T", "1/16", "1/16T", "1/32" };
    return n;
}
inline double divisionBeats (int index)
{
    static const double beats[] = { 4.0, 2.0, 1.0, 1.5, 0.5, 0.75, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125 };
    return beats[juce::jlimit (0, 9, index)];
}

namespace fmt
{
    inline juce::String hz (float v, int)
    {
        return v >= 1000.0f ? juce::String (v / 1000.0f, 2) + " kHz" : juce::String (juce::roundToInt (v)) + " Hz";
    }
    inline float hzFromText (const juce::String& t)
    {
        const auto v = t.getFloatValue();
        return t.containsIgnoreCase ("k") ? v * 1000.0f : v;
    }
    inline juce::String lfoHz (float v, int) { return juce::String (v, v < 10.0f ? 2 : 1) + " Hz"; }
    inline juce::String ms (float v, int)    { return juce::String (juce::roundToInt (v)) + " ms"; }
    inline juce::String sec (float v, int)
    {
        return v < 1.0f ? juce::String (juce::roundToInt (v * 1000.0f)) + " ms" : juce::String (v, 2) + " s";
    }
    inline float secFromText (const juce::String& t)
    {
        const auto v = t.getFloatValue();
        return t.containsIgnoreCase ("ms") ? v / 1000.0f : v;
    }
    inline juce::String pct (float v, int)       { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; }
    inline juce::String pctSigned (float v, int)
    {
        const int p = juce::roundToInt (v * 100.0f);
        return (p > 0 ? "+" : "") + juce::String (p) + " %";
    }
    inline float pctFromText (const juce::String& t) { return t.getFloatValue() / 100.0f; }
    inline juce::String cents (float v, int)
    {
        const int c = juce::roundToInt (v);
        return (c > 0 ? "+" : "") + juce::String (c) + " ct";
    }
    inline juce::String semis (float v, int)
    {
        const int c = juce::roundToInt (v);
        return (c > 0 ? "+" : "") + juce::String (c) + " st";
    }
    inline juce::String dB (float v, int)
    {
        return (v > 0.05f ? "+" : "") + juce::String (v, 1) + " dB";
    }
    inline juce::String pos (float v, int)       { return juce::String (v, 2); }
}

inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;
    static constexpr int ver = 1;

    auto F = [&layout] (const char* pid, const char* name, float lo, float hi, float def, float skew,
                        String (*toText) (float, int), float (*fromText) (const String&) = nullptr, float step = 0.001f)
    {
        AudioParameterFloatAttributes attr;
        if (toText != nullptr)   attr = attr.withStringFromValueFunction (toText);
        if (fromText != nullptr) attr = attr.withValueFromStringFunction (fromText);
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { pid, ver }, name,
                                                            NormalisableRange<float> (lo, hi, step, skew), def, attr));
    };
    auto C = [&layout] (const char* pid, const char* name, const StringArray& items, int def)
    {
        layout.add (std::make_unique<AudioParameterChoice> (ParameterID { pid, ver }, name, items, def));
    };
    auto B = [&layout] (const char* pid, const char* name, bool def)
    {
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { pid, ver }, name, def));
    };

    // --- Oscillator A / B ----------------------------------------------------------------
    C (id::aTable, "Osc A Table", tableNames(), 0);
    F (id::aPos,    "Osc A Position", 0.0f, 1.0f, 0.0f, 1.0f, fmt::pos, nullptr);
    F (id::aCoarse, "Osc A Coarse", -24.0f, 24.0f, 0.0f, 1.0f, fmt::semis, nullptr, 1.0f);
    F (id::aFine,   "Osc A Fine", -100.0f, 100.0f, 0.0f, 1.0f, fmt::cents, nullptr, 0.1f);
    F (id::aLevel,  "Osc A Level", 0.0f, 1.0f, 0.8f, 1.0f, fmt::pct, fmt::pctFromText);

    C (id::bTable, "Osc B Table", tableNames(), 1);
    F (id::bPos,    "Osc B Position", 0.0f, 1.0f, 0.3f, 1.0f, fmt::pos, nullptr);
    F (id::bCoarse, "Osc B Coarse", -24.0f, 24.0f, 0.0f, 1.0f, fmt::semis, nullptr, 1.0f);
    F (id::bFine,   "Osc B Fine", -100.0f, 100.0f, 0.0f, 1.0f, fmt::cents, nullptr, 0.1f);
    F (id::bLevel,  "Osc B Level", 0.0f, 1.0f, 0.0f, 1.0f, fmt::pct, fmt::pctFromText);

    // --- Cross FM, Unison ----------------------------------------------------------------
    F (id::fmAmt,  "FM B>A Amount", 0.0f, 1.0f, 0.0f, 0.6f, fmt::pct, fmt::pctFromText);
    F (id::fmEnv,  "FM Env Amount", 0.0f, 1.0f, 0.5f, 1.0f, fmt::pct, fmt::pctFromText);
    F (id::modPos, "Mod Env > WT Pos", -1.0f, 1.0f, 0.0f, 1.0f, fmt::pctSigned, fmt::pctFromText);
    C (id::uniVoices, "Unison Voices", unisonNames(), 1);
    F (id::uniDetune, "Unison Detune", 0.0f, 50.0f, 12.0f, 0.6f, fmt::cents, nullptr, 0.1f);
    F (id::uniSpread, "Unison Spread", 0.0f, 1.0f, 0.6f, 1.0f, fmt::pct, fmt::pctFromText);

    // --- Attack Snap ---------------------------------------------------------------------
    F (id::snapAmt,  "Snap Amount", 0.0f, 1.0f, 0.0f, 0.7f, fmt::pct, fmt::pctFromText);
    F (id::snapTime, "Snap Time", 5.0f, 30.0f, 12.0f, 1.0f, fmt::ms, nullptr, 0.1f);
    F (id::snapTone, "Snap Tone", 0.0f, 1.0f, 0.6f, 1.0f, fmt::pct, fmt::pctFromText);

    // --- Filters -------------------------------------------------------------------------
    F (id::lpCut,  "LP Cutoff", 20.0f, 20000.0f, 12000.0f, 0.3f, fmt::hz, fmt::hzFromText, 0.1f);
    F (id::lpRes,  "LP Resonance", 0.0f, 1.0f, 0.1f, 1.0f, fmt::pct, fmt::pctFromText);
    F (id::hpCut,  "HP Cutoff", 20.0f, 2000.0f, 20.0f, 0.4f, fmt::hz, fmt::hzFromText, 0.1f);
    F (id::fltEnvAmt, "Filter Env Amount", -1.0f, 1.0f, 0.0f, 1.0f, fmt::pctSigned, fmt::pctFromText);

    // --- Envelopes -----------------------------------------------------------------------
    auto env = [&] (const char* a, const char* d, const char* s, const char* r, const char* prefix,
                    float A, float D, float S, float R)
    {
        const String p (prefix);
        F (a, (p + " Attack").toRawUTF8(),  0.001f, 8.0f, A, 0.3f, fmt::sec, fmt::secFromText);
        F (d, (p + " Decay").toRawUTF8(),   0.001f, 8.0f, D, 0.3f, fmt::sec, fmt::secFromText);
        F (s, (p + " Sustain").toRawUTF8(), 0.0f,   1.0f, S, 1.0f, fmt::pct, fmt::pctFromText);
        F (r, (p + " Release").toRawUTF8(), 0.005f, 10.0f, R, 0.3f, fmt::sec, fmt::secFromText);
    };
    env (id::ampA, id::ampD, id::ampS, id::ampR, "Amp",    0.003f, 0.4f, 0.8f, 0.3f);
    env (id::fltA, id::fltD, id::fltS, id::fltR, "Filter", 0.003f, 0.4f, 0.5f, 0.4f);
    env (id::modA, id::modD, id::modS, id::modR, "Mod",    0.001f, 0.3f, 0.0f, 0.3f);

    // --- LFOs ----------------------------------------------------------------------------
    C (id::lfo1Shape, "LFO1 Shape", lfoShapeNames(), 0);
    C (id::lfo1Dest,  "LFO1 Dest",  lfoDestNames(), 0);
    F (id::lfo1Rate,  "LFO1 Rate", 0.05f, 20.0f, 5.0f, 0.4f, fmt::lfoHz, nullptr);
    B (id::lfo1Sync,  "LFO1 Sync", false);
    C (id::lfo1Div,   "LFO1 Division", divisionNames(), 2);
    F (id::lfo1Depth, "LFO1 Depth", 0.0f, 1.0f, 0.0f, 1.0f, fmt::pct, fmt::pctFromText);

    C (id::lfo2Shape, "LFO2 Shape", lfoShapeNames(), 1);
    C (id::lfo2Dest,  "LFO2 Dest",  lfoDestNames(), 0);
    F (id::lfo2Rate,  "LFO2 Rate", 0.05f, 20.0f, 0.5f, 0.4f, fmt::lfoHz, nullptr);
    B (id::lfo2Sync,  "LFO2 Sync", false);
    C (id::lfo2Div,   "LFO2 Division", divisionNames(), 0);
    F (id::lfo2Depth, "LFO2 Depth", 0.0f, 1.0f, 0.0f, 1.0f, fmt::pct, fmt::pctFromText);

    // --- Arpeggiator ---------------------------------------------------------------------
    B (id::arpOn,      "Arp On", false);
    C (id::arpPattern, "Arp Pattern", arpPatternNames(), 0);
    C (id::arpRate,    "Arp Rate", divisionNames(), 7);
    C (id::arpOct,     "Arp Octaves", octaveCountNames(), 1);
    F (id::arpGate,    "Arp Gate", 0.1f, 1.0f, 0.6f, 1.0f, fmt::pct, fmt::pctFromText);

    // --- Voice ---------------------------------------------------------------------------
    B (id::mono, "Mono / Legato", false);
    F (id::glide, "Glide", 0.0f, 2.0f, 0.0f, 0.4f, fmt::sec, fmt::secFromText);
    F (id::master, "Master", 0.0f, 1.0f, 0.7f, 1.0f, fmt::pct, fmt::pctFromText);

    // --- Master FX -----------------------------------------------------------------------
    F (id::ensMix,   "Ensemble Mix", 0.0f, 1.0f, 0.25f, 1.0f, fmt::pct, fmt::pctFromText);
    F (id::ensDepth, "Ensemble Depth", 0.0f, 1.0f, 0.5f, 1.0f, fmt::pct, fmt::pctFromText);
    B (id::dlySync,  "Delay Sync", true);
    F (id::dlyTime,  "Delay Time", 20.0f, 1000.0f, 375.0f, 0.5f, fmt::ms, nullptr, 1.0f);
    C (id::dlyDiv,   "Delay Division", divisionNames(), 5);
    F (id::dlyFb,    "Delay Feedback", 0.0f, 0.92f, 0.35f, 1.0f, fmt::pct, fmt::pctFromText);
    F (id::dlyMix,   "Delay Mix", 0.0f, 1.0f, 0.15f, 1.0f, fmt::pct, fmt::pctFromText);
    F (id::revSize,  "Reverb Size", 0.0f, 1.0f, 0.5f, 1.0f, fmt::pct, fmt::pctFromText);
    F (id::revBright, "Reverb Bright", 0.0f, 1.0f, 0.7f, 1.0f, fmt::pct, fmt::pctFromText);
    F (id::revMix,   "Reverb Mix", 0.0f, 1.0f, 0.2f, 1.0f, fmt::pct, fmt::pctFromText);
    F (id::excite,   "Exciter", 0.0f, 1.0f, 0.2f, 1.0f, fmt::pct, fmt::pctFromText);
    F (id::air,      "Air Shelf", -6.0f, 12.0f, 2.0f, 1.0f, fmt::dB, nullptr, 0.1f);

    return layout;
}
} // namespace y2k
