#include "PluginEditor.h"

using namespace vdp;
static juce::String u8s (const char* s) { return juce::String::fromUTF8 (s); }
static const int rackModules[6] { Delay, Stutter, Tape, Demon, Doubler, Phone };

static const ParamSpec* findSpec (const char* id)
{
    for (auto& s : paramSpecs()) if (std::strcmp (s.id, id) == 0) return &s;
    return nullptr;
}

VocalDrawProEditor::VocalDrawProEditor (VocalDrawProProcessor& p)
    : AudioProcessorEditor (p), proc (p), wave (p)
{
    setLookAndFeel (&look);
    addAndMakeVisible (canvas);
    canvas.setSize (W, H);
    const juce::Colour violet (0xffb44bff), blue (0xff2f9bff);

    canvas.addAndMakeVisible (presetBox);
    presetBox.setBounds (758, 20, 264, 44);
    presetBox.onChange = [this] { if (presetBox.getSelectedId() > 0 && presetBox.getSelectedId() - 1 != proc.currentPreset) proc.loadPreset (presetBox.getSelectedId() - 1); };

    button (prevB, "<", violet, [this] { proc.loadPreset (proc.currentPreset - 1); })->setBounds (1032, 18, 46, 48);
    button (nextB, ">", violet, [this] { proc.loadPreset (proc.currentPreset + 1); })->setBounds (1078, 18, 46, 48);
    button (aB, "A", juce::Colour (0xff22b8ff), [this] { proc.selectAB (0); })->setBounds (1160, 17, 56, 50);
    button (bB, "B", juce::Colour (0xff22b8ff), [this] { proc.selectAB (1); })->setBounds (1216, 17, 56, 50);
    button (undoB, "Undo", violet, [this] { proc.undo(); })->setBounds (1300, 17, 114, 50);
    button (redoB, "Redo", violet, [this] { proc.redo(); })->setBounds (1426, 17, 110, 50);
    button (menuB, u8s ("Menú ▾"), violet, [this] { showMenu(); })->setBounds (1550, 17, 104, 50);

    button (selectB, "Seleccionar", violet, [this] { proc.selection.selectAll(); wave.repaint(); })->setBounds (12, 90, 194, 60);
    static const char* names[] { "Delay", "Reverse", "Stutter", "Tape", "Demon", "Doubler", "Phone" };
    static const int xs[] { 222, 398, 584, 763, 939, 1119, 1299 };
    for (int m = 0; m < 7; ++m)
        button (moduleB[m], names[m], moduleColour (m), [this, m] { selectModule (m); })->setBounds (xs[m], 90, 166, 60);
    button (clearB, "Limpiar", violet, [this] { proc.clearAudio(); })->setBounds (1504, 90, 152, 60);

    canvas.addAndMakeVisible (wave);
    wave.setBounds (8, 160, 1656, 256);
    wave.onSelectionChanged = [this] { repaint(); };

    // master box
    auto* in = makeKnob (rackKnobs, "m_in", blue, "Input");
    auto* out = makeKnob (rackKnobs, "m_out", blue, "Output");
    auto* mix = makeKnob (rackKnobs, "m_mix", juce::Colour (0xff22d3ee), "Mix General");
    in->setBounds (18, 708, 110, 140);
    out->setBounds (134, 708, 110, 140);
    mix->setBounds (290, 700, 134, 150);
    button (masterB, "Master FX", blue, [this] { selectModule (Master); })->setBounds (130, 674, 132, 34);

    // bottom rack
    static const char* ids[6][3] { { "dly_div", "dly_fb", "dly_mix" }, { "stt_rate", "stt_repeats", "stt_build" },
        { "tp_speed", "tp_curve", nullptr }, { "dm_pitch", "dm_formant", nullptr },
        { "dbl_detune", "dbl_width", nullptr }, { "ph_locut", "ph_hicut", nullptr } };
    for (int i = 0; i < 6; ++i)
    {
        const int m = rackModules[i], x = 454 + i * 203;
        auto& t = power[i];
        canvas.addAndMakeVisible (t);
        t.setButtonText (moduleName (m));
        t.setColour (juce::ToggleButton::tickColourId, moduleColour (m));
        t.setBounds (x + 12, 676, 170, 34);
        powerAttach[i] = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, juce::String (modulePrefix (m)) + "_on", t);
        const int count = ids[i][2] != nullptr ? 3 : 2;
        for (int k = 0; k < count; ++k)
        {
            const auto* spec = findSpec (ids[i][k]);
            auto* knob = makeKnob (rackKnobs, ids[i][k], moduleColour (m), spec->name);
            const int w = count == 3 ? 63 : 90;
            knob->label.setFont (NeonLookAndFeel::font (14.0f));
            knob->slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, w, 20);
            knob->setBounds (x + (count == 3 ? 3 : 6) + k * (count == 3 ? 64 : 94), 718, w, 130);
        }
    }

    button (recB, u8s ("● Record"), juce::Colour (0xffff4060), [this] { proc.record(); })->setBounds (14, 874, 112, 52);
    button (stopB, u8s ("■ Stop"), violet, [this] { proc.stop(); })->setBounds (128, 874, 92, 52);
    button (playB, u8s ("▶ Play"), juce::Colour (0xff3ee66a), [this] { proc.play (false); })->setBounds (222, 874, 92, 52);
    button (playSelB, u8s ("▶ Selección"), juce::Colour (0xff3ee66a), [this] { proc.play (true); })->setBounds (316, 874, 128, 52);
    button (loopB, "Loop", violet, [this] { proc.loop = ! proc.loop.load(); refresh(); })->setBounds (446, 874, 74, 52);
    button (syncB, "Sync DAW", blue, [this] { proc.hostSync = ! proc.hostSync.load(); refresh(); })->setBounds (522, 874, 114, 52);
    button (applySelB, u8s ("✔ Aplicar a la Selección"), violet, [this]
        { if (! proc.applyEffect (module, false)) message (u8s ("Selecciona un fragmento y activa el efecto")); })->setBounds (652, 874, 256, 52);
    button (applyAllB, "Aplicar a Todo", violet, [this]
        { if (! proc.applyEffect (module, true)) message (u8s ("Graba audio y activa el efecto")); })->setBounds (914, 874, 176, 52);
    button (previewB, "Preview", violet, [this]
        { if (! proc.preview (module)) message (u8s ("Selecciona un fragmento primero")); })->setBounds (1094, 874, 108, 52);
    button (exportB, "Exportar", violet, [this] { exportAudio(); })->setBounds (1206, 874, 108, 52);
    button (bypassB, "Bypass", juce::Colour (0xffffd92e), [] {})->setBounds (1318, 874, 92, 52);
    bypassB.setClickingTogglesState (true);
    bypassAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "m_bypass", bypassB);

    proc.addChangeListener (this);
    selectModule (module);
    setWantsKeyboardFocus (true);
    setResizable (true, true);
    setResizeLimits (836, 471, 2508, 1412);
    getConstrainer()->setFixedAspectRatio ((double) W / H);
    setSize (1254, 706);
    startTimerHz (30);
}

