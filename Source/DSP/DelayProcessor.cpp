#include "DelayProcessor.h"

namespace vdp
{
juce::AudioBuffer<float> DelayProcessor::render (const juce::AudioBuffer<float>& in,
    const ParamValues& p, const RenderContext& ctx) const
{
    const double sr = ctx.sampleRate;
    static const double beats[] { 4.0, 2.0, 1.0, 0.75, 0.5, 1.0 / 3.0, 0.25 };
    const double seconds = get (p, "dly_sync") > 0.5f
        ? beats[juce::jlimit (0, 6, (int) get (p, "dly_div"))] * 60.0 / juce::jmax (20.0, ctx.bpm)
        : get (p, "dly_time") * 0.001;
    const int D = juce::jmax (1, (int) (seconds * sr));
    const float fb = get (p, "dly_fb"), sat = get (p, "dly_sat"), width = get (p, "dly_width"), mix = get (p, "dly_mix");
    const bool ping = get (p, "dly_ping") > 0.5f && in.getNumChannels() > 1;
    const int len = in.getNumSamples(), chans = in.getNumChannels();

    int tail = 0;
    if (get (p, "dly_tail") > 0.5f)
    {
        const double repeats = fb > 0.01f ? std::log (0.002) / std::log ((double) fb) : 1.0;
        tail = (int) juce::jmin (sr * 8.0, (repeats + 1.0) * D);
    }
    const int total = len + tail;

    juce::dsp::IIR::Filter<float> hp[2], lp[2], tone[2];
    const float nyq = (float) sr * 0.45f;
    const int filter = (int) get (p, "dly_filter");
    for (int c = 0; c < 2; ++c)
    {
        using C = juce::dsp::IIR::Coefficients<float>;
        hp[c].coefficients = C::makeHighPass (sr, juce::jmin (get (p, "dly_locut"), nyq));
        lp[c].coefficients = C::makeLowPass (sr, juce::jmin (get (p, "dly_hicut"), nyq));
        if (filter == 1) tone[c].coefficients = C::makeLowPass (sr, 2000.0f);
        if (filter == 2) tone[c].coefficients = C::makeBandPass (sr, 1200.0f, 0.9f);
        if (filter == 3) tone[c].coefficients = C::makeHighPass (sr, 1500.0f);
    }

    juce::AudioBuffer<float> line (2, D), wet (chans, total);
    line.clear(); wet.clear();
    const float drive = 1.0f + sat * 5.0f;
    int w = 0;
    for (int i = 0; i < total; ++i)
    {
        float dl[2] { line.getSample (0, w), line.getSample (1, w) };
        float x[2] { i < len ? in.getSample (0, i) : 0.0f, i < len ? in.getSample (chans - 1, i) : 0.0f };
        for (int c = 0; c < 2; ++c)
        {
            float feed = ping ? (c == 0 ? 0.5f * (x[0] + x[1]) : 0.0f) + fb * dl[1 - c]
                              : x[c] + fb * dl[c];
            feed = lp[c].processSample (hp[c].processSample (feed));
            if (filter != 0) feed = tone[c].processSample (feed);
            if (sat > 0.0f) feed = std::tanh (feed * drive) / drive;
            line.setSample (c, w, feed);
        }
        const float mid = 0.5f * (dl[0] + dl[1]), side = 0.5f * (dl[0] - dl[1]) * width;
        if (chans > 1) { wet.setSample (0, i, mid + side); wet.setSample (1, i, mid - side); }
        else wet.setSample (0, i, mid);
        if (++w >= D) w = 0;
    }
    wet.applyGain (mix);
    for (int c = 0; c < chans; ++c)
        wet.addFrom (c, 0, in, c, 0, len, 1.0f - 0.5f * mix);
    return wet;
}
}
