#include "WaveformEditor.h"
#include "LookAndFeel.h"

using namespace vdp;

int WaveformEditor::length() const
{
    auto a = proc.getProcessed();
    return a != nullptr ? a->getNumSamples() : 0;
}
void WaveformEditor::clampView() { viewStart = juce::jlimit (0.0, juce::jmax (0.0, length() * (1.0 - 1.0 / zoom)), viewStart); }
int WaveformEditor::toSample (float x) const
{
    const auto r = plot();
    return juce::jlimit (0, length(), (int) (viewStart + (x - r.getX()) / r.getWidth() * length() / zoom));
}
float WaveformEditor::toX (double s) const
{
    const auto r = plot();
    return r.getX() + (float) ((s - viewStart) / juce::jmax (1.0, length() / zoom)) * r.getWidth();
}

void WaveformEditor::paint (juce::Graphics& g)
{
    clampView();
    const auto r = plot();
    drawPanel (g, getLocalBounds().toFloat().reduced (1.0f), juce::Colour (0xff33335a));
    g.setFont (NeonLookAndFeel::font (17.0f));
    for (int db = 0; db >= -24; db -= 6)
    {
        const float y = r.getY() + 20.0f + (r.getHeight() - 40.0f) * (float) -db / 24.0f;
        g.setColour (juce::Colours::white.withAlpha (0.75f));
        g.drawText (db == 0 ? "0 dB" : juce::String (db), 8, (int) y - 10, 54, 20, juce::Justification::centredLeft);
    }
    g.setColour (juce::Colour (0xff070711));
    g.fillRect (r);

    auto audio = proc.getProcessed();
    const int n = length();
    if (proc.isRecording() || n == 0)
    {
        g.setColour (proc.isRecording() ? juce::Colour (0xffff4060) : juce::Colours::grey);
        g.setFont (NeonLookAndFeel::font (24.0f, true));
        g.drawText (proc.isRecording() ? juce::String::fromUTF8 ("GRABANDO… pulsa Stop para terminar (máx. 60 s)")
                                       : juce::String::fromUTF8 ("Pulsa Record y reproduce la voz en Ableton"),
                    r, juce::Justification::centred);
        return;
    }

    const auto snap = proc.snapshot();
    const double sr = snap.sampleRate, visible = n / zoom / sr;
    double tick = 0.1;
    for (double t : { 0.1, 0.25, 0.5, 1.0, 2.0, 5.0, 10.0 }) { tick = t; if (visible / t <= 9) break; }
    g.setFont (NeonLookAndFeel::font (17.0f));
    for (double t = std::ceil (viewStart / sr / tick) * tick; t <= (viewStart / sr) + visible; t += tick)
    {
        const float x = toX (t * sr);
        g.setColour (juce::Colour (0xff1c1c34));
        g.drawVerticalLine ((int) x, r.getY(), r.getBottom());
        g.setColour (juce::Colours::white.withAlpha (0.8f));
        const int mins = (int) t / 60;
        const double secs = t - mins * 60;
        g.drawText (juce::String (mins) + ":" + (secs < 10 ? "0" : "") + juce::String (secs, tick < 1 ? 2 : 0),
                    (int) x + 4, 10, 70, 20, juce::Justification::centredLeft);
    }

    const int s0 = proc.selection.getStart(), s1 = proc.selection.getEnd();
    const auto colour = moduleColour (activeModule);
    auto selRect = juce::Rectangle<float>::leftTopRightBottom (toX (s0), r.getY(), toX (s1), r.getBottom()).getIntersection (r);
    if (proc.selection.isValid()) { g.setColour (colour.withAlpha (0.28f)); g.fillRect (selRect); }

    const double perPixel = n / zoom / r.getWidth();
    for (int px = 0; px < (int) r.getWidth(); ++px)
    {
        const int a = (int) (viewStart + px * perPixel);
        const int count = juce::jmin (n - a, juce::jmax (1, (int) std::ceil (perPixel)));
        if (a < 0 || count <= 0) continue;
        const auto range = audio->findMinMax (0, a, count);
        const float peak = juce::jmin (1.0f, juce::jmax (std::abs (range.getStart()), std::abs (range.getEnd())));
        const float h = juce::jmax (0.5f, peak * (r.getHeight() * 0.5f - 4.0f));
        g.setColour (proc.selection.isValid() && a >= s0 && a < s1 ? colour.brighter (0.5f) : juce::Colour (0xff8ea2ff));
        g.drawVerticalLine ((int) r.getX() + px, r.getCentreY() - h, r.getCentreY() + h);
    }

    // committed edits, one marker row each
    int row = 0;
    for (auto& e : snap.edits)
    {
        const float a = juce::jmax (r.getX(), toX (e.start)), b = juce::jmin (r.getRight(), toX (e.end));
        if (b <= a) continue;
        g.setColour (moduleColour (e.module).withAlpha (0.9f));
        g.fillRect (a, r.getBottom() - 4.0f - (float) (row++ % 6) * 6.0f, b - a, 4.0f);
    }

    if (proc.selection.isValid())
    {
        for (int s : { s0, s1 })
        {
            const float x = toX (s);
            if (x < r.getX() - 1 || x > r.getRight() + 1) continue;
            g.setColour (colour);
            g.fillRect (x - 1.5f, r.getY(), 3.0f, r.getHeight());
            g.setColour (juce::Colours::white);
            g.fillRect (x - 6.0f, r.getY() - 2.0f, 12.0f, 12.0f);
            g.fillRect (x - 6.0f, r.getBottom() - 10.0f, 12.0f, 12.0f);
        }
        const auto label = juce::String (moduleName (activeModule)) + "  " + juce::String ((s1 - s0) / sr, 2) + " s";
        auto tag = juce::Rectangle<float> (170, 30).withCentre ({ juce::jlimit (r.getX() + 85, r.getRight() - 85, selRect.getCentreX()), 22.0f });
        drawPanel (g, tag, colour, 8.0f);
        g.setColour (juce::Colours::white);
        g.drawText (label, tag, juce::Justification::centred);
    }
    if (proc.isPlaying() || proc.hostSync.load())
    {
        const float x = toX (proc.getPlayheadSample());
        if (x >= r.getX() && x <= r.getRight()) { g.setColour (juce::Colours::white); g.fillRect (x, r.getY(), 1.5f, r.getHeight()); }
    }
}