VocalDrawProEditor::~VocalDrawProEditor()
{
    proc.removeChangeListener (this);
    dialog.reset();
    setLookAndFeel (nullptr);
}

void VocalDrawProEditor::resized()
{
    canvas.setTransform (juce::AffineTransform::scale ((float) getWidth() / W, (float) getHeight() / H));
}

juce::TextButton* VocalDrawProEditor::button (juce::TextButton& b, const juce::String& text, juce::Colour c, std::function<void()> fn)
{
    b.setButtonText (text);
    b.setColour (juce::TextButton::buttonOnColourId, c);
    b.onClick = std::move (fn);
    canvas.addAndMakeVisible (b);
    return &b;
}

VocalDrawProEditor::Knob* VocalDrawProEditor::makeKnob (juce::OwnedArray<Knob>& owner, const char* id, juce::Colour c, const juce::String& title)
{
    auto* k = owner.add (new Knob());
    k->label.setText (title, juce::dontSendNotification);
    k->label.setJustificationType (juce::Justification::centred);
    k->label.setFont (NeonLookAndFeel::font (17.0f));
    k->slider.setColour (juce::Slider::rotarySliderFillColourId, c);
    k->slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    k->slider.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
    k->slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 90, 24);
    k->addAndMakeVisible (k->label);
    k->addAndMakeVisible (k->slider);
    canvas.addAndMakeVisible (k);
    k->attach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, k->slider);
    const auto* spec = findSpec (id);
    if (spec->type == 'c')
    {
        const auto choices = juce::StringArray::fromTokens (spec->choices, "|", "");
        k->slider.textFromValueFunction = [choices] (double v) { return choices[juce::roundToInt (v)]; };
    }
    else k->slider.textFromValueFunction = [spec] (double v) { return formatValue (*spec, (float) v); };
    k->slider.setDoubleClickReturnValue (true, spec->def);
    k->slider.updateText();
    return k;
}

