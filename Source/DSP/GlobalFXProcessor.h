#pragma once
#include "../Params.h"

namespace vdp
{
struct MasterSettings
{
    float in = 0, out = 0, mix = 1, eqLow = 0, eqMid = 0, eqHigh = 0, rvMix = 0.2f, rvSize = 0.5f,
          dlMix = 0.2f, dlTime = 300, dlFb = 0.3f, cpThr = -18, cpRatio = 3, ceiling = -0.3f;
    bool eqOn = false, rvOn = false, dlOn = false, cpOn = false, lmOn = false;
    static MasterSettings from (const ParamValues&);
};

/** Real-time master chain. No allocation inside process(). */
class GlobalFXProcessor
{
public:
    void prepare (double sampleRate, int maxBlock, int channels);
    void reset();
    void process (juce::AudioBuffer<float>&, const MasterSettings&);
private:
    void processChunk (juce::dsp::AudioBlock<float>, const MasterSettings&);
    double sr = 44100.0;
    int maxBlockSize = 512;
    juce::AudioBuffer<float> dry, delayLine;
    int writePos = 0;
    float limiterGain = 1.0f;
    juce::SmoothedValue<float> inGain, outGain, mixValue, delaySamples;
    using Filter = juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, juce::dsp::IIR::Coefficients<float>>;
    Filter low, mid, high;
    juce::dsp::Compressor<float> compressor;
    juce::Reverb reverb;
};
}
