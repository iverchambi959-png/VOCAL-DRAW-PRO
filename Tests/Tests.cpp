// Headless tests of the DSP, editing engine, presets and plugin state.
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <iostream>

using namespace vdp;
static int failures = 0, checks = 0;
#define CHECK(c) do { ++checks; if (! (c)) { ++failures; std::cout << "FAIL line " << __LINE__ << ": " #c "\n"; } } while (false)

constexpr double SR = 48000.0;

static juce::AudioBuffer<float> voice (int n)   // harmonic test signal, 220 Hz
{
    juce::AudioBuffer<float> b (2, n);
    for (int i = 0; i < n; ++i)
    {
        float s = 0;
        for (int h = 1; h <= 12; ++h) s += std::sin (juce::MathConstants<double>::twoPi * 220.0 * h * i / SR) / (float) h;
        const float env = 0.6f + 0.4f * std::sin (i * 0.0007f);
        b.setSample (0, i, 0.2f * s * env);
        b.setSample (1, i, 0.2f * s * env);
    }
    return b;
}
static float diff (const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b, int from, int to)
{
    float m = 0;
    for (int c = 0; c < a.getNumChannels(); ++c)
        for (int i = from; i < to; ++i) m = juce::jmax (m, std::abs (a.getSample (c, i) - b.getSample (c, i)));
    return m;
}
static bool finite (const juce::AudioBuffer<float>& a)
{
    for (int c = 0; c < a.getNumChannels(); ++c)
        for (int i = 0; i < a.getNumSamples(); ++i)
            if (! std::isfinite (a.getSample (c, i)) || std::abs (a.getSample (c, i)) > 8.0f) return false;
    return true;
}
static double fundamental (const juce::AudioBuffer<float>& a, int from, int)   // strongest spectral peak
{
    juce::dsp::FFT fft (15);
    std::vector<float> d (2 << 15, 0.0f);
    for (int i = 0; i < (1 << 15); ++i)
        d[(size_t) i] = a.getSample (0, from + i) * (0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) i / (1 << 15)));
    fft.performFrequencyOnlyForwardTransform (d.data());
    double best = 0, bestV = 0;                  // harmonic sum: find the comb that explains the spectrum
    const float top = *std::max_element (d.begin() + 20, d.begin() + (1 << 14));
    for (double f = 60.0; f < 700.0; f += 0.5)
    {
        double sum = 0;
        for (int h = 1; h <= 10; ++h)
        {
            const int bin = (int) std::round (f * h * (1 << 15) / SR);
            sum += std::sqrt (*std::max_element (d.begin() + bin - 3, d.begin() + bin + 4) / top) / std::sqrt ((double) h);
        }
        if (sum > bestV * 1.001) { bestV = sum; best = f; }
    }
    return best;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const auto source = voice ((int) SR * 4);
    const int s0 = (int) SR, s1 = (int) SR * 2;

    // every effect changes the selection and nothing before / after it
    for (int m = 0; m < Master; ++m)
    {
        Edit e { m, s0, s1, 120.0, defaultValues() };
        e.params.set ("dly_tail", 0);
        juce::AudioBuffer<float> out; out.makeCopyOf (source);
        EffectProcessor::apply (out, e, SR);
        std::cout << moduleName (m) << " change=" << diff (out, source, s0, s1) << "\n";
        CHECK (diff (out, source, s0, s1) > 0.02f);
        CHECK (diff (out, source, 0, s0) == 0.0f);
        CHECK (diff (out, source, s1, source.getNumSamples()) == 0.0f);
        CHECK (std::abs (out.getSample (0, s0) - source.getSample (0, s0)) < 1.0e-5f); // click-free edges
        CHECK (finite (out));
    }
    { // reverse is a sample-exact reversal in the middle of the selection
        Edit e { Reverse, s0, s1, 120.0, defaultValues() };
        for (auto id : { "rev_attack", "rev_release", "rev_smooth" }) e.params.set (id, 0);
        juce::AudioBuffer<float> out; out.makeCopyOf (source);
        EffectProcessor::apply (out, e, SR);
        float err = 0;
        for (int i = 1000; i < s1 - s0 - 1000; ++i)
            err = juce::jmax (err, std::abs (out.getSample (0, s0 + i) - source.getSample (0, s1 - 1 - i)));
        CHECK (err < 1.0e-6f);
    }
    { // stutter really repeats the slice
        Edit e { Stutter, s0, s1, 120.0, defaultValues() };
        e.params.set ("stt_build", 0); e.params.set ("stt_repeats", 8);
        juce::AudioBuffer<float> out; out.makeCopyOf (source);
        EffectProcessor::apply (out, e, SR);
        float err = 0;
        for (int i = 500; i < 9000; ++i) err = juce::jmax (err, std::abs (out.getSample (0, s0 + i) - out.getSample (0, s0 + 12000 + i)));
        CHECK (err < 1.0e-6f);
    }
    { // delay throw tail reaches past the selection
        Edit e { Delay, s0, s1, 120.0, defaultValues() };
        juce::AudioBuffer<float> out; out.makeCopyOf (source);
        EffectProcessor::apply (out, e, SR);
        CHECK (diff (out, source, s1, s1 + 24000) > 0.01f);
        CHECK (diff (out, source, 0, s0) == 0.0f);
    }
    for (float semis : { -12.0f, 12.0f })
    {
        Edit e { Demon, 0, (int) SR * 2, 120.0, defaultValues() };
        e.params.set ("dm_pitch", semis);
        for (auto id : { "dm_formant", "dm_blend", "dm_sat", "dm_deep" }) e.params.set (id, 0);
        juce::AudioBuffer<float> out; out.makeCopyOf (source);
        EffectProcessor::apply (out, e, SR);
        const double f = fundamental (out, (int) SR / 2, 8192);
        std::cout << "pitch " << semis << " st -> " << f << " Hz\n";
        CHECK (std::abs (f - 220.0 * std::pow (2.0, semis / 12.0)) < 8.0);
    }
    // sample rates, mono, very short selections
    for (double sr : { 22050.0, 44100.0, 96000.0, 192000.0 })
        for (int m = 0; m < Master; ++m)
        {
            juce::AudioBuffer<float> b (1, 4000);
            for (int i = 0; i < 4000; ++i) b.setSample (0, i, 0.3f * std::sin (i * 0.05f));
            EffectProcessor::apply (b, { m, 100, 3000, 90.0, defaultValues() }, sr);
            EffectProcessor::apply (b, { m, 0, 17, 90.0, defaultValues() }, sr);
            CHECK (finite (b));
        }
    { // limiter never exceeds the ceiling
        GlobalFXProcessor fx;
        fx.prepare (SR, 256, 2);
        auto v = defaultValues();
        for (auto id : { "m_eq_on", "m_rv_on", "m_dl_on" }) v.set (id, 1);
        v.set ("m_in", 24); v.set ("m_out", 12);
        auto b = voice ((int) SR);
        fx.process (b, MasterSettings::from (v));
        CHECK (b.getMagnitude (0, b.getNumSamples()) <= juce::Decibels::decibelsToGain (-0.3f) + 1.0e-5f);
        CHECK (finite (b));
    }
    { // full processor: capture, edit, undo, bypass, playback, state, export
        VocalDrawProProcessor p;
        p.setPlayConfigDetails (2, 2, SR, 512);
        p.prepareToPlay (SR, 512);
        juce::MidiBuffer midi;
        p.record();
        for (int pos = 0; pos + 512 <= 96000; pos += 512)
        {
            juce::AudioBuffer<float> block (2, 512);
            for (int c = 0; c < 2; ++c) block.copyFrom (c, 0, source, c, pos, 512);
            p.processBlock (block, midi);
        }
        p.stop();
        auto captured = p.snapshot().source;
        CHECK (captured != nullptr && captured->getNumSamples() == 95744);
        CHECK (diff (*captured, source, 0, 95744) == 0.0f);
        p.selection.set (30000, 10000);
        CHECK (p.selection.getStart() == 10000 && p.selection.getEnd() == 30000);
        CHECK (p.applyEffect (Reverse, false));
        CHECK (p.applyEffect (Phone, false));               // stacked on the same fragment
        CHECK (p.snapshot().edits.size() == 2);
        CHECK (diff (*p.getProcessed(), *captured, 10000, 30000) > 0.02f);
        CHECK (diff (*p.getProcessed(), *captured, 30000, 95744) == 0.0f);
        const auto two = p.renderProcessed();
        CHECK (p.undo() && p.snapshot().edits.size() == 1);
        CHECK (p.redo() && diff (p.renderProcessed(), two, 0, 95744) == 0.0f);

        p.apvts.getParameter ("ph_on")->setValueNotifyingHost (0);
        CHECK (diff (p.renderProcessed(), two, 10000, 30000) > 0.01f);  // bypassed effect is skipped
        CHECK (! p.applyEffect (Phone, false));
        p.apvts.getParameter ("ph_on")->setValueNotifyingHost (1);

        { // live master path: output gain, bypass, DAW-independent monitoring
            auto set = [&] (const char* id, float v) { auto* a = p.apvts.getParameter (id); a->setValueNotifyingHost (a->convertTo0to1 (v)); };
            auto run = [&] { float m = 0; for (int i = 0; i < 20; ++i) { juce::AudioBuffer<float> b (2, 512); for (int c = 0; c < 2; ++c) b.copyFrom (c, 0, source, c, 0, 512); p.processBlock (b, midi); m = b.getMagnitude (0, 512); } return m; };
            const float ref = source.getMagnitude (0, 512);
            set ("m_out", -24); CHECK (std::abs (run() - ref * juce::Decibels::decibelsToGain (-24.0f)) < 0.01f);
            set ("m_bypass", 1); CHECK (std::abs (run() - ref) < 1.0e-6f);
            set ("m_bypass", 0); set ("m_out", 0); CHECK (std::abs (run() - ref) < 0.01f);
        }
        p.play (true);
        float peak = 0;
        for (int i = 0; i < 60; ++i)
        {
            juce::AudioBuffer<float> block (2, 512); block.clear();
            p.processBlock (block, midi);
            peak = juce::jmax (peak, block.getMagnitude (0, 512));
        }
        CHECK (peak > 0.05f);
        CHECK (! p.isPlaying()); // selection finished
        CHECK (p.preview (Tape) && p.snapshot().edits.size() == 2);

        p.apvts.getParameter ("dly_fb")->setValueNotifyingHost (0.25f);
        const float fb = get (p.currentValues(), "dly_fb");
        juce::MemoryBlock state;
        p.getStateInformation (state);
        VocalDrawProProcessor q;
        q.prepareToPlay (SR, 512);
        q.setStateInformation (state.getData(), (int) state.getSize());
        CHECK (q.snapshot().edits.size() == 2);
        CHECK (diff (q.renderProcessed(), two, 0, 95744) == 0.0f);
        CHECK (std::abs (get (q.currentValues(), "dly_fb") - fb) < 1.0e-5f);
        q.setStateInformation ("garbage", 7);
        CHECK (q.snapshot().edits.size() == 2);

        const auto wav = juce::File::createTempFile (".wav");
        CHECK (p.exportWav (wav) && wav.getSize() > 95744 * 6);
        wav.deleteFile();

        p.selectAB (1); p.apvts.getParameter ("dly_fb")->setValueNotifyingHost (0.9f);
        p.selectAB (0); CHECK (std::abs (get (p.currentValues(), "dly_fb") - fb) < 1.0e-5f);

        p.clearAudio();
        CHECK (p.getProcessed()->getNumSamples() == 0);
        CHECK (p.undo() && p.getProcessed()->getNumSamples() == 95744);

        if (argc > 1) // UI screenshot
        {
            p.loadPreset (0);
            p.selection.set (30000, 58000);
            std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
            ed->setSize (1672, 941);
            auto* e = static_cast<VocalDrawProEditor*> (ed.get());
            for (int m = 0; m < numModules; ++m)
            {
                e->selectModule (m);
                const auto img = ed->createComponentSnapshot (ed->getLocalBounds());
                juce::File f (juce::String (argv[1]) + "/ui_" + juce::String (m) + ".png");
                f.deleteFile();
                juce::FileOutputStream os (f);
                juce::PNGImageFormat().writeImageToStream (img, os);
            }
        }
    }
    { // presets: factory coverage, save / rename / delete
        const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("vdp_presets_test");
        dir.deleteRecursively();
        PresetManager pm (dir);
        for (auto& c : PresetManager::categories())
            CHECK (std::any_of (pm.all().begin(), pm.all().end(), [&] (auto& x) { return x.category == c; }));
        auto v = defaultValues(); v.set ("dly_fb", 0.33f);
        const size_t n = pm.all().size();
        CHECK (pm.save ("Prueba", "Adlibs", v) && pm.all().size() == n + 1);
        CHECK (pm.rename (pm.indexOf ("Prueba"), "Otra") && pm.indexOf ("Otra") >= 0 && pm.indexOf ("Prueba") < 0);
        CHECK (std::abs (get (pm.all()[(size_t) pm.indexOf ("Otra")].values, "dly_fb") - 0.33f) < 1.0e-5f);
        CHECK (pm.remove (pm.indexOf ("Otra")) && pm.all().size() == n);
        CHECK (! pm.remove (0) && ! pm.save ("Llamada", "Adlibs", v));
        dir.deleteRecursively();
        if (argc > 2) // export factory presets as files
            for (auto& p : PresetManager::factoryPresets())
                CHECK (PresetManager::writeFile (juce::File (argv[2]).getChildFile (p.category).getChildFile (p.name.replaceCharacter ('/', '-') + ".vdpreset"), p));
    }
    std::cout << checks - failures << "/" << checks << " checks passed\n";
    return failures == 0 ? 0 : 1;
}
