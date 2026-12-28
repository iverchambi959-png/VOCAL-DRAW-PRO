#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace vdp;

VocalDrawProProcessor::VocalDrawProProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    for (auto& s : paramSpecs()) raw.push_back (apvts.getRawParameterValue (s.id));
    abValues[0] = abValues[1] = currentValues();
    lastEnabled = enabledModules();
    startTimerHz (15);
}

bool VocalDrawProProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    return out == l.getMainInputChannelSet()
        && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

void VocalDrawProProcessor::prepareToPlay (double sr, int block)
{
    if (capture.isRecording()) stop();
    hostRate = sr;
    const int chans = juce::jmax (1, getTotalNumOutputChannels());
    capture.prepare (sr, chans);
    master.prepare (sr, block, chans);
    scratch.setSize (chans, juce::jmax (block, 8192));
    playing = false;
    const juce::ScopedLock sl (sessionLock);
    if (history.current().source != nullptr) rebuild(); // resample playback to the new rate
}

void VocalDrawProProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples(), chans = juce::jmin (buffer.getNumChannels(), scratch.getNumChannels());

    bool hostPlaying = false;
    juce::int64 hostSample = -1;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = *b;
            hostPlaying = pos->getIsPlaying();
            if (auto t = pos->getTimeInSamples()) if (hostPlaying) hostSample = *t;
        }

    inputLevel = juce::jmax (buffer.getMagnitude (0, n), inputLevel.load() * 0.85f);
    capture.push (buffer, hostSample);

    // Values in paramSpecs order -> master settings without touching the heap.
    MasterSettings m;
    bool bypass = false;
    const auto& specs = paramSpecs();
    size_t i = 0;
    while (std::strcmp (specs[i].id, "m_in") != 0) ++i;
    auto next = [&] { return raw[i++]->load(); };
    m.in = next(); m.out = next(); m.mix = next(); bypass = next() > 0.5f;
    m.eqOn = next() > 0.5f; m.eqLow = next(); m.eqMid = next(); m.eqHigh = next();
    m.rvOn = next() > 0.5f; m.rvMix = next(); m.rvSize = next();
    m.dlOn = next() > 0.5f; m.dlMix = next(); m.dlTime = next(); m.dlFb = next();
    m.cpOn = next() > 0.5f; m.cpThr = next(); m.cpRatio = next();
    m.lmOn = next() > 0.5f; m.ceiling = next();

    const bool sync = hostSync.load() && hostSample >= 0 && ! capture.isRecording();
    const bool wantPlay = (playing.load() || sync) && ! capture.isRecording();
    if (restart.exchange (false)) { position = playStart.load() * hostRate / captureRate.load(); playGain = 0; }

    if (wantPlay || playGain > 0.0f)
    {
        buffers.withPlayback ([&] (AudioBufferManager::Playback& pb)
        {
            const auto& src = bypass ? pb.original : pb.processed; // already at host rate
            const double ratio = hostRate / captureRate.load();
            const int len = src.getNumSamples();
            const int from = sync ? 0 : juce::jlimit (0, len, (int) (playStart.load() * ratio));
            const int to = sync ? len : juce::jlimit (0, len, (int) (playEnd.load() * ratio));
            if (to <= from) { playing = false; return; }
            const float step = 1.0f / (float) (0.004 * hostRate);
            int pos = sync ? (int) juce::jlimit ((juce::int64) -n, (juce::int64) len, hostSample - (juce::int64) (anchor.load() * ratio))
                           : (int) position;
            for (int s = 0; s < n; ++s)
            {
                bool active = wantPlay && pos >= from && pos < to;
                if (! sync && wantPlay && pos >= to)
                {
                    if (loop.load()) { pos = from; playGain = 0; active = true; }
                    else { playing = false; active = false; }
                }
                const bool fadingOut = ! active || (! sync && pos > to - (int) (1.0f / step));
                playGain = juce::jlimit (0.0f, 1.0f, playGain + (fadingOut ? -step : step));
                const bool inside = pos >= 0 && pos < len;
                for (int c = 0; c < chans; ++c)
                {
                    const float live = sync && ! active ? buffer.getSample (c, s) : 0.0f;
                    const float played = inside ? src.getSample (juce::jmin (c, src.getNumChannels() - 1), pos) : 0.0f;
                    buffer.setSample (c, s, sync && ! inside ? live : played * playGain);
                }
                ++pos;
            }
            position = pos;
            playhead = juce::jlimit (0, len, pos) / ratio;
        });
    }

    if (! bypass) master.process (buffer, m);
    outputLevel = juce::jmax (buffer.getMagnitude (0, n), outputLevel.load() * 0.85f);
}

