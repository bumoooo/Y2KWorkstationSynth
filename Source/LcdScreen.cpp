#include "LcdScreen.h"
#include "Y2KLookAndFeel.h"
#include "Wavetables.h"

using namespace y2k;

//==============================================================================
LcdScreen::LcdScreen (Y2KProcessor& p) : processor (p)
{
    for (int i = 0; i < kFftSize; ++i)   // Hann window
        window[(size_t) i] = 0.5f - 0.5f * std::cos (2.0f * juce::MathConstants<float>::pi * (float) i / (float) (kFftSize - 1));
    samples.fill (0.0f);
    bands.fill (0.0f);
    scopeLine.fill (0.0f);
    setOpaque (false);
    startTimerHz (30);
}

void LcdScreen::timerCallback()
{
    updateAnalysis();
    presetName = processor.getCurrentPresetName();
    const int idx = processor.getCurrentFactoryIndex();
    tag = idx >= 0 ? "PRESET " + juce::String (idx + 1).paddedLeft ('0', 2) + "/" + juce::String (getNumFactoryPresets())
                   : juce::String ("USER PRESET");
    activeVoices = processor.getActiveVoiceCount();
    repaint();
}

//==============================================================================
// Analysis
//==============================================================================
void LcdScreen::updateAnalysis()
{
    processor.copyScope (samples.data(), kFftSize);

    // --- oscilloscope: rising zero-crossing trigger, auto-gain ------------------------------
    int start = 0;
    for (int i = 0; i < kFftSize - kScopePoints * 2 - 2; ++i)
        if (samples[(size_t) i] <= 0.0f && samples[(size_t) i + 1] > 0.0f) { start = i; break; }

    float peak = 0.001f;
    for (int i = 0; i < kScopePoints; ++i)
        peak = std::max (peak, std::abs (samples[(size_t) (start + i * 2)]));
    scopePeak = peak > scopePeak ? peak : scopePeak * 0.96f + peak * 0.04f;
    const float gain = 0.9f / std::max (scopePeak, 0.05f);
    for (int i = 0; i < kScopePoints; ++i)
        scopeLine[(size_t) i] = juce::jlimit (-1.0f, 1.0f, samples[(size_t) (start + i * 2)] * gain);

    // --- spectrum ----------------------------------------------------------------------------
    std::fill (fftData.begin(), fftData.end(), 0.0f);
    for (int i = 0; i < kFftSize; ++i)
        fftData[(size_t) i] = samples[(size_t) i] * window[(size_t) i];
    fft.performFrequencyOnlyForwardTransform (fftData.data());

    const double sr = processor.getCurrentSampleRate();
    const double fLo = 40.0, fHi = std::min (18000.0, sr * 0.45);
    for (int b = 0; b < kBands; ++b)
    {
        const double f0 = fLo * std::pow (fHi / fLo, (double) b / kBands);
        const double f1 = fLo * std::pow (fHi / fLo, (double) (b + 1) / kBands);
        const int k0 = juce::jlimit (1, kFftSize / 2 - 1, (int) std::floor (f0 / sr * kFftSize));
        const int k1 = juce::jlimit (k0, kFftSize / 2 - 1, (int) std::ceil (f1 / sr * kFftSize));
        float m = 0.0f;
        for (int k = k0; k <= k1; ++k) m = std::max (m, fftData[(size_t) k]);
        const float db = juce::Decibels::gainToDecibels (m / (float) (kFftSize / 4), -100.0f);
        const float v = juce::jlimit (0.0f, 1.0f, (db + 80.0f) / 70.0f);
        bands[(size_t) b] = v > bands[(size_t) b] ? v : bands[(size_t) b] * 0.86f + v * 0.14f;
    }
}

