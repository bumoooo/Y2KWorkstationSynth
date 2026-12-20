#include "PluginEditor.h"

using namespace y2k;

namespace
{
constexpr int kWidth  = 1200;
constexpr int kHeight = 810;

std::vector<juce::Rectangle<int>> splitCols (juce::Rectangle<int> a, int n)
{
    std::vector<juce::Rectangle<int>> v;
    const int w = a.getWidth() / n;
    for (int i = 0; i < n - 1; ++i)
        v.push_back (a.removeFromLeft (w));
    v.push_back (a);
    return v;
}

juce::Rectangle<int> contentOf (juce::Rectangle<int> panel)
{
    return panel.reduced (10, 0).withTrimmedTop (30).withTrimmedBottom (8);
}
}

//==============================================================================
// Control helpers
//==============================================================================
Y2KEditor::Knob::Knob (juce::Component& parent, juce::AudioProcessorValueTreeState& apvts, const char* paramId, const juce::String& title)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 14);
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f, juce::MathConstants<float>::pi * 2.8f, true);
    slider.setPopupDisplayEnabled (false, false, nullptr);
    slider.setScrollWheelEnabled (false);

    label.setText (title.toUpperCase(), juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setInterceptsMouseClicks (false, false);

    parent.addAndMakeVisible (slider);
    parent.addAndMakeVisible (label);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, paramId, slider);
}

void Y2KEditor::Knob::setBounds (juce::Rectangle<int> area)
{
    label.setBounds (area.removeFromTop (13));
    slider.setBounds (area);
}

Y2KEditor::Selector::Selector (juce::Component& parent, juce::AudioProcessorValueTreeState& apvts, const char* paramId, const juce::String& title)
{
    if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter (paramId)))
        box.addItemList (choice->choices, 1);

    label.setText (title.toUpperCase(), juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centredLeft);
    label.setInterceptsMouseClicks (false, false);

    parent.addAndMakeVisible (box);
    parent.addAndMakeVisible (label);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, paramId, box);
}

void Y2KEditor::Selector::setBounds (juce::Rectangle<int> area)
{
    label.setBounds (area.removeFromTop (12));
    box.setBounds (area.removeFromTop (24));
}

Y2KEditor::Toggle::Toggle (juce::Component& parent, juce::AudioProcessorValueTreeState& apvts, const char* paramId, const juce::String& title)
{
    button.setButtonText (title.toUpperCase());
    parent.addAndMakeVisible (button);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, paramId, button);
}

void Y2KEditor::addKnob (const char* pid, const juce::String& title)     { ctls[pid] = std::make_unique<Knob> (*this, processor.apvts, pid, title); }
void Y2KEditor::addSelector (const char* pid, const juce::String& title) { ctls[pid] = std::make_unique<Selector> (*this, processor.apvts, pid, title); }
void Y2KEditor::addToggle (const char* pid, const juce::String& title)   { ctls[pid] = std::make_unique<Toggle> (*this, processor.apvts, pid, title); }

void Y2KEditor::place (const char* pid, juce::Rectangle<int> area)
{
    if (auto it = ctls.find (pid); it != ctls.end())
        it->second->setBounds (area);
}

void Y2KEditor::placeKnobs (std::initializer_list<const char*> ids, juce::Rectangle<int> area)
{
    const auto cols = splitCols (area, (int) ids.size());
    size_t i = 0;
    for (auto* pid : ids)
        place (pid, cols[i++]);
}

