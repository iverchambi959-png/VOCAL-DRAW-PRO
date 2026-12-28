#include "TapeStopProcessor.h"

namespace vdp
{
juce::AudioBuffer<float> TapeStopProcessor::render (const juce::AudioBuffer<float>& in,
    const ParamValues& p, const RenderContext&) const
{
    const int len = in.getNumSamples(), chans = in.getNumChannels();
    const int mode = (int) get (p, "tp_mode");
    const float amount = get (p, "tp_speed"), semis = get (p, "tp_pitch");
    const double k = std::pow (4.0, get (p, "tp_curve") * 2.0 - 1.0); // 0.25 .. 4
    const int dur = juce::jlimit (1, len, (int) (len * get (p, "tp_duration") * (mode == 2 ? 0.5f : 1.0f)));

    // x = 0 is normal speed, x = 1 is the slowest point.
    auto speedAt = [&] (double x)
    {
        return juce::jmax (0.0, 1.0 - amount * std::pow (x, k)) * std::pow (2.0, semis * x / 12.0);
    };

    juce::AudioBuffer<float> out;
    out.makeCopyOf (in);
    auto write = [&] (int i, double pos, double speed)
    {
        const float g = (float) juce::jlimit (0.0, 1.0, speed * 8.0); // silence a stopped reel
        for (int c = 0; c < chans; ++c)
            out.setSample (c, i, readLinear (in.getReadPointer (c), len, pos) * g);
    };
    if (mode == 0 || mode == 2) // stop at the end of the selection
    {
        double pos = len - dur;
        for (int i = 0; i < dur; ++i)
        {
            const double s = speedAt ((double) i / dur);
            write (len - dur + i, pos, s);
            pos += s;
        }
    }
    if (mode == 1 || mode == 2) // start: integrate backwards so it lands in sync
    {
        double pos = dur;
        for (int i = dur - 1; i >= 0; --i)
        {
            const double s = speedAt (1.0 - (double) i / dur);
            pos -= s;
            write (i, pos, s);
        }
    }
    mixDryWet (out, in, get (p, "tp_mix"));
    return out;
}
}
