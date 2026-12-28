#include "PresetManager.h"

namespace vdp
{
PresetManager::PresetManager (juce::File f) : folder (std::move (f)) { refresh(); }

juce::File PresetManager::defaultFolder()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("PRO BY IVER CHAMBI").getChildFile ("Vocal Draw Pro").getChildFile ("Presets");
}

juce::StringArray PresetManager::categories()
{
    return { "Reggaeton Lead", "Trap Vocal", "Urban Vocal", "Reverse FX", "Delay Throws", "Stutter FX",
             "Demon Voice", "Vocal Doubler", "Phone Voice", "Adlibs", "Backing Vocals" };
}

std::vector<PresetManager::Preset> PresetManager::factoryPresets()
{
    std::vector<Preset> out;
    auto add = [&out] (const char* name, const char* cat, std::initializer_list<std::pair<const char*, float>> changes)
    {
        Preset p { name, cat, defaultValues(), {} };
        for (auto& c : changes) p.values.set (c.first, c.second);
        out.push_back (p);
    };
    add ("Reggaeton Lead", "Reggaeton Lead", {{"m_eq_on",1},{"m_eq_low",-2},{"m_eq_high",3},{"m_cp_on",1},{"m_cp_thr",-20},{"m_cp_ratio",4},{"m_dl_on",1},{"m_dl_mix",0.12f},{"m_rv_on",1},{"m_rv_mix",0.12f}});
    add ("Reggaeton Brillo", "Reggaeton Lead", {{"m_eq_on",1},{"m_eq_mid",1.5f},{"m_eq_high",4},{"dbl_mix",0.3f},{"dly_div",4}});
    add ("Trap Melodico", "Trap Vocal", {{"m_eq_on",1},{"m_eq_high",2.5f},{"m_rv_on",1},{"m_rv_mix",0.25f},{"m_rv_size",0.7f},{"m_cp_on",1},{"m_cp_ratio",5},{"dly_fb",0.45f}});
    add ("Trap Oscuro", "Trap Vocal", {{"m_eq_on",1},{"m_eq_high",-2},{"m_eq_low",2},{"dm_pitch",-3},{"tp_curve",0.7f},{"m_rv_on",1}});
    add ("Urban Clean", "Urban Vocal", {{"m_eq_on",1},{"m_eq_low",-3},{"m_eq_mid",1},{"m_eq_high",2},{"m_cp_on",1},{"m_cp_thr",-22}});
    add ("Reverse Vocal Smooth", "Reverse FX", {{"rev_type",0},{"rev_smooth",0.35f}});
    add ("Reverse Reverb Swell", "Reverse FX", {{"rev_type",1},{"rev_size",0.85f},{"rev_mix",0.75f},{"rev_attack",60}});
    add ("Throw 1/4", "Delay Throws", {{"dly_div",2},{"dly_fb",0.6f},{"dly_mix",0.5f},{"dly_filter",1}});
    add ("Throw 1/8 Dot Ping", "Delay Throws", {{"dly_div",3},{"dly_fb",0.55f},{"dly_width",1.6f},{"dly_locut",300}});
    add ("Stutter Build 1/16", "Stutter FX", {{"stt_rate",2},{"stt_build",0.8f},{"stt_repeats",8}});
    add ("Gate Chop 1/8", "Stutter FX", {{"stt_rate",1},{"stt_build",0},{"stt_gate",0.5f},{"stt_repeats",2}});
    add ("Demonio Grave", "Demon Voice", {{"dm_pitch",-7},{"dm_formant",-4},{"dm_deep",0.6f},{"dm_blend",0.35f},{"dm_sat",0.4f}});
    add ("Monstruo Octava", "Demon Voice", {{"dm_pitch",0},{"dm_octave",1},{"dm_formant",-6},{"dm_sat",0.55f}});
    add ("Doble Ancho", "Vocal Doubler", {{"dbl_detune",14},{"dbl_width",1.6f},{"dbl_mix",0.6f}});
    add ("Doble Natural", "Vocal Doubler", {{"dbl_detune",7},{"dbl_delay",28},{"dbl_human",0.6f},{"dbl_mix",0.4f}});
    add ("Llamada", "Phone Voice", {{"ph_locut",450},{"ph_hicut",3200},{"ph_noise",0.12f}});
    add ("Megafono", "Phone Voice", {{"ph_locut",600},{"ph_hicut",4500},{"ph_drive",0.8f},{"ph_dist",0.5f},{"ph_res",0.8f},{"ph_noise",0}});
    add ("Adlib Telefono Eco", "Adlibs", {{"ph_locut",500},{"dly_fb",0.5f},{"dly_div",4},{"m_dl_on",1},{"m_dl_mix",0.18f}});
    add ("Adlib Alto", "Adlibs", {{"dm_pitch",12},{"dm_formant",3},{"dm_blend",0},{"dm_deep",0},{"m_rv_on",1}});
    add ("Coros Amplios", "Backing Vocals", {{"dbl_detune",18},{"dbl_width",2},{"dbl_mix",0.7f},{"m_rv_on",1},{"m_rv_mix",0.3f},{"m_eq_on",1},{"m_eq_low",-4},{"m_out",-2}});
    return out;
}

