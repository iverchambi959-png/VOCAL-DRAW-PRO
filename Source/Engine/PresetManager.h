#pragma once
#include "../Params.h"

namespace vdp
{
/** Factory presets live in code; user presets are XML files on disk. */
class PresetManager
{
public:
    struct Preset { juce::String name, category; ParamValues values; juce::File file; bool factory() const { return file == juce::File(); } };

    explicit PresetManager (juce::File userFolder = defaultFolder());
    static juce::File defaultFolder();
    static juce::StringArray categories();
    static std::vector<Preset> factoryPresets();

    void refresh();
    const std::vector<Preset>& all() const { return presets; }
    bool save (const juce::String& name, const juce::String& category, const ParamValues&);
    bool rename (int index, const juce::String& newName);
    bool remove (int index);
    int indexOf (const juce::String& name) const;

    static bool writeFile (const juce::File&, const Preset&);
private:
    juce::File folder;
    std::vector<Preset> presets;
};
}
