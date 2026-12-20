#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace y2k
{
namespace colours
{
    inline const juce::Colour chromeHi   { 0xfff6f9fc };
    inline const juce::Colour chromeMid  { 0xffc9d0db };
    inline const juce::Colour chromeLo   { 0xff808a9c };
    inline const juce::Colour chromeDark { 0xff373e4d };
    inline const juce::Colour ink        { 0xff141b2b };
    inline const juce::Colour electric   { 0xff1f5bff };
    inline const juce::Colour electricLo { 0xff0a2a9c };
    inline const juce::Colour cyan       { 0xff36f2ff };
    inline const juce::Colour orange     { 0xffff8c2e };
    inline const juce::Colour lcdDark    { 0xff02101f };
    inline const juce::Colour lcdMid     { 0xff0a2a52 };
}

inline juce::Font uiFont (float height, int style = juce::Font::bold)
{
    return juce::Font (juce::FontOptions (height, style));
}

inline void drawScrew (juce::Graphics& g, juce::Point<float> c, float r)
{
    using namespace colours;
    juce::ColourGradient grad (chromeHi, c.x - r * 0.4f, c.y - r * 0.5f, chromeLo.darker (0.4f), c.x + r * 0.6f, c.y + r * 0.7f, true);
    g.setGradientFill (grad);
    g.fillEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f);
    g.setColour (chromeDark.withAlpha (0.7f));
    g.drawEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f, 1.0f);
    g.drawLine (c.x - r * 0.6f, c.y + r * 0.35f, c.x + r * 0.6f, c.y - r * 0.35f, 1.4f);
}