// ---------------------------------------------------------------- editing
std::array<bool, numModules> VocalDrawProProcessor::enabledModules() const
{
    std::array<bool, numModules> on {};
    for (int m = 0; m < Master; ++m)
        on[(size_t) m] = apvts.getRawParameterValue (juce::String (modulePrefix (m)) + "_on")->load() > 0.5f;
    return on;
}

void VocalDrawProProcessor::publish (const juce::AudioBuffer<float>& processed, const Snapshot& s)
{
    auto pb = std::make_unique<AudioBufferManager::Playback>();
    pb->processed = AudioBufferManager::resample (processed, s.sampleRate, hostRate);
    if (s.source != nullptr)
        pb->original = AudioBufferManager::resample (*s.source, s.sampleRate, hostRate);
    captureRate = s.sampleRate;
    buffers.publish (std::move (pb));
}

juce::AudioBuffer<float> VocalDrawProProcessor::renderProcessed() const
{
    const juce::ScopedLock sl (sessionLock);
    const auto& s = history.current();
    if (s.source == nullptr) return {};
    return EffectProcessor::renderAll (*s.source, s.edits, s.sampleRate, enabledModules());
}

void VocalDrawProProcessor::rebuild()
{
    auto audio = renderProcessed();
    const auto s = history.current();
    publish (audio, s);
    previewing = false;
    processedView = std::make_shared<const juce::AudioBuffer<float>> (std::move (audio));
    selection.setTotalLength (processedView->getNumSamples());
    sendChangeMessage();
}

void VocalDrawProProcessor::record()
{
    playing = false;
    capture.start();
    sendChangeMessage();
}

void VocalDrawProProcessor::stop()
{
    playing = false;
    if (capture.isRecording() || capture.getLength() > 0)
    {
        const auto hostAnchor = capture.getHostAnchor();
        auto audio = capture.stop();
        if (audio.getNumSamples() > 0)
        {
            anchor = hostAnchor;
            loadAudio (std::move (audio), capture.getSampleRate());
            return;
        }
    }
    sendChangeMessage();
}

void VocalDrawProProcessor::loadAudio (juce::AudioBuffer<float> audio, double sr)
{
    const juce::ScopedLock sl (sessionLock);
    history.push ({ std::make_shared<const juce::AudioBuffer<float>> (std::move (audio)), sr, {} });
    selection.clear();
    rebuild();
}

void VocalDrawProProcessor::play (bool selectionOnly)
{
    if (capture.isRecording()) stop();
    if (processedView == nullptr || processedView->getNumSamples() == 0) return;
    if (auto s = snapshot(); s.source != nullptr) publish (*processedView, s); // drop any preview
    const bool useSel = selectionOnly && selection.isValid();
    playStart = useSel ? selection.getStart() : 0;
    playEnd = useSel ? selection.getEnd() : processedView->getNumSamples();
    restart = true;
    playing = true;
    sendChangeMessage();
}

void VocalDrawProProcessor::clearAudio()
{
    playing = false;
    if (capture.isRecording()) capture.stop();
    const juce::ScopedLock sl (sessionLock);
    history.push ({ nullptr, hostRate, {} });
    selection.clear();
    rebuild();
}

Edit VocalDrawProProcessor::makeEdit (int module, int start, int end) const
{
    Edit e { module, start, end, bpm.load(), {} };
    const auto all = currentValues();
    for (auto& s : paramSpecs())
        if (s.module == module) e.params.set (s.id, all[s.id]);
    return e;
}

