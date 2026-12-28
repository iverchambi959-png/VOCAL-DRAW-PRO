#pragma once
#include <juce_audio_utils/juce_audio_utils.h>

namespace vdp
{
class NeonLookAndFeel : public juce::LookAndFeel_V4
{
public:
    NeonLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool, bool) override;
    static juce::Font font (float size, bool bold = false);
};
void drawPanel (juce::Graphics&, juce::Rectangle<float>, juce::Colour accent, float corner = 12.0f);
}
