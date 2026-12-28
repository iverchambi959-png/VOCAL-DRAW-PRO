#pragma once
#include "../PluginProcessor.h"

/** Draws the captured audio and edits the selection with the mouse. */
class WaveformEditor : public juce::Component
{
public:
    explicit WaveformEditor (VocalDrawProProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    int activeModule = vdp::Reverse;
    std::function<void()> onSelectionChanged;
private:
    juce::Rectangle<float> plot() const { return getLocalBounds().toFloat().withTrimmedLeft (70).withTrimmedTop (40).withTrimmedRight (12).withTrimmedBottom (6); }
    int length() const;
    void clampView();
    int toSample (float x) const;
    float toX (double sample) const;
    VocalDrawProProcessor& proc;
    int anchorSample = 0;
    double viewStart = 0.0, zoom = 1.0;
};
