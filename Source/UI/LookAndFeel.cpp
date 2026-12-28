#include "LookAndFeel.h"

namespace vdp
{
juce::Font NeonLookAndFeel::font (float size, bool bold)
{
    return juce::Font (juce::FontOptions (size, bold ? juce::Font::bold : juce::Font::plain));
}

NeonLookAndFeel::NeonLookAndFeel()
{
    setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff12121e));
    setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff3b3b5c));
    setColour (juce::ComboBox::textColourId, juce::Colours::white);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff141422));
    setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff5b21b6));
    setColour (juce::Label::textColourId, juce::Colours::white);
    setColour (juce::AlertWindow::backgroundColourId, juce::Colour (0xff141422));
}

void drawPanel (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour accent, float corner)
{
    g.setGradientFill ({ juce::Colour (0xff1a1a2a), r.getX(), r.getY(), juce::Colour (0xff0a0a12), r.getX(), r.getBottom(), false });
    g.fillRoundedRectangle (r, corner);
    g.setColour (accent.withAlpha (0.18f));
    g.drawRoundedRectangle (r, corner, 4.0f);
    g.setColour (accent.withAlpha (0.65f));
    g.drawRoundedRectangle (r, corner, 1.3f);
}

void NeonLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                        float a0, float a1, juce::Slider& s)
{
    auto area = juce::Rectangle<int> (x, y, w, h).toFloat();
    const float r = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f - 5.0f;
    const auto c = area.getCentre();
    const float angle = a0 + pos * (a1 - a0);
    const auto colour = s.findColour (juce::Slider::rotarySliderFillColourId).withMultipliedAlpha (s.isEnabled() ? 1.0f : 0.3f);

    juce::Path track, value;
    track.addCentredArc (c.x, c.y, r, r, 0, a0, a1, true);
    value.addCentredArc (c.x, c.y, r, r, 0, a0, angle, true);
    g.setColour (juce::Colour (0xff24243a));
    g.strokePath (track, juce::PathStrokeType (5.0f));
    g.setColour (colour.withAlpha (0.25f));
    g.strokePath (value, juce::PathStrokeType (10.0f));
    g.setColour (colour);
    g.strokePath (value, juce::PathStrokeType (4.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float k = r - 7.0f;
    g.setGradientFill ({ juce::Colour (0xff3a3a48), c.x, c.y - k, juce::Colour (0xff08080c), c.x, c.y + k, false });
    g.fillEllipse (c.x - k, c.y - k, 2 * k, 2 * k);
    g.setColour (juce::Colours::black);
    g.drawEllipse (c.x - k, c.y - k, 2 * k, 2 * k, 1.5f);
    g.setColour (colour.brighter (0.4f));
    g.drawLine ({ c.getPointOnCircumference (k * 0.45f, angle), c.getPointOnCircumference (k * 0.88f, angle) }, 3.0f);
}

void NeonLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (3.0f);
    const auto accent = b.findColour (juce::TextButton::buttonOnColourId);
    const bool on = b.getToggleState();
    g.setColour (on ? accent.withAlpha (0.28f) : juce::Colour (down ? 0xff26263a : over ? 0xff1e1e30 : 0xff12121d));
    g.fillRoundedRectangle (r, 9.0f);
    if (on) { g.setColour (accent.withAlpha (0.3f)); g.drawRoundedRectangle (r, 9.0f, 5.0f); }
    g.setColour (on ? accent : accent.withAlpha (over ? 0.8f : 0.4f));
    g.drawRoundedRectangle (r, 9.0f, 1.5f);
}

void NeonLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    g.setFont (font (juce::jmin (19.0f, (float) b.getHeight() * 0.42f), true));
    g.setColour (juce::Colours::white.withAlpha (b.isEnabled() ? 1.0f : 0.35f));
    g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (6), juce::Justification::centred, 1);
}

void NeonLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool over, bool)
{
    const auto accent = b.findColour (juce::ToggleButton::tickColourId);
    const float d = juce::jmin (22.0f, (float) b.getHeight() - 4.0f);
    auto icon = juce::Rectangle<float> (3.0f, ((float) b.getHeight() - d) * 0.5f, d, d);
    const auto col = b.getToggleState() ? accent : juce::Colours::grey.withAlpha (over ? 0.9f : 0.6f);
    juce::Path p; // power symbol
    p.addCentredArc (icon.getCentreX(), icon.getCentreY(), d * 0.4f, d * 0.4f, 0, 0.6f, 5.68f, true);
    p.startNewSubPath (icon.getCentreX(), icon.getY());
    p.lineTo (icon.getCentreX(), icon.getCentreY());
    g.setColour (col);
    g.strokePath (p, juce::PathStrokeType (2.6f));
    g.setColour (juce::Colours::white);
    g.setFont (font (17.0f, true));
    g.drawText (b.getButtonText(), b.getLocalBounds().withTrimmedLeft ((int) d + 12), juce::Justification::centredLeft);
}
}
