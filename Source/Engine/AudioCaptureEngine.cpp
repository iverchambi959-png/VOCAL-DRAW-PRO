#include "AudioCaptureEngine.h"

namespace vdp
{
void AudioCaptureEngine::prepare (double sampleRate, int channels)
{
    const juce::SpinLock::ScopedLockType sl (lock);
    const int size = (int) (sampleRate * maxSeconds);
    if (sampleRate == sr && storage.getNumSamples() == size && storage.getNumChannels() == channels)
        return;
    recording = false;
    length = 0;
    sr = sampleRate;
    storage.setSize (channels, size);
    storage.clear();
}

void AudioCaptureEngine::start()
{
    const juce::SpinLock::ScopedLockType sl (lock);
    length = 0;
    anchor = 0;
    anchored = false;
    recording = storage.getNumSamples() > 0;
}

void AudioCaptureEngine::push (const juce::AudioBuffer<float>& in, juce::int64 hostSample)
{
    const juce::SpinLock::ScopedTryLockType sl (lock);
    if (! sl.isLocked() || ! recording.load() || in.getNumChannels() == 0) return;
    const int pos = length.load();
    const int n = juce::jmin (in.getNumSamples(), storage.getNumSamples() - pos);
    // Align to the DAW timeline as soon as the transport runs, even if Record came first.
    if (! anchored && hostSample >= 0) { anchor = hostSample - pos; anchored = true; }
    for (int c = 0; c < storage.getNumChannels(); ++c)
        storage.copyFrom (c, pos, in, juce::jmin (c, in.getNumChannels() - 1), 0, n);
    length = pos + n;
    if (pos + n >= storage.getNumSamples()) recording = false;
}

juce::AudioBuffer<float> AudioCaptureEngine::stop()
{
    const juce::SpinLock::ScopedLockType sl (lock);
    recording = false;
    juce::AudioBuffer<float> out (storage.getNumChannels(), length.load());
    for (int c = 0; c < out.getNumChannels(); ++c)
        out.copyFrom (c, 0, storage, c, 0, out.getNumSamples());
    length = 0;
    return out;
}
}
