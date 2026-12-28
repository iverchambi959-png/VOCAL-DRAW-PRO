#include "DelayProcessor.h"
#include "ReverseProcessor.h"
#include "StutterProcessor.h"
#include "TapeStopProcessor.h"
#include "PitchFormantProcessor.h"
#include "DoublerProcessor.h"
#include "PhoneFilterProcessor.h"

namespace vdp
{
std::unique_ptr<EffectBase> EffectProcessor::create (int m)
{
    switch (m)
    {
        case Delay:   return std::make_unique<DelayProcessor>();
        case Reverse: return std::make_unique<ReverseProcessor>();
        case Stutter: return std::make_unique<StutterProcessor>();
        case Tape:    return std::make_unique<TapeStopProcessor>();
        case Demon:   return std::make_unique<PitchFormantProcessor>();
        case Doubler: return std::make_unique<DoublerProcessor>();
        case Phone:   return std::make_unique<PhoneFilterProcessor>();
        default:      return nullptr;
    }
}

void EffectProcessor::apply (juce::AudioBuffer<float>& audio, const Edit& e, double sr)
{
    const int total = audio.getNumSamples();
    const int start = juce::jlimit (0, total, e.start);
    const int end   = juce::jlimit (start, total, e.end);
    const int len   = end - start;
    auto fx = create (e.module);
    if (fx == nullptr || len < 16) return;

    juce::AudioBuffer<float> dry (audio.getNumChannels(), len);
    for (int c = 0; c < audio.getNumChannels(); ++c)
        dry.copyFrom (c, 0, audio, c, start, len);

    auto wet = fx->render (dry, e.params, { sr, e.bpm });

    const int fade = juce::jmin ((int) (sr * 0.005), len / 2); // 5 ms anti-click
    const int tail = juce::jmin (wet.getNumSamples() - len, total - end);
    for (int c = 0; c < audio.getNumChannels(); ++c)
    {
        auto* out = audio.getWritePointer (c);
        const auto* w = wet.getReadPointer (c);
        const auto* d = dry.getReadPointer (c);
        for (int i = 0; i < len; ++i)
        {
            const float g = fade > 0 ? juce::jlimit (0.0f, 1.0f, (float) juce::jmin (i, len - 1 - i) / (float) fade) : 1.0f;
            out[start + i] = d[i] + g * (w[i] - d[i]);
        }
        // Tails (echoes) are added on top of what follows the selection.
        for (int i = 0; i < tail; ++i)
        {
            const float in  = fade > 0 ? juce::jmin (1.0f, (float) i / (float) fade) : 1.0f;
            const float outG = fade > 0 ? juce::jmin (1.0f, (float) (tail - 1 - i) / (float) fade) : 1.0f;
            out[end + i] += w[len + i] * in * outG;
        }
    }
}

juce::AudioBuffer<float> EffectProcessor::renderAll (const juce::AudioBuffer<float>& source,
    const std::vector<Edit>& edits, double sr, const std::array<bool, numModules>& enabled)
{
    juce::AudioBuffer<float> out;
    out.makeCopyOf (source);
    for (auto& e : edits)
        if (enabled[(size_t) e.module])
            apply (out, e, sr);
    return out;
}
}
