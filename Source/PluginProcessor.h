#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_events/juce_events.h>

#include <array>
#include <atomic>

#include "Arpeggiator.h"
#include "Effects.h"
#include "Parameters.h"
#include "Presets.h"
#include "SynthEngine.h"

class Y2KProcessor : public juce::AudioProcessor
{
public:
    static constexpr int kScopeSize = 4096;   // power of two

    Y2KProcessor();
    ~Y2KProcessor() override = default;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    using juce::AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Y2KWorkstationSynth"; }
    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 10.0; }

    int getNumPrograms() override    { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==============================================================================
    // Presets (message thread)
    void loadFactoryPreset (int index);
    juce::String getCurrentPresetName() const;
    int getCurrentFactoryIndex() const;
    juce::ChangeBroadcaster presetBroadcaster;

    // Visualisation helpers (any thread)
    void copyScope (float* dest, int numSamples) const noexcept;   // newest numSamples of the final stereo-summed output
    int  getActiveVoiceCount() const noexcept { return engine.getActiveVoiceCount(); }
    double getCurrentSampleRate() const noexcept { return currentSampleRate; }

    y2k::SynthParams readParams() const;

    juce::AudioProcessorValueTreeState apvts;

private:
    void setCurrentPreset (const juce::String& name, int factoryIndex);
    void resetAllParametersToDefault();

    y2k::SynthEngine engine;
    y2k::Arpeggiator arp;
    y2k::Ensemble ensemble;
    y2k::PingPongDelay delay;
    y2k::BrightReverb reverb;
    y2k::ExciterAir exciter;

    juce::MidiBuffer arpMidi;
    double currentSampleRate = 44100.0;

    std::array<std::atomic<float>, kScopeSize> scope {};
    std::atomic<int> scopeWrite { 0 };

    mutable juce::CriticalSection presetLock;
    juce::String presetName { "Init" };
    int presetIndex = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Y2KProcessor)
};