//==============================================================================
Y2KEditor::Y2KEditor (Y2KProcessor& p)
    : AudioProcessorEditor (&p), processor (p), lcd (p)
{
    setLookAndFeel (&lookAndFeel);

    // Header
    addAndMakeVisible (lcd);
    for (int i = 0; i < getNumFactoryPresets(); ++i)
        presetBox.addItem (juce::String (i + 1).paddedLeft ('0', 2) + "  " + getFactoryPresets()[(size_t) i].name, i + 1);
    presetBox.setTextWhenNothingSelected ("User / restored state");
    presetBox.onChange = [this]
    {
        if (const int sel = presetBox.getSelectedId(); sel > 0)
            processor.loadFactoryPreset (sel - 1);
    };
    addAndMakeVisible (presetBox);
    prevButton.onClick = [this] { stepPreset (-1); };
    nextButton.onClick = [this] { stepPreset (+1); };
    addAndMakeVisible (prevButton);
    addAndMakeVisible (nextButton);

    // Oscillators
    addSelector (id::aTable, "Osc A wavetable");  addKnob (id::aPos, "Position");  addKnob (id::aCoarse, "Coarse");  addKnob (id::aFine, "Fine");  addKnob (id::aLevel, "Level");
    addSelector (id::bTable, "Osc B wavetable");  addKnob (id::bPos, "Position");  addKnob (id::bCoarse, "Coarse");  addKnob (id::bFine, "Fine");  addKnob (id::bLevel, "Level");

    // Cross FM + unison
    addKnob (id::fmAmt, "FM B>A");  addKnob (id::fmEnv, "FM Env");  addKnob (id::modPos, "Env>Pos");
    addKnob (id::uniVoices, "Voices");  addKnob (id::uniDetune, "Detune");  addKnob (id::uniSpread, "Spread");

    // Filter + envelopes
    addKnob (id::lpCut, "LP Cutoff");  addKnob (id::lpRes, "Resonance");  addKnob (id::hpCut, "HP Cutoff");  addKnob (id::fltEnvAmt, "Env Amt");
    for (auto ids : { std::array<const char*, 4> { id::ampA, id::ampD, id::ampS, id::ampR },
                      std::array<const char*, 4> { id::fltA, id::fltD, id::fltS, id::fltR },
                      std::array<const char*, 4> { id::modA, id::modD, id::modS, id::modR } })
    {
        addKnob (ids[0], "Attack");  addKnob (ids[1], "Decay");  addKnob (ids[2], "Sustain");  addKnob (ids[3], "Release");
    }

    // LFOs
    addSelector (id::lfo1Shape, "Shape");  addSelector (id::lfo1Dest, "Destination");  addSelector (id::lfo1Div, "Division");
    addKnob (id::lfo1Rate, "Rate");  addKnob (id::lfo1Depth, "Depth");  addToggle (id::lfo1Sync, "Tempo sync");
    addSelector (id::lfo2Shape, "Shape");  addSelector (id::lfo2Dest, "Destination");  addSelector (id::lfo2Div, "Division");
    addKnob (id::lfo2Rate, "Rate");  addKnob (id::lfo2Depth, "Depth");  addToggle (id::lfo2Sync, "Tempo sync");

    // Arp + snap
    addSelector (id::arpPattern, "Pattern");  addSelector (id::arpRate, "Rate");  addSelector (id::arpOct, "Octaves");
    addKnob (id::arpGate, "Gate");  addToggle (id::arpOn, "Arpeggiator on");
    addKnob (id::snapAmt, "Amount");  addKnob (id::snapTime, "Time");  addKnob (id::snapTone, "Tone");

    // FX + voice
    addKnob (id::ensMix, "Mix");  addKnob (id::ensDepth, "Depth");
    addToggle (id::dlySync, "Tempo sync");  addSelector (id::dlyDiv, "Division");
    addKnob (id::dlyTime, "Time");  addKnob (id::dlyFb, "Feedback");  addKnob (id::dlyMix, "Mix");
    addKnob (id::revSize, "Size");  addKnob (id::revBright, "Bright");  addKnob (id::revMix, "Mix");
    addKnob (id::excite, "Exciter");  addKnob (id::air, "Air shelf");
    addToggle (id::mono, "Mono");  addKnob (id::glide, "Glide");  addKnob (id::master, "Master");

    setSize (kWidth, kHeight);

    processor.presetBroadcaster.addChangeListener (this);
    syncPresetBox();
}

