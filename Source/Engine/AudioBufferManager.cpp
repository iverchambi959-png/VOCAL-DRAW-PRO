#include "AudioBufferManager.h"

namespace vdp
{
void AudioBufferManager::publish (std::unique_ptr<Playback> next)
{
    {
        const juce::SpinLock::ScopedLockType sl (lock);
        current.swap (next);
    }
    // the previous buffer is freed here, outside the lock and off the audio thread
}

juce::AudioBuffer<float> AudioBufferManager::resample (const juce::AudioBuffer<float>& in, double from, double to)
{
    juce::AudioBuffer<float> out;
    if (std::abs (from - to) < 1.0 || in.getNumSamples() == 0) { out.makeCopyOf (in); return out; }
    const double ratio = from / to;
    const int n = (int) (in.getNumSamples() / ratio);
    out.setSize (in.getNumChannels(), n);
    for (int c = 0; c < in.getNumChannels(); ++c)
    {
        juce::WindowedSincInterpolator interp;
        const int latency = (int) std::round (juce::WindowedSincInterpolator::getBaseLatency() / ratio);
        std::vector<float> tmp ((size_t) (n + latency));
        std::vector<float> padded (in.getReadPointer (c), in.getReadPointer (c) + in.getNumSamples());
        padded.resize (padded.size() + 1024 + (size_t) ((latency + 8) * ratio), 0.0f);
        interp.process (ratio, padded.data(), tmp.data(), n + latency);
        out.copyFrom (c, 0, tmp.data() + latency, n);
    }
    return out;
}
}
