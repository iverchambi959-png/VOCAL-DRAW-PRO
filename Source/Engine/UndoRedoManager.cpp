#include "UndoRedoManager.h"

namespace vdp
{
void UndoRedoManager::push (Snapshot s)
{
    history.resize (index + 1);
    history.push_back (std::move (s));
    if (history.size() > 100) history.erase (history.begin());
    // keep at most 4 different recordings in memory
    int recordings = 0;
    for (size_t i = history.size(); i-- > 1;)
        if (history[i].source != history[i - 1].source && ++recordings == 4)
        {
            history.erase (history.begin(), history.begin() + (long) i);
            break;
        }
    index = history.size() - 1;
}
void UndoRedoManager::reset (Snapshot s) { history.assign (1, std::move (s)); index = 0; }
bool UndoRedoManager::undo() { if (! canUndo()) return false; --index; return true; }
bool UndoRedoManager::redo() { if (! canRedo()) return false; ++index; return true; }
}
