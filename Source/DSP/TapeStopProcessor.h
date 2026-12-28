#pragma once
#include "EffectProcessor.h"

namespace vdp
{
class TapeStopProcessor : public EffectBase
{
public:
    juce::AudioBuffer<float> render (const juce::AudioBuffer<float>&, const ParamValues&, const RenderContext&) const override;
};
}
