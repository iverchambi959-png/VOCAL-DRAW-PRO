#pragma once
#include <juce_audio_basics/juce_audio_basics.h>

namespace vdp
{
/** Records into a preallocated buffer so the audio thread never allocates. */
class AudioCaptureEngine
{
public:
    static constexpr double maxSeconds = 60.0;
    void prepare (double sampleRate, int channels);
    void start();
    /** Audio thread. hostSample is the DAW position of this block, or -1 when stopped. */
    void push (const juce::AudioBuffer<float>&, juce::int64 hostSample);
    /** Message thread. Returns the recording (empty if nothing was captured). */
    juce::AudioBuffer<float> stop();
    bool isRecording() const { return recording.load(); }
    double getSampleRate() const { return sr; }
    int getLength() const { return length.load(); }
    juce::int64 getHostAnchor() const { return anchor.load(); }
private:
    juce::AudioBuffer<float> storage;
    juce::SpinLock lock;
    std::atomic<bool> recording { false };
    std::atomic<int> length { 0 };
    std::atomic<juce::int64> anchor { 0 };
    bool anchored = false;
    double sr = 44100.0;
};
}