Y2KEditor::~Y2KEditor()
{
    processor.presetBroadcaster.removeChangeListener (this);
    setLookAndFeel (nullptr);
}

void Y2KEditor::syncPresetBox()
{
    const int idx = processor.getCurrentFactoryIndex();
    presetBox.setSelectedId (idx >= 0 ? idx + 1 : 0, juce::dontSendNotification);
}

void Y2KEditor::stepPreset (int delta)
{
    const int n = getNumFactoryPresets();
    const int cur = processor.getCurrentFactoryIndex();
    processor.loadFactoryPreset (cur < 0 ? (delta > 0 ? 0 : n - 1) : (cur + delta + n) % n);
}

//==============================================================================
// Painting
//==============================================================================
void Y2KEditor::drawPanel (juce::Graphics& g, juce::Rectangle<int> area, const juce::String& title) const
{
    using namespace colours;
    auto r = area.toFloat();

    g.setColour (juce::Colours::black.withAlpha (0.28f));
    g.fillRoundedRectangle (r.translated (0.0f, 2.5f), 12.0f);

    // liquid chrome plate
    juce::ColourGradient plate (chromeHi, r.getX(), r.getY(), chromeLo.brighter (0.15f), r.getX(), r.getBottom(), false);
    plate.addColour (0.35, chromeMid.brighter (0.1f));
    plate.addColour (0.55, chromeMid.darker (0.08f));
    g.setGradientFill (plate);
    g.fillRoundedRectangle (r, 12.0f);

    g.setGradientFill (juce::ColourGradient::vertical (juce::Colours::white.withAlpha (0.45f), r.getY(),
                                                       juce::Colours::white.withAlpha (0.0f), r.getY() + r.getHeight() * 0.45f));
    g.fillRoundedRectangle (r.reduced (2.0f, 2.0f).withHeight (r.getHeight() * 0.45f), 10.0f);

    g.setColour (juce::Colours::white.withAlpha (0.7f));
    g.drawRoundedRectangle (r.reduced (1.2f), 11.0f, 1.0f);
    g.setColour (chromeDark.withAlpha (0.9f));
    g.drawRoundedRectangle (r, 12.0f, 1.3f);

    // title capsule: electric blue gel with neon text
    auto strip = r.reduced (10.0f, 0.0f).withTrimmedTop (8.0f).withHeight (17.0f);
    g.setGradientFill (juce::ColourGradient::vertical (electric.brighter (0.45f), strip.getY(), electricLo, strip.getBottom()));
    g.fillRoundedRectangle (strip, 8.5f);
    g.setGradientFill (juce::ColourGradient::vertical (juce::Colours::white.withAlpha (0.5f), strip.getY(),
                                                       juce::Colours::white.withAlpha (0.0f), strip.getCentreY()));
    g.fillRoundedRectangle (strip.reduced (3.0f, 1.0f).withHeight (strip.getHeight() * 0.5f), 4.0f);
    g.setColour (electricLo.darker (0.6f));
    g.drawRoundedRectangle (strip, 8.5f, 1.0f);

    g.setColour (juce::Colours::white);
    g.setFont (uiFont (10.5f).withExtraKerningFactor (0.12f));
    g.drawText (title, strip.reduced (11.0f, 0.0f), juce::Justification::centredLeft, false);
    g.setColour (orange.withAlpha (0.85f));
    g.fillEllipse (strip.getRight() - 15.0f, strip.getCentreY() - 3.0f, 6.0f, 6.0f);
}

