#pragma once
#include <juce_core/juce_core.h>

namespace vdp
{
/** Selection in samples of the captured audio. */
class SelectionEngine
{
public:
    void setTotalLength (int newTotal);
    void set (int a, int b);      // any order, clamped
    void setStart (int s) { set (s, end); }
    void setEnd (int e)   { set (start, e); }
    void clear() { start = end = 0; }
    void selectAll() { set (0, total); }
    int getStart() const { return start; }
    int getEnd() const { return end; }
    bool isValid() const { return end - start >= 16; }
private:
    int start = 0, end = 0, total = 0;
};
}
