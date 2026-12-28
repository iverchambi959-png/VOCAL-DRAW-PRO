#include "PhoneFilterProcessor.h"

namespace vdp
{
juce::AudioBuffer<float> PhoneFilterProcessor::render (const juce::AudioBuffer<float>& in,
    const ParamValues& p, const RenderContext& ctx) const
{
    const double sr = ctx.sampleRate;
    const int len = in.getNumSamples();
    const double lo = get (p, "ph_locut"), hi = juce::jmin ((double) get (p, "ph_hicut"), sr * 0.45);
    const float drive = 1.0f + 14.0f * get (p, "ph_drive"), dist = get (p, "ph_dist");
    const float noise = get (p, "ph_noise"), res = get (p, "ph_res");

    juce::AudioBuffer<float> out;
    out.makeCopyOf (in);
    for (int c = 0; c < out.getNumChannels(); ++c)
    {
        juce::IIRFilter f[5];
        f[0].setCoefficients (juce::IIRCoefficients::makeHighPass (sr, lo));
        f[1].setCoefficients (juce::IIRCoefficients::makeHighPass (sr, lo));
        f[2].setCoefficients (juce::IIRCoefficients::makeLowPass (sr, hi));
        f[3].setCoefficients (juce::IIRCoefficients::makeLowPass (sr, hi));
        f[4].setCoefficients (juce::IIRCoefficients::makePeakFilter (sr, 1800.0, 2.0,
                                  juce::Decibels::decibelsToGain (12.0f * res)));
        juce::Random random (99 + c);
        auto* d = out.getWritePointer (c);
        for (int i = 0; i < len; ++i)
        {
            float x = f[1].processSingleSampleRaw (f[0].processSingleSampleRaw (d[i]));
            x = f[4].processSingleSampleRaw (x);
            x = std::tanh (x * drive) / std::sqrt (drive);
            x = (1.0f - dist) * x + dist * juce::jlimit (-0.3f, 0.3f, x * 4.0f);
            x += (random.nextFloat() * 2.0f - 1.0f) * noise * 0.05f;
            d[i] = f[3].processSingleSampleRaw (f[2].processSingleSampleRaw (x));
        }
    }
    mixDryWet (out, in, get (p, "ph_mix"));
    return out;
}
}