void VocalDrawProEditor::selectModule (int m)
{
    module = m;
    if (m != Master) wave.activeModule = m;
    comboAttach.clear(); toggleAttach.clear();
    panelKnobs.clear(); panelCombos.clear(); panelLabels.clear(); panelToggles.clear();
    const auto colour = moduleColour (m);

    std::vector<const ParamSpec*> knobs, combos, toggles;
    for (auto& s : paramSpecs())
    {
        const juce::String id (s.id);
        if (s.module != m || id.endsWith ("_on") && m != Master) continue;
        if (m == Master && (id == "m_in" || id == "m_out" || id == "m_mix" || id == "m_bypass")) continue;
        (s.type == 'f' ? knobs : s.type == 'c' ? combos : toggles).push_back (&s);
    }
    const bool graph = m == Reverse || m == Tape || m == Stutter || m == Delay;
    const int columns = (int) (combos.size() + toggles.size() + 1) / 2;
    const int available = m == Master ? 1620 : 1620 - columns * 190 - (graph ? 340 : 0);
    const int kw = juce::jmin (150, available / juce::jmax (1, (int) knobs.size()));
    int x = 24;
    for (auto* s : knobs)
    {
        auto* k = makeKnob (panelKnobs, s->id, colour, s->name);
        k->slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, juce::jmin (90, kw), 24);
        if (m == Master) k->setBounds (x, 524, kw, 134);
        else k->setBounds (x, 494, kw, 160);
        x += kw;
    }
    if (m == Master)
    {
        static const struct { const char* id; int after; } groups[] { {"m_eq_on",0}, {"m_rv_on",3}, {"m_dl_on",5}, {"m_cp_on",8}, {"m_lm_on",10} };
        for (auto& gr : groups)
        {
            auto* t = panelToggles.add (new juce::ToggleButton (findSpec (gr.id)->name));
            t->setColour (juce::ToggleButton::tickColourId, colour);
            canvas.addAndMakeVisible (t);
            t->setBounds (24 + gr.after * kw + 8, 488, 130, 32);
            toggleAttach.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, gr.id, *t));
        }
    }
    else
    {
        int i = 0;
        const int cx = 24 + available + 10;
        auto place = [&] { juce::Point<int> pt (cx + (i / 2) * 190, 506 + (i % 2) * 72); ++i; return pt; };
        for (auto* s : combos)
        {
            const auto pt = place();
            auto* l = panelLabels.add (new juce::Label ({}, s->name));
            auto* c = panelCombos.add (new juce::ComboBox());
            canvas.addAndMakeVisible (l); canvas.addAndMakeVisible (c);
            l->setBounds (pt.x, pt.y - 10, 174, 22);
            c->setBounds (pt.x, pt.y + 14, 174, 38);
            c->addItemList (juce::StringArray::fromTokens (s->choices, "|", ""), 1);
            comboAttach.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, s->id, *c));
        }
        for (auto* s : toggles)
        {
            const auto pt = place();
            auto* t = panelToggles.add (new juce::ToggleButton (s->name));
            t->setColour (juce::ToggleButton::tickColourId, colour);
            canvas.addAndMakeVisible (t);
            t->setBounds (pt.x, pt.y + 12, 180, 36);
            toggleAttach.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, s->id, *t));
        }
    }
    refresh();
}