void PresetManager::refresh()
{
    presets = factoryPresets();
    auto files = folder.findChildFiles (juce::File::findFiles, true, "*.vdpreset");
    files.sort();
    for (auto& f : files)
        if (auto xml = juce::parseXML (f))
            if (xml->hasTagName ("VDPRESET"))
            {
                Preset p { xml->getStringAttribute ("name"), xml->getStringAttribute ("category"), defaultValues(), f };
                for (auto& s : paramSpecs())
                    if (xml->hasAttribute (s.id))
                        p.values.set (s.id, juce::jlimit (s.min, s.max, (float) xml->getDoubleAttribute (s.id)));
                presets.push_back (p);
            }
}

bool PresetManager::writeFile (const juce::File& f, const Preset& p)
{
    juce::XmlElement xml ("VDPRESET");
    xml.setAttribute ("name", p.name);
    xml.setAttribute ("category", p.category);
    for (auto& s : paramSpecs()) xml.setAttribute (s.id, (double) get (p.values, s.id));
    return f.getParentDirectory().createDirectory().wasOk() && xml.writeTo (f);
}

int PresetManager::indexOf (const juce::String& name) const
{
    for (size_t i = 0; i < presets.size(); ++i)
        if (presets[i].name.equalsIgnoreCase (name)) return (int) i;
    return -1;
}

bool PresetManager::save (const juce::String& name, const juce::String& category, const ParamValues& values)
{
    const auto clean = juce::File::createLegalFileName (name.trim());
    if (clean.isEmpty()) return false;
    const int existing = indexOf (clean);
    if (existing >= 0 && presets[(size_t) existing].factory()) return false;
    const auto file = folder.getChildFile (juce::File::createLegalFileName (category)).getChildFile (clean + ".vdpreset");
    if (existing >= 0 && presets[(size_t) existing].file != file) presets[(size_t) existing].file.deleteFile();
    const bool ok = writeFile (file, { clean, category, values, file });
    refresh();
    return ok;
}

bool PresetManager::rename (int i, const juce::String& newName)
{
    if (i < 0 || i >= (int) presets.size() || presets[(size_t) i].factory()) return false;
    auto p = presets[(size_t) i];
    const auto clean = juce::File::createLegalFileName (newName.trim());
    const int clash = indexOf (clean);
    if (clean.isEmpty() || (clash >= 0 && clash != i)) return false;
    const auto target = p.file.getSiblingFile (clean + ".vdpreset");
    const auto old = p.file;
    p.name = clean;
    if (! writeFile (target, p)) return false;
    if (old != target) old.deleteFile();
    refresh();
    return true;
}

bool PresetManager::remove (int i)
{
    if (i < 0 || i >= (int) presets.size() || presets[(size_t) i].factory()) return false;
    const bool ok = presets[(size_t) i].file.deleteFile();
    refresh();
    return ok;
}
}