//==============================================================================
// Pixel text: render with a normal font into a tiny bitmap, hard-threshold it, and blow it up with
// nearest-neighbour scaling -> crisp "LCD pixel" lettering with no font files needed.
//==============================================================================
const juce::Image& LcdScreen::getPixelImage (const juce::String& text)
{
    auto it = pixelCache.find (text);
    if (it != pixelCache.end())
        return it->second;

    if (pixelCache.size() > 96)
        pixelCache.clear();

    const int fontPx = 9;
    juce::Font font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), (float) fontPx, juce::Font::bold));
    juce::GlyphArrangement ga;
    ga.addLineOfText (font, text, 0.0f, (float) fontPx);
    const int w = std::max (1, (int) std::ceil (ga.getBoundingBox (0, -1, true).getRight()) + 2);
    const int h = fontPx + 4;

    juce::Image img (juce::Image::ARGB, w, h, true);
    {
        juce::Graphics g (img);
        g.setColour (juce::Colours::white);
        g.setFont (font);
        g.drawText (text, 0, 0, w, h, juce::Justification::centredLeft, false);
    }
    {
        juce::Image::BitmapData bd (img, juce::Image::BitmapData::readWrite);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
                bd.setPixelColour (x, y, bd.getPixelColour (x, y).getAlpha() > 110 ? juce::Colours::white : juce::Colours::transparentBlack);
    }
    return pixelCache.emplace (text, img).first->second;
}

int LcdScreen::pixelTextWidth (const juce::String& text, int scale)
{
    return getPixelImage (text).getWidth() * scale;
}

void LcdScreen::drawPixelText (juce::Graphics& g, const juce::String& text, float x, float y, int scale, juce::Colour colour, bool glow)
{
    if (text.isEmpty()) return;
    const auto& img = getPixelImage (text);
    const int w = img.getWidth(), h = img.getHeight();
    g.setImageResamplingQuality (juce::Graphics::lowResamplingQuality);   // nearest neighbour

    if (glow)
    {
        g.setColour (colour.withAlpha (0.18f));
        for (int dx = -1; dx <= 1; ++dx)
            for (int dy = -1; dy <= 1; ++dy)
                if (dx != 0 || dy != 0)
                    g.drawImage (img, (int) x + dx * scale, (int) y + dy * scale, w * scale, h * scale, 0, 0, w, h, true);
    }
    g.setColour (colour);
    g.drawImage (img, (int) x, (int) y, w * scale, h * scale, 0, 0, w, h, true);
}

//==============================================================================
// Sections
//==============================================================================
void LcdScreen::drawWavetables (juce::Graphics& g, juce::Rectangle<float> area)
{
    using namespace colours;
    const auto& wt = Wavetables::get();
    const int N = 140;

    const struct { const char* table; const char* pos; const char* level; juce::Colour col; } osc[2] = {
        { id::aTable, id::aPos, id::aLevel, cyan }, { id::bTable, id::bPos, id::bLevel, orange } };

    auto plot = area.reduced (4.0f, 3.0f);
    g.setColour (cyan.withAlpha (0.12f));
    g.drawHorizontalLine ((int) plot.getCentreY(), plot.getX(), plot.getRight());

    for (int o = 0; o < 2; ++o)
    {
        const int bank = (int) param (osc[o].table);
        const float pos = param (osc[o].pos);
        const bool audible = param (osc[o].level) > 0.01f;

        juce::Path path;
        for (int i = 0; i < N; ++i)
        {
            const float v = wt.read (bank, pos, 0, (double) i / (double) N);
            const float x = plot.getX() + plot.getWidth() * (float) i / (float) (N - 1);
            const float y = plot.getCentreY() - juce::jlimit (-1.0f, 1.0f, v * 0.62f) * plot.getHeight() * 0.5f;
            if (i == 0) path.startNewSubPath (x, y); else path.lineTo (x, y);
        }
        const float a = audible ? 1.0f : 0.35f;
        g.setColour (osc[o].col.withAlpha (0.22f * a));
        g.strokePath (path, juce::PathStrokeType (3.2f));
        g.setColour (osc[o].col.withAlpha (a));
        g.strokePath (path, juce::PathStrokeType (1.2f));
    }
}

