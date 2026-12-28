#include "PitchFormantProcessor.h"

namespace vdp
{
namespace
{
/** Phase vocoder with cepstral envelope: pitch and formants move independently. */
std::vector<float> shift (const float* input, int len, float pitch, float formant, double sr)
{
    constexpr int order = 11, N = 1 << order, hop = N / 4, H = N / 2;
    juce::dsp::FFT fft (order);
    std::vector<float> x ((size_t) (len + 2 * N), 0.0f), y (x.size(), 0.0f);
    std::copy (input, input + len, x.begin() + N);

    std::vector<float> win (N), buf (2 * N);
    for (int i = 0; i < N; ++i)
        win[(size_t) i] = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) i / N);

    std::vector<juce::dsp::Complex<float>> ca (N), cb (N);
    std::vector<float> mag (H + 1), env (H + 1), freq (H + 1), last (H + 1, 0), acc (H + 1, 0), next (H + 1, 0), src;
    std::vector<int> peaks;
    const int lifter = juce::jlimit (20, 120, (int) (sr / 750.0));
    const float twoPi = juce::MathConstants<float>::twoPi;
    const float expected = twoPi * hop / N;

    for (int start = 0; start + N <= (int) x.size(); start += hop)
    {
        std::fill (buf.begin(), buf.end(), 0.0f);
        for (int i = 0; i < N; ++i) buf[(size_t) i] = x[(size_t) (start + i)] * win[(size_t) i];
        fft.performRealOnlyForwardTransform (buf.data());

        for (int k = 0; k <= H; ++k)
        {
            const float re = buf[(size_t) (2 * k)], im = buf[(size_t) (2 * k + 1)];
            mag[(size_t) k] = std::sqrt (re * re + im * im);
            const float ph = std::atan2 (im, re);
            float d = ph - last[(size_t) k] - expected * (float) k;
            d -= twoPi * std::round (d / twoPi);
            last[(size_t) k] = ph;
            freq[(size_t) k] = (float) k + d / expected; // true frequency in bins
        }

        for (int k = 0; k < N; ++k)
            ca[(size_t) k] = { std::log (mag[(size_t) (k <= H ? k : N - k)] + 1.0e-6f), 0.0f };
        fft.perform (ca.data(), cb.data(), true);
        for (int k = lifter; k <= N - lifter; ++k) cb[(size_t) k] = { 0.0f, 0.0f };
        fft.perform (cb.data(), ca.data(), false);
        for (int k = 0; k <= H; ++k)
            env[(size_t) k] = std::exp (ca[(size_t) k].real());

        // Peak shifting with phase locking: each spectral peak moves with its whole
        // neighbourhood, so the window shape (and the clarity of the voice) survives.
        peaks.clear();
        for (int k = 2; k < H - 2; ++k)
            if (mag[(size_t) k] > mag[(size_t) k - 1] && mag[(size_t) k] >= mag[(size_t) k + 1]
                && mag[(size_t) k] > mag[(size_t) k - 2] && mag[(size_t) k] >= mag[(size_t) k + 2])
                peaks.push_back (k);
        src.assign (buf.begin(), buf.end());
        std::fill (buf.begin(), buf.end(), 0.0f);
        std::fill (next.begin(), next.end(), 0.0f);
        int lo = 0;
        for (size_t n = 0; n < peaks.size(); ++n)
        {
            const int pk = peaks[n];
            int hi = H;
            if (n + 1 < peaks.size())
            {
                hi = pk;
                for (int k = pk + 1; k < peaks[n + 1]; ++k)
                    if (mag[(size_t) k] < mag[(size_t) hi]) hi = k;
            }
            const float target = freq[(size_t) pk] * pitch;
            const int move = juce::roundToInt (target - freq[(size_t) pk]);
            float rot = acc[(size_t) pk] + expected * (target - freq[(size_t) pk]);
            rot -= twoPi * std::floor (rot / twoPi);
            const float envAt = readLinear (env.data(), H + 1, juce::jlimit (0.0f, (float) H, target / formant));
            const float gain = juce::jmin (8.0f, envAt / (env[(size_t) pk] + 1.0e-9f));
            const float c = std::cos (rot) * gain, sn = std::sin (rot) * gain;
            for (int k = lo; k <= hi; ++k)
            {
                next[(size_t) k] = rot;
                const int j = k + move;
                if (j < 0 || j > H) continue;
                const float re = src[(size_t) (2 * k)], im = src[(size_t) (2 * k + 1)];
                buf[(size_t) (2 * j)] += re * c - im * sn;
                buf[(size_t) (2 * j + 1)] += re * sn + im * c;
            }
            lo = hi + 1;
        }
        acc = next;
        fft.performRealOnlyInverseTransform (buf.data());
        for (int i = 0; i < N; ++i) y[(size_t) (start + i)] += buf[(size_t) i] * win[(size_t) i] / 1.5f;
    }
    return { y.begin() + N, y.begin() + N + len };
}
}

juce::AudioBuffer<float> PitchFormantProcessor::render (const juce::AudioBuffer<float>& in,
    const ParamValues& p, const RenderContext& ctx) const
{
    const int len = in.getNumSamples(), chans = in.getNumChannels();
    const float deep = get (p, "dm_deep"), blend = get (p, "dm_blend"), sat = get (p, "dm_sat");
    const float octave = (float) ((int) get (p, "dm_octave") - 2);
    const float pitch = std::pow (2.0f, get (p, "dm_pitch") / 12.0f + octave);
    const float formant = std::pow (2.0f, (get (p, "dm_formant") - 4.0f * deep) / 12.0f);

    juce::AudioBuffer<float> out (chans, len);
    for (int c = 0; c < chans; ++c)
    {
        auto v = shift (in.getReadPointer (c), len, pitch, formant, ctx.sampleRate);
        if (blend > 0.001f)
        {
            auto sub = shift (in.getReadPointer (c), len, pitch * 0.5f, formant, ctx.sampleRate);
            for (size_t i = 0; i < v.size(); ++i) v[i] = v[i] * (1.0f - 0.4f * blend) + sub[i] * blend;
        }
        juce::IIRFilter shelf;
        shelf.setCoefficients (juce::IIRCoefficients::makeLowShelf (ctx.sampleRate, 220.0, 0.7,
                                   juce::Decibels::decibelsToGain (7.0f * deep)));
        shelf.processSamples (v.data(), len);
        const float drive = 1.0f + 8.0f * sat;
        if (sat > 0.001f)
            for (auto& s : v) s = std::tanh (s * drive) / std::sqrt (drive);
        out.copyFrom (c, 0, v.data(), len);
    }
    mixDryWet (out, in, get (p, "dm_mix"));
    return out;
}
}