void VocalDrawProEditor::refresh()
{
    presetBox.clear (juce::dontSendNotification);
    const auto& all = proc.presets.all();
    for (auto& category : PresetManager::categories())
    {
        presetBox.addSectionHeading (category);
        for (size_t i = 0; i < all.size(); ++i)
            if (all[i].category == category) presetBox.addItem (all[i].name, (int) i + 1);
    }
    presetBox.setSelectedId (proc.currentPreset + 1, juce::dontSendNotification);
    for (int m = 0; m < 7; ++m) moduleB[m].setToggleState (module == m, juce::dontSendNotification);
    masterB.setToggleState (module == Master, juce::dontSendNotification);
    aB.setToggleState (proc.getABSlot() == 0, juce::dontSendNotification);
    bB.setToggleState (proc.getABSlot() == 1, juce::dontSendNotification);
    loopB.setToggleState (proc.loop.load(), juce::dontSendNotification);
    syncB.setToggleState (proc.hostSync.load(), juce::dontSendNotification);
    recB.setToggleState (proc.isRecording(), juce::dontSendNotification);
    undoB.setEnabled (proc.canUndo());
    redoB.setEnabled (proc.canRedo());
    applySelB.setEnabled (module != Master);
    applyAllB.setEnabled (module != Master);
    previewB.setEnabled (module != Master);
    canvas.repaint();
    wave.repaint();
}

void VocalDrawProEditor::timerCallback()
{
    if (statusTicks > 0 && --statusTicks == 0) status.clear();
    canvas.repaint (0, 470, W, 200);  // graph
    canvas.repaint (254, 710, 20, 140); // meters
    if (proc.isPlaying() || proc.isRecording() || proc.hostSync.load()) wave.repaint();
}

void VocalDrawProEditor::message (const juce::String& text) { status = text; statusTicks = 90; canvas.repaint(); }

void VocalDrawProEditor::paintCanvas (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff05050a));
    drawPanel (g, { 4, 4, 1664, 78 }, juce::Colour (0xff3b3b5c));
    juce::Path logo;
    logo.startNewSubPath (30, 46);
    const float pts[][2] { {46,46},{56,28},{68,66},{82,14},{96,72},{108,34},{118,52},{140,46} };
    for (auto& p : pts) logo.lineTo (p[0], p[1]);
    g.setColour (juce::Colour (0xffb44bff));
    g.strokePath (logo, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved));
    g.setFont (NeonLookAndFeel::font (43.0f, true));
    g.setColour (juce::Colours::white);
    g.drawText ("VOCAL DRAW", 166, 8, 320, 48, juce::Justification::centredLeft);
    g.setColour (juce::Colour (0xffb44bff));
    g.drawText ("PRO", 478, 8, 140, 48, juce::Justification::centredLeft);
    g.setFont (NeonLookAndFeel::font (18.0f));
    g.setColour (juce::Colour (0xffb9b9d8));
    g.drawText ("Advanced Vocal FX Processor", 170, 54, 330, 22, juce::Justification::centredLeft);
    g.setColour (juce::Colours::white);
    g.drawText ("Presets:", 672, 30, 80, 24, juce::Justification::centredLeft);

    const auto colour = moduleColour (module);
    drawPanel (g, { 10, 424, 1652, 234 }, colour);
    g.setColour (colour.withAlpha (0.35f));
    g.fillRoundedRectangle (14, 428, 1644, 50, 9);
    g.setColour (juce::Colours::white);
    g.setFont (NeonLookAndFeel::font (30.0f, true));
    g.drawText (moduleName (module), 36, 430, 220, 46, juce::Justification::centredLeft);
    g.setFont (NeonLookAndFeel::font (18.0f));
    static const char* help[] { "Ecos sobre la parte seleccionada", "Invierte la parte seleccionada de tu voz",
        "Repite de verdad el fragmento seleccionado", "Frena o arranca la cinta en la selección",
        "Cambia tono y formantes de la selección", "Dobla la voz en estéreo", "Sonido de teléfono en la selección",
        "Procesa en tiempo real toda la señal" };
    g.drawText (status.isNotEmpty() ? status : u8s (help[module]), 700, 430, 940, 46, juce::Justification::centredRight);

    if (module == Reverse || module == Tape || module == Stutter || module == Delay)
        paintGraph (g, { 1312, 490, 336, 156 });

    drawPanel (g, { 10, 668, 432, 190 }, juce::Colour (0xff3b3b5c));
    g.setColour (juce::Colours::white);
    g.setFont (NeonLookAndFeel::font (20.0f, true));
    g.drawText ("MASTER", 30, 678, 100, 24, juce::Justification::centredLeft);
    for (int i = 0; i < 2; ++i) // input / output meters
    {
        const float db = juce::Decibels::gainToDecibels ((i == 0 ? proc.inputLevel : proc.outputLevel).load(), -60.0f);
        const float h = 130.0f * juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f);
        const float x = 256.0f + (float) i * 9.0f;
        g.setColour (juce::Colour (0xff1c1c2c));
        g.fillRect (x, 716.0f, 6.0f, 130.0f);
        g.setColour (db > -1.0f ? juce::Colours::red : db > -12.0f ? juce::Colours::yellow : juce::Colour (0xff3ee66a));
        g.fillRect (x, 846.0f - h, 6.0f, h);
    }
    for (int i = 0; i < 6; ++i)
        drawPanel (g, { 454.0f + (float) i * 203.0f, 668.0f, 196.0f, 190.0f }, moduleColour (rackModules[i]));

    drawPanel (g, { 4, 866, 1664, 70 }, juce::Colour (0xff5b21b6));
    g.setFont (NeonLookAndFeel::font (23.0f, true).italicised());
    g.setColour (juce::Colour (0xffc77dff));
    g.drawText ("PRO", 1418, 882, 50, 36, juce::Justification::centredRight);
    g.setColour (juce::Colours::white);
    g.drawText ("BY IVER CHAMBI", 1474, 882, 190, 36, juce::Justification::centredLeft);
}

