#include "Params.h"

namespace vdp
{
#define DIVS "1/4|1/8|1/16|1/32|1/64"
const std::vector<ParamSpec>& paramSpecs()
{
    static const std::vector<ParamSpec> s {
      {"dly_on","Delay On",Delay,'b',0,1,1,0,"",""},
      {"dly_mix","Mix",Delay,'f',0,1,0.4f,0,"%",""},
      {"dly_fb","Feedback",Delay,'f',0,0.95f,0.6f,0,"%",""},
      {"dly_time","Time",Delay,'f',10,2000,350,300,"ms",""},
      {"dly_sync","BPM Sync",Delay,'b',0,1,1,0,"",""},
      {"dly_div","Division",Delay,'c',0,6,2,0,"","1/1|1/2|1/4|1/8D|1/8|1/8T|1/16"},
      {"dly_ping","Ping Pong",Delay,'b',0,1,1,0,"",""},
      {"dly_width","Stereo Width",Delay,'f',0,2,1,0,"%",""},
      {"dly_locut","Low Cut",Delay,'f',20,2000,150,200,"Hz",""},
      {"dly_hicut","High Cut",Delay,'f',1000,20000,8000,5000,"Hz",""},
      {"dly_filter","Filter",Delay,'c',0,3,0,0,"","Off|Low|Band|High"},
      {"dly_sat","Saturation",Delay,'f',0,1,0.2f,0,"%",""},
      {"dly_tail","Throw Tail",Delay,'b',0,1,1,0,"",""},

      {"rev_on","Reverse On",Reverse,'b',0,1,1,0,"",""},
      {"rev_type","Reverse Type",Reverse,'c',0,1,0,0,"","Reverse Vocal|Reverse Reverb"},
      {"rev_style","Style",Reverse,'c',0,2,0,0,"","Smooth|Linear|Hard"},
      {"rev_mix","Mix",Reverse,'f',0,1,1,0,"%",""},
      {"rev_size","Size",Reverse,'f',0,1,0.7f,0,"%",""},
      {"rev_attack","Attack",Reverse,'f',0,500,10,80,"ms",""},
      {"rev_release","Release",Reverse,'f',0,1000,120,200,"ms",""},
      {"rev_smooth","Smooth",Reverse,'f',0,1,0.3f,0,"%",""},
      {"rev_predelay","Pre-delay",Reverse,'f',0,200,0,0,"ms",""},

      {"stt_on","Stutter On",Stutter,'b',0,1,1,0,"",""},
      {"stt_rate","Rate",Stutter,'c',0,4,1,0,"",DIVS},
      {"stt_repeats","Repeats",Stutter,'f',1,32,4,0,"x",""},
      {"stt_build","Build",Stutter,'f',0,1,0.5f,0,"%",""},
      {"stt_gate","Gate",Stutter,'f',0.1f,1,0.85f,0,"%",""},
      {"stt_mix","Mix",Stutter,'f',0,1,1,0,"%",""},
      {"stt_time","Time",Stutter,'f',0.1f,1,1,0,"%",""},

      {"tp_on","Tape On",Tape,'b',0,1,1,0,"",""},
      {"tp_mode","Mode",Tape,'c',0,2,0,0,"","Tape Stop|Tape Start|Stop + Start"},
      {"tp_speed","Speed",Tape,'f',0,1,1,0,"%",""},
      {"tp_curve","Curve",Tape,'f',0,1,0.5f,0,"%",""},
      {"tp_pitch","Pitch",Tape,'f',-12,12,0,0,"st",""},
      {"tp_duration","Duration",Tape,'f',0.1f,1,0.7f,0,"%",""},
      {"tp_mix","Mix",Tape,'f',0,1,1,0,"%",""},

      {"dm_on","Demon On",Demon,'b',0,1,1,0,"",""},
      {"dm_pitch","Pitch",Demon,'f',-24,24,-5,0,"st",""},
      {"dm_formant","Formant",Demon,'f',-12,12,-3,0,"st",""},
      {"dm_blend","Sub Blend",Demon,'f',0,1,0.2f,0,"%",""},
      {"dm_sat","Saturation",Demon,'f',0,1,0.25f,0,"%",""},
      {"dm_deep","Deep Voice",Demon,'f',0,1,0.3f,0,"%",""},
      {"dm_octave","Octave",Demon,'c',0,3,2,0,"","-2|-1|0|+1"},
      {"dm_mix","Mix",Demon,'f',0,1,1,0,"%",""},

      {"dbl_on","Doubler On",Doubler,'b',0,1,1,0,"",""},
      {"dbl_detune","Detune",Doubler,'f',0,50,12,0,"ct",""},
      {"dbl_width","Width",Doubler,'f',0,2,1.2f,0,"%",""},
      {"dbl_delay","Delay",Doubler,'f',5,60,22,0,"ms",""},
      {"dbl_human","Humanize",Doubler,'f',0,1,0.35f,0,"%",""},
      {"dbl_stereo","Stereo",Doubler,'f',0,1,0.8f,0,"%",""},
      {"dbl_mix","Mix",Doubler,'f',0,1,0.5f,0,"%",""},

      {"ph_on","Phone On",Phone,'b',0,1,1,0,"",""},
      {"ph_locut","Low Cut",Phone,'f',50,1500,350,400,"Hz",""},
      {"ph_hicut","High Cut",Phone,'f',1000,12000,3400,3500,"Hz",""},
      {"ph_drive","Drive",Phone,'f',0,1,0.35f,0,"%",""},
      {"ph_dist","Distortion",Phone,'f',0,1,0.15f,0,"%",""},
      {"ph_noise","Noise",Phone,'f',0,1,0.08f,0,"%",""},
      {"ph_res","Resonance",Phone,'f',0,1,0.4f,0,"%",""},
      {"ph_mix","Mix",Phone,'f',0,1,1,0,"%",""},

      {"m_in","Input",Master,'f',-24,24,0,0,"dB",""},
      {"m_out","Output",Master,'f',-24,24,0,0,"dB",""},
      {"m_mix","Mix General",Master,'f',0,1,1,0,"%",""},
      {"m_bypass","Bypass",Master,'b',0,1,0,0,"",""},
      {"m_eq_on","EQ",Master,'b',0,1,0,0,"",""},
      {"m_eq_low","EQ Low",Master,'f',-12,12,0,0,"dB",""},
      {"m_eq_mid","EQ Mid",Master,'f',-12,12,0,0,"dB",""},
      {"m_eq_high","EQ High",Master,'f',-12,12,0,0,"dB",""},
      {"m_rv_on","Reverb",Master,'b',0,1,0,0,"",""},
      {"m_rv_mix","Rev Mix",Master,'f',0,1,0.2f,0,"%",""},
      {"m_rv_size","Rev Size",Master,'f',0,1,0.5f,0,"%",""},
      {"m_dl_on","Delay",Master,'b',0,1,0,0,"",""},
      {"m_dl_mix","Dly Mix",Master,'f',0,1,0.2f,0,"%",""},
      {"m_dl_time","Dly Time",Master,'f',20,1000,300,250,"ms",""},
      {"m_dl_fb","Dly FB",Master,'f',0,0.9f,0.3f,0,"%",""},
      {"m_cp_on","Comp",Master,'b',0,1,0,0,"",""},
      {"m_cp_thr","Threshold",Master,'f',-48,0,-18,0,"dB",""},
      {"m_cp_ratio","Ratio",Master,'f',1,20,3,4,":1",""},
      {"m_lm_on","Limiter",Master,'b',0,1,1,0,"",""},
      {"m_lm_ceil","Ceiling",Master,'f',-12,0,-0.3f,0,"dB",""},
    };
    return s;
}

const char* modulePrefix (int m)
{
    static const char* p[] { "dly", "rev", "stt", "tp", "dm", "dbl", "ph", "m" };
    return p[m];
}
const char* moduleName (int m)
{
    static const char* p[] { "DELAY", "REVERSE", "STUTTER", "TAPE", "DEMON", "DOUBLER", "PHONE", "MASTER" };
    return p[m];
}
juce::Colour moduleColour (int m)
{
    static const juce::uint32 c[] { 0xff2f9bff, 0xffb44bff, 0xff22d3ee, 0xffff9a1f, 0xff3ee66a, 0xffff3fa4, 0xffffd92e, 0xff4a8dff };
    return juce::Colour (c[m]);
}

juce::String formatValue (const ParamSpec& s, float v)
{
    const juce::String u (s.unit);
    if (u == "%")  return juce::String (juce::roundToInt (v * 100.0f)) + "%";
    if (u == "Hz") return v >= 1000 ? juce::String (v / 1000.0f, 1) + "kHz" : juce::String (juce::roundToInt (v)) + "Hz";
    if (u == "ms") return juce::String (juce::roundToInt (v)) + "ms";
    if (u == "x" || u == "ct") return juce::String (juce::roundToInt (v)) + u;
    return juce::String (v, 1) + " " + u;
}

juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (auto& s : paramSpecs())
    {
        juce::ParameterID id { s.id, 1 };
        const juce::String name = juce::String (moduleName (s.module)) + " " + s.name;
        if (s.type == 'b')
            layout.add (std::make_unique<juce::AudioParameterBool> (id, name, s.def > 0.5f));
        else if (s.type == 'c')
            layout.add (std::make_unique<juce::AudioParameterChoice> (id, name,
                          juce::StringArray::fromTokens (s.choices, "|", ""), (int) s.def));
        else
        {
            juce::NormalisableRange<float> r (s.min, s.max);
            if (s.centre > 0) r.setSkewForCentre (s.centre);
            auto* spec = &s;
            layout.add (std::make_unique<juce::AudioParameterFloat> (id, name, r, s.def,
                juce::AudioParameterFloatAttributes().withStringFromValueFunction (
                    [spec] (float v, int) { return formatValue (*spec, v); })
                .withValueFromStringFunction ([spec] (const juce::String& t)
                {
                    float v = t.getFloatValue();
                    if (juce::String (spec->unit) == "%") v /= 100.0f;
                    if (juce::String (spec->unit) == "Hz" && t.containsIgnoreCase ("k")) v *= 1000.0f;
                    return v;
                })));
        }
    }
    return layout;
}

ParamValues defaultValues()
{
    ParamValues v;
    for (auto& s : paramSpecs()) v.set (s.id, s.def);
    return v;
}
}
