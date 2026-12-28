#pragma once
#include <juce_audio_basics/juce_audio_basics.h>

namespace vdp
{
/** Hands finished buffers from the message thread to the audio thread. */
class AudioBufferManager
{
public:
    struct Playback { juce::AudioBuffer<float> processed, original; };

    void publish (std::unique_ptr<Playback>);   // message thread
    /** Audio thread: run f(playback) if the lock is free. */
    template <typename Fn> void withPlayback (Fn&& f)
    {
        const juce::SpinLock::ScopedTryLockType sl (lock);
        if (sl.isLocked() && current != nullptr) f (*current);
    }
    static juce::AudioBuffer<float> resample (const juce::AudioBuffer<float>&, double from, double to);
private:
    juce::SpinLock lock;
    std::unique_ptr<Playback> current;
};
}
