#include "SelectionEngine.h"

namespace vdp
{
void SelectionEngine::setTotalLength (int newTotal)
{
    total = juce::jmax (0, newTotal);
    set (start, end);
}
void SelectionEngine::set (int a, int b)
{
    start = juce::jlimit (0, total, juce::jmin (a, b));
    end   = juce::jlimit (0, total, juce::jmax (a, b));
}
}
