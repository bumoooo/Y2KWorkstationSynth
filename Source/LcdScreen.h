#pragma once

#include <juce_dsp/juce_dsp.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <map>

#include "PluginProcessor.h"

/**
    Back-lit virtual LCD: preset name in pixel type, wavetable shapes of Osc A/B, live oscilloscope + spectrum
    analyser of the output, and the three ADSR curves. Subtle scan-lines and a neon glow finish the look.
*/
class LcdScreen : public juce::Component, private juce::Timer
{
public:
    explicit LcdScreen (Y2KProcessor&);
    ~LcdScreen() override { stopTimer(); }

    void paint (juce::Graphics&) override;

private:
    void timerCallback() override;
    void updateAnalysis();

    void drawWavetables (juce::Graphics&, juce::Rectangle<float>);
    void drawAnalyser   (juce::Graphics&, juce::Rectangle<float>);
    void drawEnvelopes  (juce::Graphics&, juce::Rectangle<float>);
    void drawPixelText  (juce::Graphics&, const juce::String&, float x, float y, int scale, juce::Colour, bool glow = false);
    int  pixelTextWidth (const juce::String&, int scale);
    const juce::Image& getPixelImage (const juce::String&);
    float param (const char* id) const { return processor.apvts.getRawParameterValue (id)->load(); }

    Y2KProcessor& processor;

    static constexpr int kFftOrder = 11, kFftSize = 1 << kFftOrder, kBands = 44, kScopePoints = 360;
    juce::dsp::FFT fft { kFftOrder };
    std::array<float, kFftSize> window {};
    std::array<float, kFftSize> samples {};
    std::array<float, kFftSize * 2> fftData {};
    std::array<float, kBands> bands {};
    std::array<float, kScopePoints> scopeLine {};
    float scopePeak = 0.2f;

    std::map<juce::String, juce::Image> pixelCache;
    juce::String presetName, tag;
    int activeVoices = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LcdScreen)
};