void LcdScreen::drawAnalyser (juce::Graphics& g, juce::Rectangle<float> area)
{
    using namespace colours;
    auto inner = area.reduced (4.0f, 3.0f);
    auto scopeArea = inner.removeFromTop (inner.getHeight() * 0.42f);
    inner.removeFromTop (2.0f);

    // oscilloscope
    g.setColour (cyan.withAlpha (0.10f));
    g.drawHorizontalLine ((int) scopeArea.getCentreY(), scopeArea.getX(), scopeArea.getRight());
    juce::Path sp;
    for (int i = 0; i < kScopePoints; ++i)
    {
        const float x = scopeArea.getX() + scopeArea.getWidth() * (float) i / (float) (kScopePoints - 1);
        const float y = scopeArea.getCentreY() - scopeLine[(size_t) i] * scopeArea.getHeight() * 0.5f;
        if (i == 0) sp.startNewSubPath (x, y); else sp.lineTo (x, y);
    }
    g.setColour (cyan.withAlpha (0.25f));
    g.strokePath (sp, juce::PathStrokeType (3.0f));
    g.setColour (cyan.brighter (0.4f));
    g.strokePath (sp, juce::PathStrokeType (1.1f));

    // spectrum bars (electric blue -> neon cyan, orange peak caps)
    const float bw = inner.getWidth() / (float) kBands;
    for (int b = 0; b < kBands; ++b)
    {
        const float h = bands[(size_t) b] * inner.getHeight();
        if (h < 0.5f) continue;
        auto bar = juce::Rectangle<float> (inner.getX() + (float) b * bw + 0.5f, inner.getBottom() - h, bw - 1.0f, h);
        g.setGradientFill (juce::ColourGradient (cyan, 0.0f, bar.getY(), electric.darker (0.2f), 0.0f, inner.getBottom(), false));
        g.fillRect (bar);
        g.setColour (orange.withAlpha (0.9f));
        g.fillRect (bar.getX(), bar.getY() - 1.0f, bar.getWidth(), 1.0f);
    }
}

void LcdScreen::drawEnvelopes (juce::Graphics& g, juce::Rectangle<float> area)
{
    using namespace colours;
    auto plot = area.reduced (5.0f, 4.0f);

    const struct { const char *a, *d, *s, *r; juce::Colour col; } env[3] = {
        { id::ampA, id::ampD, id::ampS, id::ampR, cyan },
        { id::fltA, id::fltD, id::fltS, id::fltR, orange },
        { id::modA, id::modD, id::modS, id::modR, electric.brighter (0.45f) } };

    for (int e = 2; e >= 0; --e)
    {
        const float A = std::sqrt (param (env[e].a)), D = std::sqrt (param (env[e].d)), R = std::sqrt (param (env[e].r));
        const float S = param (env[e].s);
        const float hold = 0.5f * (A + D + R) * 0.5f + 0.15f;
        const float total = A + D + hold + R;

        const float x0 = plot.getX(), W = plot.getWidth();
        const float yBase = plot.getBottom(), yTop = plot.getY();
        auto X = [&] (float t) { return x0 + W * t / total; };
        auto Y = [&] (float lvl) { return yBase - (yBase - yTop) * lvl; };

        juce::Path p;
        p.startNewSubPath (X (0.0f), Y (0.0f));
        p.lineTo (X (A), Y (1.0f));
        p.lineTo (X (A + D), Y (S));
        p.lineTo (X (A + D + hold), Y (S));
        p.lineTo (X (total), Y (0.0f));

        if (e == 0)
        {
            juce::Path fill (p);
            fill.lineTo (X (total), yBase);
            fill.lineTo (X (0.0f), yBase);
            fill.closeSubPath();
            g.setColour (env[e].col.withAlpha (0.10f));
            g.fillPath (fill);
        }
        g.setColour (env[e].col.withAlpha (0.25f));
        g.strokePath (p, juce::PathStrokeType (3.2f, juce::PathStrokeType::curved));
        g.setColour (env[e].col);
        g.strokePath (p, juce::PathStrokeType (1.2f, juce::PathStrokeType::curved));
    }
}

