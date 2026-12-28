#pragma once
#include "../DSP/EffectProcessor.h"

namespace vdp
{
/** Non-destructive project state: the captured audio plus the list of edits. */
struct Snapshot
{
    std::shared_ptr<const juce::AudioBuffer<float>> source;
    double sampleRate = 44100.0;
    std::vector<Edit> edits;
};

class UndoRedoManager
{
public:
    const Snapshot& current() const { return history[index]; }
    void push (Snapshot);
    void reset (Snapshot);
    bool undo();
    bool redo();
    bool canUndo() const { return index > 0; }
    bool canRedo() const { return index + 1 < history.size(); }
private:
    std::vector<Snapshot> history { Snapshot() };
    size_t index = 0;
};
}