void VocalDrawProEditor::paintGraph (juce::Graphics& g, juce::Rectangle<float> r)
{
    g.setColour (juce::Colour (0xff06060c));
    g.fillRoundedRectangle (r, 8);
    auto v = proc.currentValues();
    const auto in = r.reduced (10);
    juce::Path p;
    g.setColour (moduleColour (module));
    if (module == Reverse) // fade envelope
    {
        const float a = 0.04f + 0.42f * get (v, "rev_attack") / 500.0f, rel = 0.04f + 0.42f * get (v, "rev_release") / 1000.0f;
        p.startNewSubPath (in.getBottomLeft());
        p.cubicTo (in.getX() + in.getWidth() * a * 0.5f, in.getBottom(), in.getX() + in.getWidth() * a * 0.5f, in.getY(), in.getX() + in.getWidth() * a, in.getY());
        p.lineTo (in.getRight() - in.getWidth() * rel, in.getY());
        p.cubicTo (in.getRight() - in.getWidth() * rel * 0.5f, in.getY(), in.getRight() - in.getWidth() * rel * 0.5f, in.getBottom(), in.getRight(), in.getBottom());
    }
    else if (module == Tape) // speed curve
    {
        const double k = std::pow (4.0, get (v, "tp_curve") * 2.0 - 1.0);
        const bool start = (int) get (v, "tp_mode") == 1;
        for (int i = 0; i <= 100; ++i)
        {
            const double x = start ? 1.0 - i / 100.0 : i / 100.0;
            const float y = (float) (1.0 - get (v, "tp_speed") * std::pow (x, k));
            const juce::Point<float> pt (in.getX() + in.getWidth() * (float) i / 100.0f, in.getBottom() - y * in.getHeight());
            if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
        }
    }
    else if (module == Delay) // echo taps
    {
        float level = 1.0f;
        for (int i = 0; i < 12; ++i, level *= get (v, "dly_fb"))
            g.fillRect (in.getX() + (float) i * in.getWidth() / 12.0f, in.getBottom() - in.getHeight() * level, 8.0f, in.getHeight() * level);
    }
    else // stutter gate pattern
    {
        float x = 0, width = 0.25f / (float) (1 << (int) get (v, "stt_rate")) * 2.0f;
        while (x < 1.0f)
        {
            const float s = juce::jmax (0.01f, width * (1.0f - 0.75f * get (v, "stt_build") * x));
            g.fillRect (in.getX() + x * in.getWidth(), in.getY() + 20, juce::jmin (s * get (v, "stt_gate"), 1.0f - x) * in.getWidth(), in.getHeight() - 40);
            x += s;
        }
    }
    g.strokePath (p, juce::PathStrokeType (3.0f));
}

bool VocalDrawProEditor::keyPressed (const juce::KeyPress& k)
{
    if (k == juce::KeyPress ('z', juce::ModifierKeys::commandModifier, 0)) { proc.undo(); return true; }
    if (k == juce::KeyPress ('y', juce::ModifierKeys::commandModifier, 0)) { proc.redo(); return true; }
    return false; // the space bar stays with the DAW transport
}

