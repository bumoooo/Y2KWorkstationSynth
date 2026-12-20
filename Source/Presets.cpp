#include "Presets.h"
#include "Parameters.h"

namespace y2k
{
// Tables: 0 Analog, 1 Glass Bell, 2 Vox Formant, 3 Digi Organ, 4 Synth Strings, 5 FM Tines, 6 PWM Pulse, 7 Digital Pad
// Divisions: 0 1Bar 1 1/2 2 1/4 3 1/4D 4 1/8 5 1/8D 6 1/8T 7 1/16 8 1/16T 9 1/32
// LFO dest: 0 Off 1 Pitch 2 Cutoff 3 WT Pos 4 FM 5 Amp    Shapes: 0 Sine 1 Tri 2 Saw 3 Square 4 S&H
using namespace id;

const std::vector<FactoryPreset>& getFactoryPresets()
{
    static const std::vector<FactoryPreset> presets = {

        { "Y2K Glass Lead", {
            { aTable, 1 }, { aPos, 0.35f }, { aLevel, 0.8f }, { bTable, 0 }, { bPos, 0.0f }, { bCoarse, 12 }, { bLevel, 0.22f },
            { fmAmt, 0.25f }, { fmEnv, 0.6f }, { uniVoices, 2 }, { uniDetune, 14 }, { uniSpread, 0.8f },
            { snapAmt, 0.35f }, { snapTime, 10 }, { snapTone, 0.8f },
            { lpCut, 9000 }, { lpRes, 0.2f }, { fltEnvAmt, 0.3f },
            { ampA, 0.004f }, { ampD, 0.3f }, { ampS, 0.75f }, { ampR, 0.35f },
            { fltA, 0.003f }, { fltD, 0.5f }, { fltS, 0.4f }, { fltR, 0.4f },
            { modA, 0.001f }, { modD, 0.4f }, { modS, 0.0f }, { modR, 0.3f },
            { lfo1Shape, 0 }, { lfo1Dest, 1 }, { lfo1Rate, 5.5f }, { lfo1Depth, 0.12f },
            { mono, 1 }, { glide, 0.06f },
            { dlyDiv, 5 }, { dlyFb, 0.4f }, { dlyMix, 0.25f }, { revSize, 0.5f }, { revBright, 0.85f }, { revMix, 0.22f }, { ensMix, 0.2f }, { excite, 0.3f }, { air, 3.0f } } },

        { "Neptunes Brass Synth", {
            { aTable, 0 }, { aPos, 0.0f }, { aLevel, 0.8f }, { bTable, 0 }, { bPos, 0.33f }, { bFine, 8 }, { bLevel, 0.55f },
            { uniVoices, 2 }, { uniDetune, 10 }, { uniSpread, 0.5f },
            { snapAmt, 0.3f }, { snapTime, 15 }, { snapTone, 0.5f },
            { lpCut, 1800 }, { lpRes, 0.25f }, { fltEnvAmt, 0.6f },
            { ampA, 0.06f }, { ampD, 0.25f }, { ampS, 0.75f }, { ampR, 0.22f },
            { fltA, 0.08f }, { fltD, 0.35f }, { fltS, 0.3f }, { fltR, 0.3f },
            { dlyDiv, 4 }, { dlyMix, 0.08f }, { revSize, 0.4f }, { revMix, 0.15f }, { ensMix, 0.2f }, { excite, 0.3f }, { air, 2.0f } } },

        { "2000s R&B EP", {
            { aTable, 5 }, { aPos, 0.35f }, { aLevel, 0.85f }, { bTable, 1 }, { bPos, 0.5f }, { bCoarse, 12 }, { bLevel, 0.12f },
            { fmAmt, 0.15f }, { fmEnv, 0.8f }, { uniVoices, 1 }, { uniDetune, 6 }, { uniSpread, 0.5f },
            { snapAmt, 0.45f }, { snapTime, 8 }, { snapTone, 0.7f },
            { lpCut, 7500 }, { lpRes, 0.1f }, { fltEnvAmt, 0.25f },
            { ampA, 0.002f }, { ampD, 1.4f }, { ampS, 0.25f }, { ampR, 0.6f },
            { modA, 0.001f }, { modD, 0.5f }, { modS, 0.0f },
            { ensMix, 0.5f }, { ensDepth, 0.6f }, { dlyDiv, 4 }, { dlyFb, 0.3f }, { dlyMix, 0.12f }, { revSize, 0.45f }, { revMix, 0.22f }, { air, 3.0f } } },

        { "Crystal Pad", {
            { aTable, 4 }, { aPos, 0.5f }, { aLevel, 0.7f }, { bTable, 1 }, { bPos, 0.5f }, { bCoarse, 12 }, { bLevel, 0.3f },
            { uniVoices, 3 }, { uniDetune, 18 }, { uniSpread, 1.0f },
            { lpCut, 5000 }, { lpRes, 0.15f },
            { ampA, 1.1f }, { ampD, 1.2f }, { ampS, 0.8f }, { ampR, 2.2f },
            { ensMix, 0.6f }, { ensDepth, 0.8f }, { dlyDiv, 3 }, { dlyFb, 0.45f }, { dlyMix, 0.25f },
            { revSize, 0.85f }, { revBright, 0.7f }, { revMix, 0.4f }, { air, 4.0f } } },

        { "Cyber Pluck", {
            { aTable, 0 }, { aPos, 0.0f }, { aLevel, 0.8f }, { bTable, 6 }, { bPos, 0.4f }, { bLevel, 0.4f },
            { fmAmt, 0.35f }, { fmEnv, 1.0f }, { uniVoices, 1 }, { uniDetune, 8 },
            { snapAmt, 0.5f }, { snapTime, 8 }, { snapTone, 0.9f },
            { lpCut, 1100 }, { lpRes, 0.45f }, { fltEnvAmt, 0.8f },
            { ampA, 0.001f }, { ampD, 0.22f }, { ampS, 0.0f }, { ampR, 0.2f },
            { fltA, 0.001f }, { fltD, 0.2f }, { fltS, 0.0f }, { fltR, 0.2f },
            { modA, 0.001f }, { modD, 0.15f }, { modS, 0.0f }, { modR, 0.15f },
            { dlyDiv, 7 }, { dlyFb, 0.4f }, { dlyMix, 0.25f }, { revSize, 0.35f }, { revMix, 0.2f }, { ensMix, 0.3f }, { excite, 0.35f } } },

        { "Sub 808 Glide", {
            { aTable, 5 }, { aPos, 0.0f }, { aCoarse, -12 }, { aLevel, 0.9f }, { bTable, 5 }, { bPos, 0.0f }, { bCoarse, -12 }, { bLevel, 0.0f },
            { uniVoices, 0 }, { snapAmt, 0.6f }, { snapTime, 20 }, { snapTone, 0.2f },
            { lpCut, 900 }, { lpRes, 0.1f },
            { ampA, 0.001f }, { ampD, 0.8f }, { ampS, 0.6f }, { ampR, 0.25f },
            { mono, 1 }, { glide, 0.15f },
            { ensMix, 0.0f }, { dlyMix, 0.0f }, { revMix, 0.08f }, { excite, 0.1f }, { air, 0.0f }, { master, 0.85f } } },

        { "Vox Choir Pad", {
            { aTable, 2 }, { aPos, 0.25f }, { aLevel, 0.8f }, { bTable, 2 }, { bPos, 0.6f }, { bFine, 9 }, { bLevel, 0.5f },
            { uniVoices, 3 }, { uniDetune, 16 }, { uniSpread, 0.9f },
            { lpCut, 6000 },
            { ampA, 0.7f }, { ampD, 0.8f }, { ampS, 0.85f }, { ampR, 1.6f },
            { lfo1Shape, 0 }, { lfo1Dest, 3 }, { lfo1Rate, 0.3f }, { lfo1Depth, 0.5f },
            { ensMix, 0.7f }, { ensDepth, 0.7f }, { dlyDiv, 3 }, { dlyMix, 0.2f }, { revSize, 0.8f }, { revMix, 0.4f }, { air, 3.0f } } },

        { "Digital Gospel Organ", {
            { aTable, 3 }, { aPos, 0.5f }, { aLevel, 0.8f }, { bTable, 3 }, { bPos, 0.9f }, { bCoarse, 12 }, { bLevel, 0.3f },
            { uniVoices, 1 }, { uniDetune, 5 }, { snapAmt, 0.25f }, { snapTime, 6 }, { snapTone, 0.7f },
            { lpCut, 9000 },
            { ampA, 0.005f }, { ampD, 0.1f }, { ampS, 0.95f }, { ampR, 0.12f },
            { lfo1Shape, 0 }, { lfo1Dest, 5 }, { lfo1Rate, 6.5f }, { lfo1Depth, 0.2f },
            { ensMix, 0.5f }, { dlyMix, 0.08f }, { revSize, 0.35f }, { revMix, 0.3f } } },

        { "Swag Strings", {
            { aTable, 4 }, { aPos, 0.6f }, { aLevel, 0.8f }, { bTable, 0 }, { bPos, 0.0f }, { bFine, 10 }, { bLevel, 0.35f },
            { uniVoices, 3 }, { uniDetune, 20 }, { uniSpread, 0.9f },
            { lpCut, 4000 }, { fltEnvAmt, 0.2f },
            { ampA, 0.4f }, { ampD, 0.8f }, { ampS, 0.8f }, { ampR, 1.0f },
            { ensMix, 0.7f }, { ensDepth, 0.7f }, { dlyMix, 0.15f }, { revSize, 0.55f }, { revMix, 0.3f }, { air, 3.0f } } },

        { "Bell Tower", {
            { aTable, 1 }, { aPos, 0.8f }, { aLevel, 0.8f }, { bTable, 5 }, { bPos, 0.7f }, { bCoarse, 12 }, { bLevel, 0.3f },
            { fmAmt, 0.4f }, { fmEnv, 0.5f }, { uniVoices, 1 }, { snapAmt, 0.4f }, { snapTime, 9 }, { snapTone, 0.8f },
            { lpCut, 14000 },
            { ampA, 0.002f }, { ampD, 2.5f }, { ampS, 0.0f }, { ampR, 2.5f },
            { modA, 0.001f }, { modD, 0.8f }, { modS, 0.0f },
            { dlyDiv, 2 }, { dlyFb, 0.5f }, { dlyMix, 0.3f }, { revSize, 0.7f }, { revMix, 0.35f }, { excite, 0.3f }, { air, 4.0f } } },

        { "Pluggnb Dream Lead", {
            { aTable, 5 }, { aPos, 0.5f }, { aLevel, 0.8f }, { bTable, 1 }, { bPos, 0.4f }, { bCoarse, 12 }, { bLevel, 0.2f },
            { uniVoices, 2 }, { uniDetune, 9 }, { uniSpread, 0.7f }, { snapAmt, 0.3f }, { snapTime, 10 },
            { lpCut, 8000 }, { lpRes, 0.15f },
            { ampA, 0.005f }, { ampD, 0.4f }, { ampS, 0.7f }, { ampR, 0.5f },
            { lfo1Dest, 1 }, { lfo1Rate, 5.0f }, { lfo1Depth, 0.1f }, { mono, 1 }, { glide, 0.08f },
            { dlyDiv, 5 }, { dlyFb, 0.5f }, { dlyMix, 0.3f }, { revSize, 0.5f }, { revMix, 0.3f }, { ensMix, 0.35f } } },

        { "Arp Neon", {
            { aTable, 0 }, { aPos, 0.15f }, { aLevel, 0.8f }, { bTable, 6 }, { bPos, 0.3f }, { bCoarse, -12 }, { bLevel, 0.4f },
            { uniVoices, 1 }, { snapAmt, 0.3f }, { snapTime, 8 },
            { lpCut, 3000 }, { lpRes, 0.3f }, { fltEnvAmt, 0.5f },
            { ampA, 0.001f }, { ampD, 0.2f }, { ampS, 0.3f }, { ampR, 0.2f },
            { fltD, 0.2f }, { fltS, 0.1f },
            { arpOn, 1 }, { arpPattern, 2 }, { arpRate, 7 }, { arpOct, 1 }, { arpGate, 0.5f },
            { dlyDiv, 5 }, { dlyFb, 0.4f }, { dlyMix, 0.35f }, { ensMix, 0.4f }, { revMix, 0.2f } } },

        { "Glass Harp Arp", {
            { aTable, 1 }, { aPos, 0.5f }, { aLevel, 0.8f }, { bTable, 5 }, { bPos, 0.3f }, { bCoarse, 12 }, { bLevel, 0.25f },
            { fmAmt, 0.2f }, { fmEnv, 0.8f }, { snapAmt, 0.35f }, { snapTime, 7 }, { snapTone, 0.9f },
            { lpCut, 10000 },
            { ampA, 0.001f }, { ampD, 0.5f }, { ampS, 0.0f }, { ampR, 0.8f },
            { modD, 0.3f }, { modS, 0.0f },
            { arpOn, 1 }, { arpPattern, 3 }, { arpRate, 7 }, { arpOct, 2 }, { arpGate, 0.35f },
            { dlyDiv, 5 }, { dlyFb, 0.45f }, { dlyMix, 0.3f }, { revSize, 0.7f }, { revMix, 0.35f }, { air, 4.0f } } },

        { "Transistor Bass", {
            { aTable, 6 }, { aPos, 0.2f }, { aCoarse, -12 }, { aLevel, 0.8f }, { bTable, 0 }, { bPos, 0.0f }, { bCoarse, -24 }, { bLevel, 0.6f },
            { uniVoices, 0 }, { snapAmt, 0.4f }, { snapTime, 12 }, { snapTone, 0.3f },
            { lpCut, 500 }, { lpRes, 0.35f }, { fltEnvAmt, 0.6f },
            { ampA, 0.001f }, { ampD, 0.3f }, { ampS, 0.5f }, { ampR, 0.15f },
            { fltD, 0.25f }, { fltS, 0.2f },
            { mono, 1 }, { glide, 0.03f }, { ensMix, 0.0f }, { dlyMix, 0.0f }, { revMix, 0.05f }, { excite, 0.15f } } },

        { "Hyper Saw Stack", {
            { aTable, 0 }, { aPos, 0.0f }, { aLevel, 0.7f }, { bTable, 0 }, { bPos, 0.0f }, { bFine, 14 }, { bLevel, 0.6f },
            { uniVoices, 3 }, { uniDetune, 30 }, { uniSpread, 1.0f },
            { lpCut, 8000 }, { ampA, 0.01f }, { ampD, 0.4f }, { ampS, 0.9f }, { ampR, 0.5f },
            { ensMix, 0.5f }, { dlyMix, 0.2f }, { revSize, 0.6f }, { revMix, 0.4f }, { excite, 0.35f }, { air, 3.0f } } },

        { "Frozen Digital Pad", {
            { aTable, 7 }, { aPos, 0.4f }, { aLevel, 0.8f }, { bTable, 4 }, { bPos, 0.5f }, { bCoarse, 12 }, { bLevel, 0.3f },
            { uniVoices, 3 }, { uniDetune, 22 }, { uniSpread, 1.0f },
            { lpCut, 7000 }, { lpRes, 0.15f },
            { ampA, 1.5f }, { ampD, 1.5f }, { ampS, 0.8f }, { ampR, 3.0f },
            { lfo1Shape, 1 }, { lfo1Dest, 3 }, { lfo1Rate, 0.15f }, { lfo1Depth, 0.7f },
            { lfo2Shape, 0 }, { lfo2Dest, 2 }, { lfo2Rate, 0.2f }, { lfo2Depth, 0.4f },
            { ensMix, 0.6f }, { ensDepth, 0.8f }, { dlyDiv, 2 }, { dlyFb, 0.5f }, { dlyMix, 0.25f },
            { revSize, 0.9f }, { revBright, 0.6f }, { revMix, 0.45f }, { air, 5.0f } } },

        { "Aqua Keys", {
            { aTable, 5 }, { aPos, 0.25f }, { aLevel, 0.8f }, { bTable, 0 }, { bPos, 0.0f }, { bCoarse, 12 }, { bFine, 5 }, { bLevel, 0.12f },
            { fmAmt, 0.1f }, { fmEnv, 0.9f }, { uniVoices, 1 }, { snapAmt, 0.5f }, { snapTime, 7 }, { snapTone, 0.75f },
            { lpCut, 9000 }, { fltEnvAmt, 0.2f },
            { ampA, 0.002f }, { ampD, 1.0f }, { ampS, 0.3f }, { ampR, 0.5f },
            { modD, 0.4f }, { modS, 0.0f },
            { lfo1Dest, 4 }, { lfo1Rate, 0.4f }, { lfo1Depth, 0.2f },
            { ensMix, 0.45f }, { dlyDiv, 4 }, { dlyMix, 0.12f }, { revSize, 0.5f }, { revMix, 0.25f } } },

        { "Chrome Whistle", {
            { aTable, 5 }, { aPos, 0.0f }, { aCoarse, 12 }, { aLevel, 0.8f }, { bTable, 2 }, { bPos, 0.1f }, { bCoarse, 12 }, { bLevel, 0.15f },
            { uniVoices, 1 }, { lpCut, 6500 },
            { ampA, 0.08f }, { ampD, 0.3f }, { ampS, 0.85f }, { ampR, 0.4f },
            { lfo1Dest, 1 }, { lfo1Rate, 5.5f }, { lfo1Depth, 0.18f },
            { mono, 1 }, { glide, 0.12f },
            { dlyDiv, 5 }, { dlyFb, 0.4f }, { dlyMix, 0.25f }, { revSize, 0.6f }, { revMix, 0.3f }, { ensMix, 0.2f } } },
    };
    return presets;
}
} // namespace y2k
