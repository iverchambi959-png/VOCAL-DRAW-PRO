#pragma once
#include "UI/LookAndFeel.h"
#include "UI/WaveformEditor.h"

/** Laid out on a fixed 1672 x 941 canvas and scaled to the window size. */
class VocalDrawProEditor : public juce::AudioProcessorEditor,
                           private juce::ChangeListener, private juce::Timer
{
public:
    explicit VocalDrawProEditor (VocalDrawProProcessor&);
    ~VocalDrawProEditor() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colours::black); }
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;
    void selectModule (int);

private:
    static constexpr int W = 1672, H = 941;
    struct Knob : juce::Component
    {
        juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach;
        void resized() override { auto r = getLocalBounds(); label.setBounds (r.removeFromTop (22)); slider.setBounds (r); }
    };
    struct Canvas : juce::Component
    {
        VocalDrawProEditor& owner;
        explicit Canvas (VocalDrawProEditor& o) : owner (o) {}
        void paint (juce::Graphics& g) override { owner.paintCanvas (g); }
    };

    void paintCanvas (juce::Graphics&);
    void paintGraph (juce::Graphics&, juce::Rectangle<float>);
    void changeListenerCallback (juce::ChangeBroadcaster*) override { refresh(); }
    void timerCallback() override;
    void refresh();
    Knob* makeKnob (juce::OwnedArray<Knob>&, const char* id, juce::Colour, const juce::String& title);
    juce::TextButton* button (juce::TextButton&, const juce::String&, juce::Colour, std::function<void()>);
    void showMenu();
    void askName (const juce::String& title, const juce::String& initial, std::function<void (juce::String)>);
    void exportAudio();
    void message (const juce::String&);

    VocalDrawProProcessor& proc;
    vdp::NeonLookAndFeel look;
    Canvas canvas { *this };
    WaveformEditor wave;
    int module = vdp::Reverse;

    juce::ComboBox presetBox;
    juce::TextButton prevB, nextB, aB, bB, undoB, redoB, menuB, selectB, clearB, masterB,
                     applySelB, applyAllB, previewB, exportB, recB, stopB, playB, playSelB, loopB, syncB, bypassB;
    juce::TextButton moduleB[7];
    juce::ToggleButton power[6];
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> powerAttach[6], bypassAttach;

    // central panel (rebuilt per module)
    juce::OwnedArray<Knob> panelKnobs, rackKnobs;
    juce::OwnedArray<juce::ComboBox> panelCombos;
    juce::OwnedArray<juce::Label> panelLabels;
    juce::OwnedArray<juce::ToggleButton> panelToggles;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> comboAttach;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> toggleAttach;

    juce::String status;
    int statusTicks = 0;
    std::unique_ptr<juce::FileChooser> chooser;
    std::unique_ptr<juce::AlertWindow> dialog;
};