void Y2KEditor::paint (juce::Graphics& g)
{
    using namespace colours;
    auto bounds = getLocalBounds().toFloat();

    // brushed liquid-chrome body
    juce::ColourGradient body (chromeHi, 0.0f, 0.0f, chromeLo.brighter (0.2f), 0.0f, bounds.getBottom(), false);
    body.addColour (0.18, chromeMid);
    g.setGradientFill (body);
    g.fillAll();
    {
        juce::Random rng (7);
        g.setColour (juce::Colours::white.withAlpha (0.05f));
        for (int y = 0; y < getHeight(); y += 2) g.drawHorizontalLine (y, 0.0f, (float) getWidth());
        g.setColour (juce::Colours::black.withAlpha (0.03f));
        for (int i = 0; i < 400; ++i)
        {
            const int y = rng.nextInt (getHeight()), x = rng.nextInt (getWidth());
            g.drawHorizontalLine (y, (float) x, (float) (x + 20 + rng.nextInt (160)));
        }
    }

    // ----- header ---------------------------------------------------------------------------
    auto header = bounds.removeFromTop (150.0f);
    juce::ColourGradient hg (chromeHi.brighter (0.1f), 0.0f, 0.0f, chromeMid, 0.0f, header.getBottom(), false);
    hg.addColour (0.5, chromeHi);
    hg.addColour (0.52, chromeMid.brighter (0.05f));
    g.setGradientFill (hg);
    g.fillRect (header);

    // Y2K swoosh + translucent orbs
    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (header.toNearestInt());

        juce::Path swoosh;
        swoosh.startNewSubPath (-20.0f, 120.0f);
        swoosh.cubicTo (260.0f, 40.0f, 520.0f, 190.0f, 1240.0f, 70.0f);
        swoosh.lineTo (1240.0f, 96.0f);
        swoosh.cubicTo (560.0f, 220.0f, 280.0f, 80.0f, -20.0f, 150.0f);
        swoosh.closeSubPath();
        g.setGradientFill (juce::ColourGradient (electric.withAlpha (0.55f), 0.0f, 120.0f, cyan.withAlpha (0.25f), 1200.0f, 70.0f, false));
        g.fillPath (swoosh);

        auto orb = [&] (float cx, float cy, float rad, juce::Colour c)
        {
            g.setGradientFill (juce::ColourGradient (c.brighter (0.6f).withAlpha (0.9f), cx - rad * 0.35f, cy - rad * 0.4f,
                                                     c.withAlpha (0.35f), cx + rad * 0.6f, cy + rad * 0.7f, true));
            g.fillEllipse (cx - rad, cy - rad, rad * 2.0f, rad * 2.0f);
            g.setColour (juce::Colours::white.withAlpha (0.55f));
            g.fillEllipse (cx - rad * 0.55f, cy - rad * 0.85f, rad * 1.0f, rad * 0.5f);
        };
        orb (292.0f, 118.0f, 13.0f, orange);
        orb (1180.0f, 20.0f, 16.0f, orange);
        orb (1150.0f, 128.0f, 9.0f, cyan);
    }

    g.setColour (chromeDark);
    g.fillRect (header.getX(), header.getBottom() - 2.0f, header.getWidth(), 2.0f);
    g.setColour (cyan);
    g.fillRect (header.getX(), header.getBottom() - 4.0f, header.getWidth(), 1.5f);

    // logo
    {
        auto big = uiFont (62.0f, juce::Font::bold | juce::Font::italic);
        const auto logo = juce::Rectangle<float> (22.0f, 6.0f, 190.0f, 72.0f);
        g.setFont (big);
        g.setColour (electricLo.withAlpha (0.55f));
        g.drawText ("Y2K", logo.translated (3.0f, 4.0f), juce::Justification::centredLeft, false);
        g.setGradientFill (juce::ColourGradient::vertical (juce::Colours::white, logo.getY() + 8.0f, chromeLo.darker (0.3f), logo.getBottom() - 8.0f));
        g.drawText ("Y2K", logo, juce::Justification::centredLeft, false);
        g.setColour (electric.withAlpha (0.9f));
        g.setFont (big.withHeight (62.0f));
        // thin electric rim
        juce::Path rim;
        juce::GlyphArrangement ga;
        ga.addLineOfText (big, "Y2K", logo.getX(), logo.getCentreY() + 20.0f);
        ga.createPath (rim);
        g.strokePath (rim, juce::PathStrokeType (1.2f));

        g.setFont (uiFont (15.0f, juce::Font::bold | juce::Font::italic).withExtraKerningFactor (0.18f));
        g.setColour (electric);
        g.drawText ("WORKSTATION", juce::Rectangle<float> (26.0f, 80.0f, 230.0f, 20.0f), juce::Justification::centredLeft, false);
        g.setFont (uiFont (10.0f).withExtraKerningFactor (0.1f));
        g.setColour (ink.withAlpha (0.8f));
        g.drawText ("DIGITAL SYNTHESIZER  |  16 VOICES", juce::Rectangle<float> (28.0f, 100.0f, 250.0f, 14.0f), juce::Justification::centredLeft, false);
        g.setColour (chromeDark.withAlpha (0.8f));
        g.drawText ("WAVETABLE + CROSS-FM + SNAP", juce::Rectangle<float> (28.0f, 114.0f, 250.0f, 14.0f), juce::Justification::centredLeft, false);
    }

    g.setFont (uiFont (10.0f).withExtraKerningFactor (0.1f));
    g.setColour (ink.withAlpha (0.85f));
    g.drawText ("FACTORY PRESETS", juce::Rectangle<float> (1040.0f, 62.0f, 148.0f, 22.0f), juce::Justification::centredRight, false);

    // ----- panels ---------------------------------------------------------------------------
    for (const auto& p : panels)
        drawPanel (g, p.rect, p.title);

    g.setFont (uiFont (9.5f).withExtraKerningFactor (0.1f));
    g.setColour (electricLo);
    for (const auto& c : captions)
        g.drawText (c.text, c.rect, juce::Justification::centredLeft, false);

    for (auto c : { juce::Point<float> (9.0f, 9.0f), { (float) getWidth() - 9.0f, 9.0f },
                    { 9.0f, (float) getHeight() - 9.0f }, { (float) getWidth() - 9.0f, (float) getHeight() - 9.0f } })
        drawScrew (g, c, 4.2f);
}