//==============================================================================
void LcdScreen::paint (juce::Graphics& g)
{
    using namespace colours;
    auto r = getLocalBounds().toFloat();

    // chrome bezel with bevel
    g.setGradientFill (juce::ColourGradient::vertical (chromeHi, r.getY(), chromeLo, r.getBottom()));
    g.fillRoundedRectangle (r, 12.0f);
    g.setColour (chromeDark);
    g.drawRoundedRectangle (r.reduced (0.5f), 12.0f, 1.2f);
    auto screen = r.reduced (6.0f);
    g.setColour (chromeDark);
    g.fillRoundedRectangle (screen.expanded (1.5f), 9.0f);

    // back-lit glass
    g.setGradientFill (juce::ColourGradient::vertical (lcdMid.darker (0.2f), screen.getY(), lcdDark, screen.getBottom()));
    g.fillRoundedRectangle (screen, 8.0f);
    g.setGradientFill (juce::ColourGradient (cyan.withAlpha (0.16f), screen.getCentreX(), screen.getCentreY(),
                                             cyan.withAlpha (0.0f), screen.getX(), screen.getY(), true));
    g.fillRoundedRectangle (screen, 8.0f);

    {
        juce::Graphics::ScopedSaveState ss (g);
        juce::Path clip; clip.addRoundedRectangle (screen, 8.0f);
        g.reduceClipRegion (clip);

        // header: preset name + status
        const auto name = presetName.toUpperCase();
        const int scale = pixelTextWidth (name, 3) < 350 ? 3 : 2;
        drawPixelText (g, name, screen.getX() + 10.0f, screen.getY() + 7.0f, scale, cyan.brighter (0.35f), true);
        const auto voiceText = "VOICES " + juce::String (activeVoices).paddedLeft ('0', 2) + "/" + juce::String (kNumVoices);
        drawPixelText (g, tag,       screen.getRight() - 10.0f - (float) pixelTextWidth (tag, 1),       screen.getY() + 8.0f,  1, orange);
        drawPixelText (g, voiceText, screen.getRight() - 10.0f - (float) pixelTextWidth (voiceText, 1), screen.getY() + 22.0f, 1, cyan.withAlpha (0.85f));

        // three instrument sections
        auto body = screen.withTrimmedTop (46.0f).reduced (8.0f, 0.0f).withTrimmedBottom (8.0f);
        const float gap = 6.0f;
        const float wA = body.getWidth() * 0.26f, wC = body.getWidth() * 0.26f;
        auto secA = body.removeFromLeft (wA);  body.removeFromLeft (gap);
        auto secC = body.removeFromRight (wC); body.removeFromRight (gap);
        auto secB = body;

        struct Sec { juce::Rectangle<float> rect; const char* title; };
        for (auto s : { Sec { secA, "WAVETABLE A/B" }, Sec { secB, "SCOPE / SPECTRUM" }, Sec { secC, "ENV  AMP/FLT/MOD" } })
        {
            g.setColour (juce::Colours::black.withAlpha (0.25f));
            g.fillRoundedRectangle (s.rect, 4.0f);
            g.setColour (electric.withAlpha (0.8f));
            g.drawRoundedRectangle (s.rect, 4.0f, 1.0f);
            drawPixelText (g, s.title, s.rect.getX() + 5.0f, s.rect.getY() + 2.0f, 1, cyan.withAlpha (0.7f));
        }

        drawWavetables (g, secA.withTrimmedTop (15.0f));
        drawAnalyser   (g, secB.withTrimmedTop (15.0f));
        drawEnvelopes  (g, secC.withTrimmedTop (15.0f));

        // scan-lines
        g.setColour (juce::Colours::black.withAlpha (0.20f));
        for (float y = screen.getY(); y < screen.getBottom(); y += 3.0f)
            g.drawHorizontalLine ((int) y, screen.getX(), screen.getRight());

        // vignette + glass reflection
        g.setGradientFill (juce::ColourGradient (juce::Colours::transparentBlack, screen.getCentreX(), screen.getCentreY(),
                                                 juce::Colours::black.withAlpha (0.35f), screen.getX(), screen.getY(), true));
        g.fillRect (screen);
        g.setGradientFill (juce::ColourGradient::vertical (juce::Colours::white.withAlpha (0.12f), screen.getY(),
                                                           juce::Colours::white.withAlpha (0.0f), screen.getY() + screen.getHeight() * 0.45f));
        g.fillRoundedRectangle (screen.withHeight (screen.getHeight() * 0.45f), 8.0f);
    }
}