void VocalDrawProEditor::askName (const juce::String& title, const juce::String& initial, std::function<void (juce::String)> done)
{
    dialog = std::make_unique<juce::AlertWindow> (title, juce::String(), juce::MessageBoxIconType::NoIcon, this);
    dialog->addTextEditor ("name", initial);
    dialog->addButton ("Aceptar", 1, juce::KeyPress (juce::KeyPress::returnKey));
    dialog->addButton ("Cancelar", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    addAndMakeVisible (*dialog);
    dialog->setCentrePosition (getWidth() / 2, getHeight() / 2);
    dialog->enterModalState (true, juce::ModalCallbackFunction::create (
        [safe = juce::Component::SafePointer<VocalDrawProEditor> (this), done] (int result)
        {
            if (safe == nullptr) return;
            const auto text = safe->dialog->getTextEditorContents ("name");
            safe->dialog->setVisible (false);
            if (result == 1) done (text);
        }), false);
}

void VocalDrawProEditor::showMenu()
{
    const auto& all = proc.presets.all();
    const bool user = proc.currentPreset < (int) all.size() && ! all[(size_t) proc.currentPreset].factory();
    juce::PopupMenu save, menu;
    const auto categories = PresetManager::categories();
    for (int i = 0; i < categories.size(); ++i) save.addItem (100 + i, categories[i]);
    menu.addSubMenu ("Guardar preset en...", save);
    menu.addItem (1, "Renombrar preset", user);
    menu.addItem (2, "Eliminar preset", user);
    menu.addItem (3, "Recargar preset actual");
    menu.addSeparator();
    menu.addItem (4, "Importar WAV/AIFF...");
    menu.addItem (5, "Exportar audio procesado...");
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&menuB).withParentComponent (this),
        [safe = juce::Component::SafePointer<VocalDrawProEditor> (this), categories] (int id)
    {
        if (safe == nullptr || id == 0) return;
        auto& ed = *safe;
        auto& pr = ed.proc;
        if (id >= 100)
            ed.askName ("Nombre del preset", "Mi preset", [&ed, category = categories[id - 100]] (juce::String name)
            {
                if (! ed.proc.presets.save (name, category, ed.proc.currentValues()))
                    ed.message ("No se pudo guardar (nombre vacio o de fabrica)");
                else ed.proc.currentPreset = juce::jmax (0, ed.proc.presets.indexOf (juce::File::createLegalFileName (name.trim())));
                ed.refresh();
            });
        if (id == 1)
            ed.askName ("Nuevo nombre", pr.presets.all()[(size_t) pr.currentPreset].name, [&ed] (juce::String name)
            {
                if (! ed.proc.presets.rename (ed.proc.currentPreset, name)) ed.message ("No se pudo renombrar");
                else ed.proc.currentPreset = juce::jmax (0, ed.proc.presets.indexOf (juce::File::createLegalFileName (name.trim())));
                ed.refresh();
            });
        if (id == 2) { pr.presets.remove (pr.currentPreset); pr.loadPreset (0); }
        if (id == 3) pr.loadPreset (pr.currentPreset);
        if (id == 5) ed.exportAudio();
        if (id == 4)
        {
            ed.chooser = std::make_unique<juce::FileChooser> ("Importar audio", juce::File(), "*.wav;*.aif;*.aiff");
            ed.chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                [&ed] (const juce::FileChooser& fc)
                {
                    juce::AudioFormatManager formats;
                    formats.registerBasicFormats();
                    std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (fc.getResult()));
                    if (reader == nullptr) return;
                    const int len = (int) juce::jmin (reader->lengthInSamples, (juce::int64) (reader->sampleRate * 60));
                    juce::AudioBuffer<float> audio (juce::jmin (2, (int) reader->numChannels), len);
                    reader->read (&audio, 0, len, 0, true, true);
                    ed.proc.loadAudio (std::move (audio), reader->sampleRate);
                });
        }
    });
}

void VocalDrawProEditor::exportAudio()
{
    chooser = std::make_unique<juce::FileChooser> ("Exportar WAV (24 bits)",
        juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("VocalDrawPro.wav"), "*.wav");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                          | juce::FileBrowserComponent::warnAboutOverwriting,
        [this] (const juce::FileChooser& fc)
        {
            const auto file = fc.getResult();
            if (file != juce::File())
                message (proc.exportWav (file.withFileExtension ("wav")) ? "Audio exportado" : "No se pudo exportar");
        });
}
