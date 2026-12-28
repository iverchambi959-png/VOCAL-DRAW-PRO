#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "DSP/GlobalFXProcessor.h"
#include "Engine/AudioCaptureEngine.h"
#include "Engine/AudioBufferManager.h"
#include "Engine/SelectionEngine.h"
#include "Engine/UndoRedoManager.h"
#include "Engine/PresetManager.h"

class VocalDrawProProcessor : public juce::AudioProcessor, public juce::ChangeBroadcaster,
                              private juce::Timer
{
public:
    VocalDrawProProcessor();
    ~VocalDrawProProcessor() override { stopTimer(); }

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override {}
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "VOCAL DRAW PRO"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // ---- editing (message thread) ----
    void record();
    void stop();                    // stops recording or playback
    void play (bool selectionOnly);
    void clearAudio();
    void loadAudio (juce::AudioBuffer<float>, double sampleRate);
    bool applyEffect (int module, bool toAll);
    bool preview (int module);      // hear it on the selection without committing
    bool undo();
    bool redo();
    bool exportWav (const juce::File&);
    juce::AudioBuffer<float> renderProcessed() const;

    // ---- presets and A/B ----
    vdp::ParamValues currentValues() const;
    void setValues (const vdp::ParamValues&);
    void loadPreset (int index);
    void selectAB (int slot);
    int getABSlot() const { return abSlot; }

    bool isRecording() const { return capture.isRecording(); }
    bool isPlaying() const { return playing.load(); }
    double getPlayheadSample() const { return playhead.load(); }   // in capture samples
    vdp::Snapshot snapshot() const { const juce::ScopedLock sl (sessionLock); return history.current(); }
    std::shared_ptr<const juce::AudioBuffer<float>> getProcessed() const { const juce::ScopedLock sl (sessionLock); return processedView; }
    bool canUndo() const { return history.canUndo(); }
    bool canRedo() const { return history.canRedo(); }

    juce::AudioProcessorValueTreeState apvts;
    vdp::SelectionEngine selection;
    vdp::PresetManager presets;
    int currentPreset = 0;
    std::atomic<bool> hostSync { false }, loop { false };
    std::atomic<float> inputLevel { 0 }, outputLevel { 0 };

private:
    void timerCallback() override;
    void rebuild();
    void publish (const juce::AudioBuffer<float>& processed, const vdp::Snapshot&);
    std::array<bool, vdp::numModules> enabledModules() const;
    vdp::Edit makeEdit (int module, int start, int end) const;

    juce::CriticalSection sessionLock;
    vdp::UndoRedoManager history;
    vdp::AudioCaptureEngine capture;
    vdp::AudioBufferManager buffers;
    vdp::GlobalFXProcessor master;
    std::shared_ptr<const juce::AudioBuffer<float>> processedView;

    std::vector<std::atomic<float>*> raw;
    juce::AudioBuffer<float> scratch;
    double hostRate = 44100.0;
    std::atomic<double> bpm { 120.0 }, playhead { 0.0 }, captureRate { 44100.0 };
    std::atomic<bool> playing { false }, restart { false }, hostRecordArm { false };
    std::atomic<int> playStart { 0 }, playEnd { 0 };   // capture samples
    std::atomic<juce::int64> anchor { 0 };             // host sample of capture start
    double position = 0;                               // audio thread only, host samples
    float playGain = 0;                                // audio thread only
    bool previewing = false;
    std::array<bool, vdp::numModules> lastEnabled {};
    vdp::ParamValues abValues[2];
    int abSlot = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalDrawProProcessor)
};