bool VocalDrawProProcessor::applyEffect (int module, bool toAll)
{
    const juce::ScopedLock sl (sessionLock);
    auto s = history.current();
    if (module < 0 || module >= Master || s.source == nullptr || ! enabledModules()[(size_t) module]) return false;
    const int start = toAll ? 0 : selection.getStart();
    const int end = toAll ? s.source->getNumSamples() : selection.getEnd();
    if (end - start < 16) return false;
    s.edits.push_back (makeEdit (module, start, end));
    history.push (std::move (s));
    rebuild();
    return true;
}

bool VocalDrawProProcessor::preview (int module)
{
    if (module < 0 || module >= Master || processedView == nullptr || ! selection.isValid()) return false;
    juce::AudioBuffer<float> temp;
    temp.makeCopyOf (*processedView);
    const auto s = snapshot();
    EffectProcessor::apply (temp, makeEdit (module, selection.getStart(), selection.getEnd()), s.sampleRate);
    publish (temp, s);
    previewing = true;
    playStart = selection.getStart();
    // include up to 2 s after the selection so echoes are audible
    playEnd = juce::jmin (temp.getNumSamples(), selection.getEnd() + (module == Delay ? (int) (2 * s.sampleRate) : 0));
    restart = true;
    playing = true;
    sendChangeMessage();
    return true;
}

bool VocalDrawProProcessor::undo()
{
    const juce::ScopedLock sl (sessionLock);
    if (! history.undo()) return false;
    playing = false; rebuild(); return true;
}
bool VocalDrawProProcessor::redo()
{
    const juce::ScopedLock sl (sessionLock);
    if (! history.redo()) return false;
    playing = false; rebuild(); return true;
}

bool VocalDrawProProcessor::exportWav (const juce::File& file)
{
    auto audio = renderProcessed();
    const double sr = snapshot().sampleRate;
    if (audio.getNumSamples() == 0) return false;
    const auto values = currentValues();
    if (get (values, "m_bypass") < 0.5f)
    {
        GlobalFXProcessor offline;
        offline.prepare (sr, 512, audio.getNumChannels());
        offline.process (audio, MasterSettings::from (values));
    }
    file.deleteFile();
    auto stream = file.createOutputStream();
    if (stream == nullptr) return false;
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatWriter> writer (wav.createWriterFor (stream.get(), sr,
        (unsigned) audio.getNumChannels(), 24, {}, 0));
    if (writer == nullptr) return false;
    stream.release();
    return writer->writeFromAudioSampleBuffer (audio, 0, audio.getNumSamples());
}

void VocalDrawProProcessor::timerCallback()
{
    // capture buffer filled up
    if (! capture.isRecording() && capture.getLength() > 0) stop();
    if (previewing && ! playing.load()) // put the committed audio back
    {
        previewing = false;
        const juce::ScopedLock sl (sessionLock);
        if (processedView != nullptr) publish (*processedView, history.current());
    }
    // per-effect bypass re-renders the edit list
    const auto on = enabledModules();
    if (on != lastEnabled)
    {
        lastEnabled = on;
        const juce::ScopedLock sl (sessionLock);
        if (history.current().source != nullptr) rebuild();
    }
}

// ---------------------------------------------------------------- presets, A/B
ParamValues VocalDrawProProcessor::currentValues() const
{
    ParamValues v;
    const auto& specs = paramSpecs();
    for (size_t i = 0; i < specs.size(); ++i) v.set (specs[i].id, raw[i]->load());
    return v;
}

void VocalDrawProProcessor::setValues (const ParamValues& v)
{
    for (auto& s : paramSpecs())
        if (auto* p = apvts.getParameter (s.id))
            if (v.contains (s.id))
                p->setValueNotifyingHost (p->convertTo0to1 (get (v, s.id)));
}

void VocalDrawProProcessor::loadPreset (int index)
{
    const auto& all = presets.all();
    if (all.empty()) return;
    currentPreset = (index + (int) all.size()) % (int) all.size();
    setValues (all[(size_t) currentPreset].values);
    sendChangeMessage();
}

void VocalDrawProProcessor::selectAB (int slot)
{
    if (slot == abSlot) return;
    abValues[abSlot] = currentValues();
    abSlot = slot;
    setValues (abValues[abSlot]);
    sendChangeMessage();
}