void WaveformEditor::mouseDown (const juce::MouseEvent& e)
{
    if (length() == 0) return;
    const float x = e.position.x;
    const auto& sel = proc.selection;
    if (sel.isValid() && std::abs (x - toX (sel.getStart())) < 10)    anchorSample = sel.getEnd();
    else if (sel.isValid() && std::abs (x - toX (sel.getEnd())) < 10) anchorSample = sel.getStart();
    else if (e.mods.isShiftDown() && sel.isValid())
        anchorSample = toSample (x) < sel.getStart() ? sel.getEnd() : sel.getStart();
    else anchorSample = toSample (x);
    mouseDrag (e);
}
void WaveformEditor::mouseDrag (const juce::MouseEvent& e)
{
    if (length() == 0) return;
    proc.selection.set (anchorSample, toSample (e.position.x));
    if (onSelectionChanged) onSelectionChanged();
    repaint();
}
void WaveformEditor::mouseMove (const juce::MouseEvent& e)
{
    const auto& sel = proc.selection;
    const bool edge = sel.isValid() && (std::abs (e.position.x - toX (sel.getStart())) < 10 || std::abs (e.position.x - toX (sel.getEnd())) < 10);
    setMouseCursor (edge ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::IBeamCursor);
}
void WaveformEditor::mouseDoubleClick (const juce::MouseEvent&)
{
    proc.selection.selectAll();
    if (onSelectionChanged) onSelectionChanged();
    repaint();
}
void WaveformEditor::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (length() == 0) return;
    if (e.mods.isShiftDown() || std::abs (w.deltaX) > std::abs (w.deltaY))
        viewStart -= (w.deltaX + w.deltaY) * length() / zoom * 0.5;
    else
    {
        const int under = toSample (e.position.x);
        const double frac = (under - viewStart) / (length() / zoom);
        zoom = juce::jlimit (1.0, 64.0, zoom * (w.deltaY > 0 ? 1.25 : 0.8));
        viewStart = under - frac * length() / zoom;
    }
    clampView();
    repaint();
}
