#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

namespace vdp
{
enum Module { Delay = 0, Reverse, Stutter, Tape, Demon, Doubler, Phone, Master, numModules };

struct ParamSpec
{
    const char* id;
    const char* name;
    int module;
    char type;              // 'f' float, 'b' bool, 'c' choice
    float min, max, def;
    float centre;           // skew centre, 0 = linear
    const char* unit;       // "%" means the value is 0..1 shown as percent
    const char* choices;    // '|' separated
};

const std::vector<ParamSpec>& paramSpecs();
const char* modulePrefix (int module);
const char* moduleName (int module);
juce::Colour moduleColour (int module);
juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
juce::String formatValue (const ParamSpec&, float);

/** Plain snapshot of parameter values (real units, choice = index). */
using ParamValues = juce::NamedValueSet;
inline float get (const ParamValues& v, const char* id) { return (float) v[juce::Identifier (id)]; }
ParamValues defaultValues();
}
