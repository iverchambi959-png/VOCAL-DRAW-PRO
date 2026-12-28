#include "ReverseProcessor.h"

namespace vdp
{
juce::AudioBuffer<float> ReverseProcessor::render (const juce::AudioBuffer<float>& in,
    const ParamValues& p, const RenderContext& ctx) const
{
    const double sr = ctx.sampleRate;
    const int len = in.getNumSamples(), chans = in.getNumChannels();
    juce::AudioBuffer<float> rev;
    rev.makeCopyOf (in);
    rev.reverse (0, len);

    if ((int) get (p, "rev_type") == 1)
    {
        // Reverse reverb: reverb the reversed voice, then flip back so it swells into each word.
        juce::Reverb reverb;
        reverb.setSampleRate (sr);
        juce::Reverb::Parameters rp;
        rp.roomSize = 0.4f + 0.59f * get (p, "rev_size");
        rp.wetLevel = 0.5f; rp.dryLevel = 0.0f; rp.damping = 0.4f; rp.width = 1.0f;
        reverb.setParameters (rp);
        if (chans > 1) reverb.processStereo (rev.getWritePointer (0), rev.getWritePointer (1), len);
        else           reverb.processMono (rev.getWritePointer (0), len);
        rev.reverse (0, len);
    }

    const int pre = juce::jmin (len, (int) (get (p, "rev_predelay") * 0.001 * sr));
    if (pre > 0)
    {
        juce::AudioBuffer<float> shifted (chans, len);
        shifted.clear();
        for (int c = 0; c < chans; ++c) shifted.copyFrom (c, pre, rev, c, 0, len - pre);
        rev.makeCopyOf (shifted);
    }

    const float smooth = get (p, "rev_smooth");
    if (smooth > 0.001f)
    {
        const float cutoff = juce::jmin ((float) sr * 0.45f, 18000.0f * std::pow (0.15f, smooth));
        for (int c = 0; c < chans; ++c)
        {
            juce::IIRFilter f;
            f.setCoefficients (juce::IIRCoefficients::makeLowPass (sr, cutoff));
            f.processSamples (rev.getWritePointer (c), len);
        }
    }

    const int attack  = juce::jmin (len / 2, (int) (get (p, "rev_attack") * 0.001 * sr));
    const int release = juce::jmin (len / 2, (int) (get (p, "rev_release") * 0.001 * sr));
    const int style = (int) get (p, "rev_style");
    auto shape = [style] (float x)
    {
        if (style == 0) return x * x * (3.0f - 2.0f * x); // smooth S curve
        if (style == 2) return std::sqrt (x);             // hard, fast edge
        return x;
    };
    for (int c = 0; c < chans; ++c)
    {
        auto* d = rev.getWritePointer (c);
        for (int i = 0; i < attack; ++i)  d[i] *= shape ((float) i / (float) attack);
        for (int i = 0; i < release; ++i) d[len - 1 - i] *= shape ((float) i / (float) release);
    }
    mixDryWet (rev, in, get (p, "rev_mix"));
    return rev;
}
}
