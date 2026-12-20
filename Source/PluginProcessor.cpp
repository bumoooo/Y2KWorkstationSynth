#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace y2k;

namespace
{
constexpr const char* kPresetNameAttr = "presetName";
constexpr const char* kFactoryIndexAttr = "factoryIndex";
}

//==============================================================================
Y2KProcessor::Y2KProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Y2KWorkstation", createParameterLayout())
{
    for (auto& s : scope) s.store (0.0f, std::memory_order_relaxed);
    Wavetables::get();          // build the wavetable banks now, not on the first note
    loadFactoryPreset (0);
}

bool Y2KProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void Y2KProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    engine.prepare (sampleRate, samplesPerBlock);
    arp.prepare (sampleRate);
    ensemble.prepare (sampleRate);
    delay.prepare (sampleRate);
    reverb.prepare (sampleRate);
    exciter.prepare (sampleRate);
}

//==============================================================================
SynthParams Y2KProcessor::readParams() const
{
    auto get = [this] (const char* pid) { return apvts.getRawParameterValue (pid)->load(); };

    SynthParams p;
    p.a.table = (int) get (id::aTable);   p.a.pos = get (id::aPos);   p.a.coarse = get (id::aCoarse);
    p.a.fine  = get (id::aFine);          p.a.level = get (id::aLevel);
    p.b.table = (int) get (id::bTable);   p.b.pos = get (id::bPos);   p.b.coarse = get (id::bCoarse);
    p.b.fine  = get (id::bFine);          p.b.level = get (id::bLevel);

    p.fmAmt = get (id::fmAmt);  p.fmEnv = get (id::fmEnv);  p.modPos = get (id::modPos);
    p.uniVoices = (int) get (id::uniVoices) + 1;
    p.uniDetune = get (id::uniDetune);  p.uniSpread = get (id::uniSpread);

    p.snapAmt = get (id::snapAmt);  p.snapTime = get (id::snapTime);  p.snapTone = get (id::snapTone);

    p.lpCut = get (id::lpCut);  p.lpRes = get (id::lpRes);  p.hpCut = get (id::hpCut);  p.fltEnvAmt = get (id::fltEnvAmt);

    p.amp = { get (id::ampA), get (id::ampD), get (id::ampS), get (id::ampR) };
    p.flt = { get (id::fltA), get (id::fltD), get (id::fltS), get (id::fltR) };
    p.mod = { get (id::modA), get (id::modD), get (id::modS), get (id::modR) };

    p.lfo[0] = { (int) get (id::lfo1Shape), (int) get (id::lfo1Dest), get (id::lfo1Rate), get (id::lfo1Sync) > 0.5f,
                 (float) divisionBeats ((int) get (id::lfo1Div)), get (id::lfo1Depth) };
    p.lfo[1] = { (int) get (id::lfo2Shape), (int) get (id::lfo2Dest), get (id::lfo2Rate), get (id::lfo2Sync) > 0.5f,
                 (float) divisionBeats ((int) get (id::lfo2Div)), get (id::lfo2Depth) };

    p.mono = get (id::mono) > 0.5f;
    p.glide = get (id::glide);
    return p;
}

