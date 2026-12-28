#pragma once
#include "../Params.h"

namespace vdp
{
struct RenderContext { double sampleRate = 44100.0; double bpm = 120.0; };

/** One offline effect. render() receives only the selected fragment and returns a
    buffer with the same channel count and at least the same length (extra = tail). */
class EffectBase
{
public:
    virtual ~EffectBase() = default;
    virtual juce::AudioBuffer<float> render (const juce::AudioBuffer<float>& in,
                                             const ParamValues& p, const RenderContext& ctx) const = 0;
};

/** A committed edit: which effect, on which samples, with which settings. */
struct Edit
{
    int module = 0;
    int start = 0, end = 0;
    double bpm = 120.0;
    ParamValues params;
};

class EffectProcessor
{
public:
    static std::unique_ptr<EffectBase> create (int module);
    /** Applies one edit in place. Samples before edit.start are never touched. */
    static void apply (juce::AudioBuffer<float>& audio, const Edit&, double sampleRate);
    /** Source + every edit, in order. Modules flagged as bypassed are skipped. */
    static juce::AudioBuffer<float> renderAll (const juce::AudioBuffer<float>& source,
                                               const std::vector<Edit>&, double sampleRate,
                                               const std::array<bool, numModules>& enabled);
};

inline void mixDryWet (juce::AudioBuffer<float>& wet, const juce::AudioBuffer<float>& dry, float mix)
{
    for (int c = 0; c < wet.getNumChannels(); ++c)
    {
        wet.applyGain (c, 0, wet.getNumSamples(), mix);
        wet.addFrom (c, 0, dry, c, 0, juce::jmin (dry.getNumSamples(), wet.getNumSamples()), 1.0f - mix);
    }
}
inline float readLinear (const float* d, int n, double pos)
{
    if (pos < 0.0 || pos > n - 1) return 0.0f;
    const int i = (int) pos;
    const float f = (float) (pos - i);
    return d[i] + f * (d[juce::jmin (i + 1, n - 1)] - d[i]);
}
}
