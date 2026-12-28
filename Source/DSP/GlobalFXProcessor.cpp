#include "GlobalFXProcessor.h"

namespace vdp
{
MasterSettings MasterSettings::from (const ParamValues& v)
{
    MasterSettings m;
    m.in = get (v, "m_in"); m.out = get (v, "m_out"); m.mix = get (v, "m_mix");
    m.eqOn = get (v, "m_eq_on") > 0.5f; m.eqLow = get (v, "m_eq_low"); m.eqMid = get (v, "m_eq_mid"); m.eqHigh = get (v, "m_eq_high");
    m.rvOn = get (v, "m_rv_on") > 0.5f; m.rvMix = get (v, "m_rv_mix"); m.rvSize = get (v, "m_rv_size");
    m.dlOn = get (v, "m_dl_on") > 0.5f; m.dlMix = get (v, "m_dl_mix"); m.dlTime = get (v, "m_dl_time"); m.dlFb = get (v, "m_dl_fb");
    m.cpOn = get (v, "m_cp_on") > 0.5f; m.cpThr = get (v, "m_cp_thr"); m.cpRatio = get (v, "m_cp_ratio");
    m.lmOn = get (v, "m_lm_on") > 0.5f; m.ceiling = get (v, "m_lm_ceil");
    return m;
}

void GlobalFXProcessor::prepare (double sampleRate, int maxBlock, int channels)
{
    sr = sampleRate;
    maxBlockSize = juce::jmax (16, maxBlock);
    const juce::dsp::ProcessSpec spec { sr, (juce::uint32) maxBlockSize, (juce::uint32) channels };
    using C = juce::dsp::IIR::Coefficients<float>;
    low.state  = C::makeLowShelf (sr, 150.0, 0.7f, 1.0f);
    mid.state  = C::makePeakFilter (sr, 1500.0, 0.8f, 1.0f);
    high.state = C::makeHighShelf (sr, 7000.0, 0.7f, 1.0f);
    low.prepare (spec); mid.prepare (spec); high.prepare (spec);
    compressor.prepare (spec);
    compressor.setAttack (8.0f);
    compressor.setRelease (120.0f);
    reverb.setSampleRate (sr);
    dry.setSize (channels, maxBlockSize);
    delayLine.setSize (channels, (int) (sr * 1.05) + 4);
    for (auto* s : { &inGain, &outGain, &mixValue }) s->reset (sr, 0.02);
    delaySamples.reset (sr, 0.15);
    inGain.setCurrentAndTargetValue (1.0f);
    outGain.setCurrentAndTargetValue (1.0f);
    mixValue.setCurrentAndTargetValue (1.0f);
    delaySamples.setCurrentAndTargetValue ((float) (0.3 * sr));
    reset();
}

void GlobalFXProcessor::reset()
{
    low.reset(); mid.reset(); high.reset(); compressor.reset(); reverb.reset();
    delayLine.clear();
    writePos = 0;
    limiterGain = 1.0f;
}

void GlobalFXProcessor::process (juce::AudioBuffer<float>& buffer, const MasterSettings& m)
{
    juce::dsp::AudioBlock<float> block (buffer);
    for (size_t pos = 0; pos < block.getNumSamples(); pos += (size_t) maxBlockSize)
        processChunk (block.getSubBlock (pos, juce::jmin ((size_t) maxBlockSize, block.getNumSamples() - pos)), m);
}

void GlobalFXProcessor::processChunk (juce::dsp::AudioBlock<float> block, const MasterSettings& m)
{
    const int n = (int) block.getNumSamples();
    const int chans = juce::jmin ((int) block.getNumChannels(), dry.getNumChannels());

    for (int c = 0; c < chans; ++c) dry.copyFrom (c, 0, block.getChannelPointer ((size_t) c), n);

    inGain.setTargetValue (juce::Decibels::decibelsToGain (m.in));
    for (int i = 0; i < n; ++i)
    {
        const float g = inGain.getNextValue();
        for (int c = 0; c < chans; ++c) block.getChannelPointer ((size_t) c)[i] *= g;
    }

    juce::dsp::ProcessContextReplacing<float> context (block);
    if (m.eqOn)
    {
        using A = juce::dsp::IIR::ArrayCoefficients<float>;
        *low.state  = A::makeLowShelf (sr, 150.0f, 0.7f, juce::Decibels::decibelsToGain (m.eqLow));
        *mid.state  = A::makePeakFilter (sr, 1500.0f, 0.8f, juce::Decibels::decibelsToGain (m.eqMid));
        *high.state = A::makeHighShelf (sr, 7000.0f, 0.7f, juce::Decibels::decibelsToGain (m.eqHigh));
        low.process (context); mid.process (context); high.process (context);
    }
    if (m.cpOn)
    {
        compressor.setThreshold (m.cpThr);
        compressor.setRatio (m.cpRatio);
        compressor.process (context);
    }

    delaySamples.setTargetValue (juce::jlimit (1.0f, (float) delayLine.getNumSamples() - 2.0f, (float) (m.dlTime * 0.001 * sr)));
    const int size = delayLine.getNumSamples();
    for (int i = 0; i < n; ++i)
    {
        const float d = delaySamples.getNextValue();
        float rp = (float) writePos - d;
        if (rp < 0) rp += (float) size;
        const int i0 = (int) rp, i1 = (i0 + 1) % size;
        const float frac = rp - (float) i0;
        for (int c = 0; c < chans; ++c)
        {
            auto* io = block.getChannelPointer ((size_t) c);
            auto* line = delayLine.getWritePointer (c);
            const float echo = line[i0 % size] + frac * (line[i1] - line[i0 % size]);
            line[writePos] = m.dlOn ? io[i] + echo * m.dlFb : 0.0f;
            if (m.dlOn) io[i] += echo * m.dlMix;
        }
        if (++writePos >= size) writePos = 0;
    }

    if (m.rvOn)
    {
        juce::Reverb::Parameters p;
        p.roomSize = m.rvSize; p.wetLevel = m.rvMix * 0.6f; p.dryLevel = 0.5f * (1.0f - 0.3f * m.rvMix); // Reverb scales dry by 2
        p.damping = 0.5f; p.width = 1.0f;
        reverb.setParameters (p);
        if (chans > 1) reverb.processStereo (block.getChannelPointer (0), block.getChannelPointer (1), n);
        else           reverb.processMono (block.getChannelPointer (0), n);
    }

    mixValue.setTargetValue (m.mix);
    outGain.setTargetValue (juce::Decibels::decibelsToGain (m.out));
    const float ceiling = juce::Decibels::decibelsToGain (m.ceiling);
    const float release = (float) std::exp (-1.0 / (0.08 * sr));
    for (int i = 0; i < n; ++i)
    {
        const float mix = mixValue.getNextValue(), g = outGain.getNextValue();
        float peak = 0.0f;
        for (int c = 0; c < chans; ++c)
        {
            auto* io = block.getChannelPointer ((size_t) c);
            io[i] = (dry.getSample (c, i) + mix * (io[i] - dry.getSample (c, i))) * g;
            peak = juce::jmax (peak, std::abs (io[i]));
        }
        if (m.lmOn) // instant attack, 80 ms release: never exceeds the ceiling
        {
            const float wanted = peak > ceiling ? ceiling / peak : 1.0f;
            limiterGain = wanted < limiterGain ? wanted : wanted + release * (limiterGain - wanted);
            for (int c = 0; c < chans; ++c) block.getChannelPointer ((size_t) c)[i] *= limiterGain;
        }
    }
}
}