//==============================================================================
class Y2KLookAndFeel : public juce::LookAndFeel_V4
{
public:
    Y2KLookAndFeel()
    {
        using namespace colours;
        setColour (juce::Slider::textBoxTextColourId,       ink);
        setColour (juce::Slider::textBoxOutlineColourId,    juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxHighlightColourId,  cyan.withAlpha (0.35f));
        setColour (juce::Label::textColourId,               ink);
        setColour (juce::ComboBox::textColourId,            cyan);
        setColour (juce::ComboBox::arrowColourId,           cyan);
        setColour (juce::PopupMenu::backgroundColourId,     lcdDark);
        setColour (juce::PopupMenu::textColourId,           cyan);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, electric);
        setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
        setColour (juce::TextButton::textColourOffId,       juce::Colours::white);
        setColour (juce::TextButton::textColourOnId,        juce::Colours::white);
        setColour (juce::ToggleButton::textColourId,        ink);
    }

    //==========================================================================
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float pos,
                           float startAngle, float endAngle, juce::Slider& slider) override
    {
        using namespace colours;
        auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (2.0f);
        const float d = juce::jmin (bounds.getWidth(), bounds.getHeight());
        const auto c = bounds.getCentre();
        const float r = d * 0.5f;

        // bipolar parameters (e.g. -100..+100) light the arc from the centre
        const bool bipolar = slider.getMinimum() < 0.0 && slider.getMaximum() > 0.0 && std::abs (slider.getMinimum() + slider.getMaximum()) < 1.0e-6 * (slider.getMaximum());
        const float zeroPos = bipolar ? 0.5f : 0.0f;
        const float angle = startAngle + pos * (endAngle - startAngle);
        const float angleZero = startAngle + zeroPos * (endAngle - startAngle);

        // --- luminous progress ring -------------------------------------------------------
        const float arcR = r - 2.5f;
        juce::Path track, value;
        track.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
        value.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, juce::jmin (angleZero, angle), juce::jmax (angleZero, angle), true);

        g.setColour (chromeDark.withAlpha (0.55f));
        g.strokePath (track, juce::PathStrokeType (4.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (juce::Colours::white.withAlpha (0.35f));
        g.strokePath (track, juce::PathStrokeType (1.0f), juce::AffineTransform::translation (0.0f, 1.2f));

        if (pos > 0.001f || bipolar)
        {
            g.setColour (cyan.withAlpha (0.16f));
            g.strokePath (value, juce::PathStrokeType (10.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour (electric.withAlpha (0.35f));
            g.strokePath (value, juce::PathStrokeType (7.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setGradientFill (juce::ColourGradient (electric, c.x - r, c.y + r, cyan, c.x + r, c.y - r, false));
            g.strokePath (value, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour (juce::Colours::white.withAlpha (0.8f));
            g.strokePath (value, juce::PathStrokeType (1.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // --- chrome body ------------------------------------------------------------------
        const float bodyR = r - 8.0f;
        g.setColour (juce::Colours::black.withAlpha (0.30f));
        g.fillEllipse (c.x - bodyR + 1.0f, c.y - bodyR + 3.0f, bodyR * 2.0f, bodyR * 2.0f);

        // bevel ring (light from the top-left)
        g.setGradientFill (juce::ColourGradient (chromeHi, c.x - bodyR * 0.8f, c.y - bodyR * 0.9f,
                                                 chromeDark, c.x + bodyR * 0.8f, c.y + bodyR * 0.9f, false));
        g.fillEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2.0f, bodyR * 2.0f);

        // face
        const float faceR = bodyR - 2.5f;
        juce::ColourGradient face (chromeHi, c.x - faceR * 0.35f, c.y - faceR * 0.55f, chromeLo, c.x + faceR * 0.5f, c.y + faceR * 0.7f, true);
        face.addColour (0.45, chromeMid);
        g.setGradientFill (face);
        g.fillEllipse (c.x - faceR, c.y - faceR, faceR * 2.0f, faceR * 2.0f);

        {
            juce::Graphics::ScopedSaveState ss (g);
            juce::Path clip;
            clip.addEllipse (c.x - faceR, c.y - faceR, faceR * 2.0f, faceR * 2.0f);
            g.reduceClipRegion (clip);

            // glossy top reflection
            g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.75f), c.x, c.y - faceR,
                                                     juce::Colours::white.withAlpha (0.0f), c.x, c.y + faceR * 0.1f, false));
            g.fillEllipse (c.x - faceR * 0.85f, c.y - faceR * 0.98f, faceR * 1.7f, faceR * 1.05f);

            // environment reflection (cyan/orange tint on the lower edge, typical Y2K chrome)
            g.setGradientFill (juce::ColourGradient (cyan.withAlpha (0.0f), c.x, c.y,
                                                     cyan.withAlpha (0.28f), c.x + faceR * 0.6f, c.y + faceR * 0.95f, false));
            g.fillEllipse (c.x - faceR * 0.3f, c.y + faceR * 0.15f, faceR * 1.3f, faceR * 0.95f);
            g.setColour (orange.withAlpha (0.16f));
            g.fillEllipse (c.x - faceR * 1.0f, c.y + faceR * 0.35f, faceR * 0.9f, faceR * 0.7f);
        }
        g.setColour (chromeDark.withAlpha (0.85f));
        g.drawEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2.0f, bodyR * 2.0f, 1.0f);

        // --- pointer (translucent orange with glow) --------------------------------------
        juce::Path p;
        const float len = faceR * 0.92f;
        p.addRoundedRectangle (-1.8f, -len, 3.6f, len * 0.5f, 1.6f);
        const auto tf = juce::AffineTransform::rotation (angle).translated (c.x, c.y);
        g.setColour (orange.withAlpha (0.28f));
        g.strokePath (p, juce::PathStrokeType (4.5f), tf);
        g.setColour (orange.withAlpha (0.92f));
        g.fillPath (p, tf);
        juce::Path shine;
        shine.addRectangle (-0.6f, -len + 1.5f, 1.2f, len * 0.5f - 3.0f);
        g.setColour (juce::Colours::white.withAlpha (0.6f));
        g.fillPath (shine, tf);
    }

    //==========================================================================
    void drawComboBox (juce::Graphics& g, int width, int height, bool isDown, int, int, int, int, juce::ComboBox& box) override
    {
        using namespace colours;
        auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height).reduced (0.5f);

        g.setColour (juce::Colours::white.withAlpha (0.6f));
        g.fillRoundedRectangle (r.translated (0.0f, 1.0f), 6.0f);
        g.setGradientFill (juce::ColourGradient::vertical (lcdDark, r.getY(), lcdMid, r.getBottom()));
        g.fillRoundedRectangle (r, 6.0f);
        g.setGradientFill (juce::ColourGradient::vertical (juce::Colours::white.withAlpha (0.18f), r.getY(),
                                                           juce::Colours::white.withAlpha (0.0f), r.getCentreY()));
        g.fillRoundedRectangle (r.reduced (1.5f, 1.0f).withHeight (r.getHeight() * 0.5f), 5.0f);
        g.setColour (isDown || box.hasKeyboardFocus (false) ? cyan : electric);
        g.drawRoundedRectangle (r, 6.0f, 1.4f);

        juce::Path arrow;
        const float ax = (float) width - 12.0f, ay = (float) height * 0.5f;
        arrow.addTriangle (ax - 4.0f, ay - 2.5f, ax + 4.0f, ay - 2.5f, ax, ay + 3.0f);
        g.setColour (box.findColour (juce::ComboBox::arrowColourId));
        g.fillPath (arrow);
    }

    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds (7, 1, box.getWidth() - 22, box.getHeight() - 2);
        label.setFont (getComboBoxFont (box));
    }

    juce::Font getComboBoxFont (juce::ComboBox&) override  { return uiFont (12.0f); }
    juce::Font getPopupMenuFont() override                 { return uiFont (13.0f); }
    juce::Font getLabelFont (juce::Label&) override        { return uiFont (10.5f); }
    juce::Font getTextButtonFont (juce::TextButton&, int) override { return uiFont (12.0f); }

    //==========================================================================
    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool highlighted, bool down) override
    {
        using namespace colours;
        auto r = b.getLocalBounds().toFloat().reduced (0.5f);
        const float corner = r.getHeight() * 0.5f;       // pill ("aqua" jelly button)

        auto top = electric.brighter (0.5f), bottom = electricLo;
        if (down)             std::swap (top, bottom);
        else if (highlighted) { top = top.brighter (0.2f); bottom = bottom.brighter (0.2f); }

        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillRoundedRectangle (r.translated (0.0f, 1.5f), corner);
        g.setGradientFill (juce::ColourGradient::vertical (top, r.getY(), bottom, r.getBottom()));
        g.fillRoundedRectangle (r, corner);
        g.setGradientFill (juce::ColourGradient::vertical (juce::Colours::white.withAlpha (0.65f), r.getY() + 1.0f,
                                                           juce::Colours::white.withAlpha (0.05f), r.getCentreY()));
        g.fillRoundedRectangle (r.reduced (r.getHeight() * 0.18f, 1.5f).withHeight (r.getHeight() * 0.48f), corner * 0.7f);
        g.setColour (electricLo.darker (0.5f));
        g.drawRoundedRectangle (r, corner, 1.2f);
    }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool) override
    {
        using namespace colours;
        auto r = b.getLocalBounds().toFloat().reduced (1.0f);
        const float corner = r.getHeight() * 0.5f;

        g.setGradientFill (juce::ColourGradient::vertical (chromeHi, r.getY(), chromeLo, r.getBottom()));
        g.fillRoundedRectangle (r, corner);
        g.setColour (chromeDark.withAlpha (highlighted ? 1.0f : 0.8f));
        g.drawRoundedRectangle (r, corner, 1.2f);

        const auto led = juce::Rectangle<float> (r.getX() + 8.0f, r.getCentreY() - 5.0f, 10.0f, 10.0f);
        if (b.getToggleState())
        {
            g.setColour (orange.withAlpha (0.35f));
            g.fillEllipse (led.expanded (4.0f));
            g.setGradientFill (juce::ColourGradient (juce::Colours::white, led.getX() + 3.0f, led.getY() + 2.0f, orange, led.getRight(), led.getBottom(), true));
        }
        else
            g.setColour (chromeDark.withAlpha (0.8f));
        g.fillEllipse (led);
        g.setColour (chromeDark);
        g.drawEllipse (led, 1.0f);

        g.setColour (ink);
        g.setFont (uiFont (11.0f));
        g.drawText (b.getButtonText(), r.withTrimmedLeft (24.0f), juce::Justification::centredLeft, false);
    }
};
} // namespace y2k