//==============================================================================
// Layout
//==============================================================================
void Y2KEditor::resized()
{
    panels.clear();
    captions.clear();

    // header
    lcd.setBounds (306, 12, 588, 128);
    presetBox.setBounds (906, 22, 282, 28);
    prevButton.setBounds (906, 60, 58, 26);
    nextButton.setBounds (970, 60, 58, 26);

    auto addPanel = [this] (juce::Rectangle<int> r, const char* title) { panels.push_back ({ r, title }); return contentOf (r); };

    // ---- row 1: oscillators + FM / unison --------------------------------------------------
    {
        auto c = addPanel ({ 12, 158, 372, 176 }, "OSCILLATOR A");
        place (id::aTable, c.removeFromTop (38).withWidth (200));
        c.removeFromTop (6);
        placeKnobs ({ id::aPos, id::aCoarse, id::aFine, id::aLevel }, c);
    }
    {
        auto c = addPanel ({ 392, 158, 372, 176 }, "OSCILLATOR B");
        place (id::bTable, c.removeFromTop (38).withWidth (200));
        c.removeFromTop (6);
        placeKnobs ({ id::bPos, id::bCoarse, id::bFine, id::bLevel }, c);
    }
    {
        auto c = addPanel ({ 772, 158, 416, 176 }, "CROSS FM  |  UNISON");
        auto row = c.withTrimmedTop (22);
        const auto cols = splitCols (row, 6);
        captions.push_back ({ { cols[0].getX() + 2, c.getY() + 4, 190, 14 }, "FM CROSS-MOD  B > A" });
        captions.push_back ({ { cols[3].getX() + 2, c.getY() + 4, 190, 14 }, "STEREO UNISON" });
        place (id::fmAmt, cols[0]);    place (id::fmEnv, cols[1]);      place (id::modPos, cols[2]);
        place (id::uniVoices, cols[3]); place (id::uniDetune, cols[4]); place (id::uniSpread, cols[5]);
    }

    // ---- row 2: filter + envelopes ---------------------------------------------------------
    placeKnobs ({ id::lpCut, id::lpRes, id::hpCut, id::fltEnvAmt }, addPanel ({ 12, 342, 288, 140 }, "FILTER  LP + HP"));
    placeKnobs ({ id::ampA, id::ampD, id::ampS, id::ampR },        addPanel ({ 308, 342, 288, 140 }, "AMP ENVELOPE"));
    placeKnobs ({ id::fltA, id::fltD, id::fltS, id::fltR },        addPanel ({ 604, 342, 288, 140 }, "FILTER ENVELOPE"));
    placeKnobs ({ id::modA, id::modD, id::modS, id::modR },        addPanel ({ 900, 342, 288, 140 }, "MOD / FM ENVELOPE"));

    // ---- row 3: LFOs, arpeggiator, attack snap ---------------------------------------------
    auto lfoPanel = [&] (juce::Rectangle<int> r, const char* title, const char* shape, const char* dest, const char* div,
                         const char* rate, const char* depth, const char* sync)
    {
        auto c = addPanel (r, title);
        auto left = c.removeFromLeft (112);
        place (shape, left.removeFromTop (36));  left.removeFromTop (2);
        place (dest,  left.removeFromTop (36));  left.removeFromTop (2);
        place (div,   left.removeFromTop (36));
        c.removeFromLeft (8);
        placeKnobs ({ rate, depth }, c.removeFromTop (90));
        place (sync, c.removeFromTop (24).withTrimmedTop (2).withSizeKeepingCentre (130, 22));
    };
    lfoPanel ({ 12, 490, 300, 152 },  "LFO 1", id::lfo1Shape, id::lfo1Dest, id::lfo1Div, id::lfo1Rate, id::lfo1Depth, id::lfo1Sync);
    lfoPanel ({ 320, 490, 300, 152 }, "LFO 2", id::lfo2Shape, id::lfo2Dest, id::lfo2Div, id::lfo2Rate, id::lfo2Depth, id::lfo2Sync);
    {
        auto c = addPanel ({ 628, 490, 300, 152 }, "ARPEGGIATOR");
        auto left = c.removeFromLeft (112);
        place (id::arpPattern, left.removeFromTop (36));  left.removeFromTop (2);
        place (id::arpRate,    left.removeFromTop (36));  left.removeFromTop (2);
        place (id::arpOct,     left.removeFromTop (36));
        c.removeFromLeft (8);
        place (id::arpGate, c.removeFromTop (90).withWidth (84).withX (c.getX() + 42));
        place (id::arpOn, c.removeFromTop (24).withTrimmedTop (2).withSizeKeepingCentre (130, 22));
    }
    placeKnobs ({ id::snapAmt, id::snapTime, id::snapTone }, addPanel ({ 936, 490, 252, 152 }, "ATTACK SNAP"));

    // ---- row 4: master FX + voice ----------------------------------------------------------
    placeKnobs ({ id::ensMix, id::ensDepth }, addPanel ({ 12, 650, 168, 148 }, "ENSEMBLE"));
    {
        auto c = addPanel ({ 188, 650, 330, 148 }, "PING-PONG DELAY");
        auto left = c.removeFromLeft (96);
        place (id::dlySync, left.removeFromTop (24).withTrimmedTop (0).translated (0, 10));
        place (id::dlyDiv, left.withTrimmedTop (48).removeFromTop (36));
        placeKnobs ({ id::dlyTime, id::dlyFb, id::dlyMix }, c);
    }
    placeKnobs ({ id::revSize, id::revBright, id::revMix }, addPanel ({ 526, 650, 250, 148 }, "BRIGHT REVERB"));
    placeKnobs ({ id::excite, id::air }, addPanel ({ 784, 650, 168, 148 }, "EXCITER + AIR"));
    {
        auto c = addPanel ({ 960, 650, 228, 148 }, "MONO / LEGATO  |  MASTER");
        place (id::mono, c.removeFromLeft (76).withSizeKeepingCentre (72, 24).translated (0, 6));
        placeKnobs ({ id::glide, id::master }, c);
    }
}
