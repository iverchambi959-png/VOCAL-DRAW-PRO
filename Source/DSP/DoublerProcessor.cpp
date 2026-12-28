#include "DoublerProcessor.h"

namespace vdp
{
juce::AudioBuffer<float> DoublerProcessor::render (const juce::AudioBuffer<float>& in,
    const ParamValues& p, const RenderContext& ctx) const
{
    const double sr = ctx.sampleRate;
    const int len = in.getNumSamples(), chans = in.getNumChannels();
    const float detune = get (p, "dbl_detune"), width = get (p, "dbl_width"), human = get (p, "dbl_human");
    const float stereo = get (p, "dbl_stereo"), base = get (p, "dbl_delay"), mix = get (p, "dbl_mix");

    juce::AudioBuffer<float> out;
    out.makeCopyOf (in);
    out.applyGain (1.0f - 0.4f * mix);

    for (int voice = 0; voice < 2; ++voice)
    {
        const double rate = voice == 0 ? 0.61 : 0.83;
        // Delay modulation depth that gives the requested peak detune in cents.
        const double depth = (std::pow (2.0, detune / 1200.0) - 1.0) / (juce::MathConstants<double>::twoPi * rate) * sr;
        const double centre = base * (voice == 0 ? 1.0 : 1.35) * 0.001 * sr + depth;
        const float pan = (voice == 0 ? -1.0f : 1.0f) * stereo;
        juce::Random random (1234 + voice);
        double wander = 0, target = 0;
        const int step = juce::jmax (1, (int) (sr * 0.12));
        for (int i = 0; i < len; ++i)
        {
            if (i % step == 0) target = (random.nextDouble() * 2.0 - 1.0) * human * 0.004 * sr;
            wander += (target - wander) * (8.0 / sr);
            const double d = centre + depth * std::sin (juce::MathConstants<double>::twoPi * rate * i / sr + voice * 2.1) + wander;
            for (int c = 0; c < chans; ++c)
            {
                const float panGain = chans > 1 ? (c == 0 ? 1.0f - pan : 1.0f + pan) * 0.5f : 0.5f;
                out.addSample (c, i, readLinear (in.getReadPointer (c), len, i - d) * panGain * mix * 1.4f);
            }
        }
    }
    if (chans > 1) // width: scale the side signal that the doubling created
    {
        const float w = 1.0f + (width - 1.0f) * mix;
        for (int i = 0; i < len; ++i)
        {
            const float l = out.getSample (0, i), r = out.getSample (1, i);
            const float mid = 0.5f * (l + r), side = 0.5f * (l - r) * w;
            out.setSample (0, i, mid + side);
            out.setSample (1, i, mid - side);
        }
    }
    return out;
}
}