void Y2KProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    buffer.clear();
    if (buffer.getNumChannels() < 2 || numSamples == 0)
        return;

    auto get = [this] (const char* pid) { return apvts.getRawParameterValue (pid)->load(); };
    const auto params = readParams();

    // Host tempo / position
    double bpm = 120.0, ppqBlock = -1.0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm())  bpm = juce::jlimit (20.0, 400.0, *b);
            if (pos->getIsPlaying())
                if (auto q = pos->getPpqPosition()) ppqBlock = *q;
        }

    // Arpeggiator (pass-through when switched off)
    Arpeggiator::Params ap;
    ap.on      = get (id::arpOn) > 0.5f;
    ap.pattern = (int) get (id::arpPattern);
    ap.beats   = divisionBeats ((int) get (id::arpRate));
    ap.octaves = (int) get (id::arpOct) + 1;
    ap.gate    = get (id::arpGate);
    arp.process (midi, arpMidi, numSamples, bpm, ap);

    float* left  = buffer.getWritePointer (0);
    float* right = buffer.getWritePointer (1);

    engine.setMono (params.mono);   // before any MIDI of this block is handled

    // Sample-accurate MIDI
    int pos = 0;
    auto renderTo = [&] (int end)
    {
        if (end > pos)
        {
            const double ppq = ppqBlock >= 0.0 ? ppqBlock + (double) pos * bpm / (60.0 * currentSampleRate) : -1.0;
            engine.render (left + pos, right + pos, end - pos, params, bpm, ppq);
            pos = end;
        }
    };
    for (const auto meta : arpMidi)
    {
        renderTo (juce::jlimit (0, numSamples, meta.samplePosition));
        engine.handleMidi (meta.getMessage(), params);
    }
    renderTo (numSamples);

    // Master level, then FX: Ensemble -> Ping-Pong Delay -> Reverb -> Exciter/Air
    const float level = get (id::master);
    juce::FloatVectorOperations::multiply (left, level, numSamples);
    juce::FloatVectorOperations::multiply (right, level, numSamples);

    ensemble.setParams (get (id::ensMix), get (id::ensDepth));
    ensemble.process (left, right, numSamples);

    const float delayMs = get (id::dlySync) > 0.5f ? (float) (divisionBeats ((int) get (id::dlyDiv)) * 60000.0 / bpm)
                                                    : get (id::dlyTime);
    delay.setParams (delayMs, get (id::dlyFb), get (id::dlyMix));
    delay.process (left, right, numSamples);

    reverb.setParams (get (id::revSize), get (id::revBright), get (id::revMix));
    reverb.process (left, right, numSamples);

    exciter.setParams (get (id::excite), get (id::air));
    exciter.process (left, right, numSamples);

    // Safety soft clip + feed the LCD visualisers
    int w = scopeWrite.load (std::memory_order_relaxed);
    for (int i = 0; i < numSamples; ++i)
    {
        left[i]  = std::tanh (left[i]);
        right[i] = std::tanh (right[i]);
        scope[(size_t) (w & (kScopeSize - 1))].store (0.5f * (left[i] + right[i]), std::memory_order_relaxed);
        ++w;
    }
    scopeWrite.store (w, std::memory_order_release);

    midi.clear();
}

void Y2KProcessor::copyScope (float* dest, int numSamples) const noexcept
{
    numSamples = juce::jmin (numSamples, kScopeSize);
    const int w = scopeWrite.load (std::memory_order_acquire);
    for (int i = 0; i < numSamples; ++i)
        dest[i] = scope[(size_t) ((w - numSamples + i) & (kScopeSize - 1))].load (std::memory_order_relaxed);
}

//==============================================================================
// Presets
//==============================================================================
void Y2KProcessor::resetAllParametersToDefault()
{
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            rp->setValueNotifyingHost (rp->getDefaultValue());
}

void Y2KProcessor::setCurrentPreset (const juce::String& name, int factoryIndex)
{
    {
        const juce::ScopedLock sl (presetLock);
        presetName = name;
        presetIndex = factoryIndex;
    }
    presetBroadcaster.sendChangeMessage();
}

juce::String Y2KProcessor::getCurrentPresetName() const
{
    const juce::ScopedLock sl (presetLock);
    return presetName;
}

int Y2KProcessor::getCurrentFactoryIndex() const
{
    const juce::ScopedLock sl (presetLock);
    return presetIndex;
}

void Y2KProcessor::loadFactoryPreset (int index)
{
    const auto& all = getFactoryPresets();
    if (! juce::isPositiveAndBelow (index, (int) all.size()))
        return;

    resetAllParametersToDefault();   // anything a preset does not mention returns to its default

    for (const auto& kv : all[(size_t) index].values)
        if (auto* p = apvts.getParameter (kv.first))
            p->setValueNotifyingHost (p->convertTo0to1 (kv.second));

    setCurrentPreset (all[(size_t) index].name, index);
}

//==============================================================================
void Y2KProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty (kPresetNameAttr, getCurrentPresetName(), nullptr);
    state.setProperty (kFactoryIndexAttr, getCurrentFactoryIndex(), nullptr);

    if (std::unique_ptr<juce::XmlElement> xml { state.createXml() })
        copyXmlToBinary (*xml, destData);
}

void Y2KProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return;

    apvts.replaceState (juce::ValueTree::fromXml (*xml));
    setCurrentPreset (xml->getStringAttribute (kPresetNameAttr, "Init"), xml->getIntAttribute (kFactoryIndexAttr, -1));
}

juce::AudioProcessorEditor* Y2KProcessor::createEditor()
{
    return new Y2KEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new Y2KProcessor();
}