// ---------------------------------------------------------------- state
namespace
{
juce::ValueTree editToTree (const Edit& e)
{
    juce::ValueTree t ("E");
    t.setProperty ("module", e.module, nullptr).setProperty ("start", e.start, nullptr)
     .setProperty ("end", e.end, nullptr).setProperty ("bpm", e.bpm, nullptr);
    for (auto& nv : e.params) t.setProperty (nv.name, nv.value, nullptr);
    return t;
}
}

void VocalDrawProProcessor::getStateInformation (juce::MemoryBlock& block)
{
    const juce::ScopedLock sl (sessionLock);
    juce::ValueTree root ("VDP");
    root.setProperty ("version", 1, nullptr)
        .setProperty ("sync", hostSync.load(), nullptr).setProperty ("loop", loop.load(), nullptr)
        .setProperty ("anchor", (juce::int64) anchor.load(), nullptr).setProperty ("preset", currentPreset, nullptr);
    root.appendChild (apvts.copyState(), nullptr);

    const auto& s = history.current();
    if (s.source != nullptr)
    {
        juce::MemoryBlock pcm;
        {
            juce::MemoryOutputStream mo (pcm, false);
            juce::GZIPCompressorOutputStream gz (mo, 3);
            for (int c = 0; c < s.source->getNumChannels(); ++c)
                gz.write (s.source->getReadPointer (c), sizeof (float) * (size_t) s.source->getNumSamples());
        }
        juce::ValueTree a ("AUDIO");
        a.setProperty ("rate", s.sampleRate, nullptr).setProperty ("channels", s.source->getNumChannels(), nullptr)
         .setProperty ("samples", s.source->getNumSamples(), nullptr).setProperty ("data", pcm, nullptr);
        for (auto& e : s.edits) a.appendChild (editToTree (e), nullptr);
        root.appendChild (a, nullptr);
    }
    juce::MemoryOutputStream out (block, false);
    root.writeToStream (out);
}

void VocalDrawProProcessor::setStateInformation (const void* data, int size)
{
    auto root = juce::ValueTree::readFromData (data, (size_t) size);
    if (! root.hasType ("VDP")) return;
    const juce::ScopedLock sl (sessionLock);
    playing = false;
    if (auto params = root.getChildWithName ("PARAMS"); params.isValid()) apvts.replaceState (params);
    hostSync = (bool) root["sync"];
    loop = (bool) root["loop"];
    anchor = (juce::int64) root["anchor"];
    currentPreset = juce::jlimit (0, juce::jmax (0, (int) presets.all().size() - 1), (int) root["preset"]);

    Snapshot s;
    s.sampleRate = hostRate;
    if (auto a = root.getChildWithName ("AUDIO"); a.isValid())
    {
        const int chans = a["channels"], samples = a["samples"];
        auto* pcm = a["data"].getBinaryData();
        if (pcm != nullptr && chans >= 1 && chans <= 2 && samples > 0 && samples <= 192000 * 60)
        {
            auto audio = std::make_shared<juce::AudioBuffer<float>> (chans, samples);
            juce::MemoryInputStream mi (*pcm, false);
            juce::GZIPDecompressorInputStream gz (mi);
            bool ok = true;
            const int bytes = (int) sizeof (float) * samples;
            for (int c = 0; c < chans; ++c) ok = ok && gz.read (audio->getWritePointer (c), bytes) == bytes;
            if (ok)
            {
                s.source = audio;
                s.sampleRate = a["rate"];
                for (auto t : a)
                {
                    Edit e { t["module"], t["start"], t["end"], t["bpm"], {} };
                    if (e.module < 0 || e.module >= Master) continue;
                    for (auto& spec : paramSpecs())
                        if (spec.module == e.module) e.params.set (spec.id, t.getProperty (spec.id, spec.def));
                    s.edits.push_back (e);
                }
            }
        }
    }
    history.reset (std::move (s));
    lastEnabled = enabledModules();
    selection.clear();
    abValues[0] = abValues[1] = currentValues();
    rebuild();
}

juce::AudioProcessorEditor* VocalDrawProProcessor::createEditor() { return new VocalDrawProEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VocalDrawProProcessor(); }
