#include "StutterProcessor.h"

namespace vdp
{
juce::AudioBuffer<float> StutterProcessor::render (const juce::AudioBuffer<float>& in,
    const ParamValues& p, const RenderContext& ctx) const
{
    const double sr = ctx.sampleRate;
    const int len = in.getNumSamples(), chans = in.getNumChannels();
    static const double beats[] { 1.0, 0.5, 0.25, 0.125, 0.0625 };
    const int base = juce::jmax (32, (int) (beats[juce::jlimit (0, 4, (int) get (p, "stt_rate"))]
                                            * 60.0 / juce::jmax (20.0, ctx.bpm) * sr));
    const int region = juce::jmax (1, (int) (len * get (p, "stt_time")));
    const int begin = len - region;
    const int repeats = juce::jmax (1, juce::roundToInt (get (p, "stt_repeats")));
    const float build = get (p, "stt_build"), gate = get (p, "stt_gate");

    juce::AudioBuffer<float> out;
    out.makeCopyOf (in);
    int pos = 0, count = 0, source = begin;
    while (pos < region)
    {
        const float progress = (float) pos / (float) region;
        const int slice = juce::jmax (16, (int) (base * (1.0f - 0.75f * build * progress)));
        const int sounding = (int) (slice * gate);
        const int fade = juce::jmin ((int) (sr * 0.002), sounding / 4);
        const float level = 1.0f - build * 0.5f * (1.0f - progress); // crescendo
        for (int i = 0; i < slice && pos + i < region; ++i)
        {
            float g = 0.0f;
            if (i < sounding)
                g = fade > 0 ? juce::jmin (1.0f, (float) juce::jmin (i, sounding - 1 - i) / (float) fade) : 1.0f;
            for (int c = 0; c < chans; ++c)
                out.setSample (c, begin + pos + i, source + i < len ? in.getSample (c, source + i) * g * level : 0.0f);
        }
        pos += slice;
        if (++count >= repeats) // grab a new slice from the current position
        {
            count = 0;
            source = begin + pos;
        }
    }
    mixDryWet (out, in, get (p, "stt_mix"));
    return out;
}
}
