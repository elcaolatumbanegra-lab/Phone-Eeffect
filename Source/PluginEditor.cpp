#include "PluginEditor.h"

namespace {
const juce::Colour kBlue (0xff15a8ff), kPanel (0xff1b1e24), kBack (0xff0d0f13), kText (0xffeef4fa);
const juce::Rectangle<int> kHeader (10, 8, 700, 76), kRow1 (10, 92, 700, 138),
                           kRow2 (10, 238, 700, 122), kRow3 (10, 368, 700, 104);
}

MetalLookAndFeel::MetalLookAndFeel() {
    setColour (juce::Slider::textBoxTextColourId, kText);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xff07090c));
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::TextButton::buttonColourId, juce::Colour (0xff0b2440));
    setColour (juce::TextButton::textColourOffId, kText);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff0b0e14));
    setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff0a58d0));
}

void MetalLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                         float start, float end, juce::Slider&) {
    const auto area = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (3.f);
    const float radius = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f;
    const auto c = area.getCentre();
    const float angle = start + pos * (end - start);

    juce::Path track, value;
    track.addCentredArc (c.x, c.y, radius, radius, 0, start, end, true);
    value.addCentredArc (c.x, c.y, radius, radius, 0, start, angle, true);
    g.setColour (juce::Colour (0xff2b313b));
    g.strokePath (track, juce::PathStrokeType (3.5f));
    g.setColour (kBlue.withAlpha (0.25f));
    g.strokePath (value, juce::PathStrokeType (7.f));
    g.setColour (kBlue);
    g.strokePath (value, juce::PathStrokeType (3.f));

    const float r = radius * 0.74f;
    g.setGradientFill ({ juce::Colour (0xffd5d9df), c.x - r, c.y - r, juce::Colour (0xff3a3f47), c.x + r, c.y + r, false });
    g.fillEllipse (c.x - r, c.y - r, 2 * r, 2 * r);
    g.setGradientFill ({ juce::Colour (0xff5a606a), c.x, c.y - r, juce::Colour (0xffaab0b9), c.x, c.y + r, false });
    g.fillEllipse (c.x - r * 0.82f, c.y - r * 0.82f, 1.64f * r, 1.64f * r);

    juce::Path pointer;
    pointer.addRoundedRectangle (-1.8f, -r + 2.f, 3.6f, r * 0.5f, 1.8f);
    g.setColour (juce::Colours::white);
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (c.x, c.y));
}

CPhoneEditor::CPhoneEditor (CPhoneProcessor& p) : AudioProcessorEditor (&p), proc (p) {
    setLookAndFeel (&look);
    const char* ids[] = { "gain","tone","character","intensity","mix","lowcut","highcut","volume",
                          "saturation","distortion","compression","noise" };
    for (int i = 0; i < cpe::NumParams; ++i) {
        auto& k = knobs[i];
        k.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 68, i >= cpe::Saturation ? 15 : 18);
        addAndMakeVisible (k);
        attachments[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, ids[i], k);
        k.setDoubleClickReturnValue (true, proc.apvts.getParameter (ids[i])->convertFrom0to1 (
                                               proc.apvts.getParameter (ids[i])->getDefaultValue()));
        labels[i].setText (proc.apvts.getParameter (ids[i])->getName (32), juce::dontSendNotification);
        labels[i].setFont (juce::FontOptions (13.f, juce::Font::bold));
        labels[i].setColour (juce::Label::textColourId, kText);
        labels[i].setJustificationType (juce::Justification::centred);
        addAndMakeVisible (labels[i]);
    }
    for (auto* b : { &previous, &next, &presets }) addAndMakeVisible (b);
    previous.onClick = [this] { proc.loadFactoryPreset (juce::jmax (0, proc.getPresetIndex()) - 1); };
    next.onClick     = [this] { proc.loadFactoryPreset (proc.getPresetIndex() + 1); };
    presets.onClick  = [this] { showPresetMenu(); };
    presetName.setJustificationType (juce::Justification::centredRight);
    presetName.setColour (juce::Label::textColourId, kBlue);
    presetName.setFont (juce::FontOptions (14.f, juce::Font::bold));
    addAndMakeVisible (presetName);
    setSize (720, 480);
    timerCallback();
    startTimerHz (30);
}

CPhoneEditor::~CPhoneEditor() { stopTimer(); setLookAndFeel (nullptr); }

void CPhoneEditor::paint (juce::Graphics& g) {
    g.fillAll (kBack);
    for (auto r : { kHeader, kRow1, kRow2, kRow3 }) {
        g.setColour (kPanel);
        g.fillRoundedRectangle (r.toFloat(), 10.f);
        g.setColour (kBlue.withAlpha (0.45f));
        g.drawRoundedRectangle (r.toFloat(), 10.f, 1.2f);
    }
    g.setColour (kBlue);
    g.setFont (juce::FontOptions (38.f, juce::Font::bold | juce::Font::italic));
    g.drawText ("C", 28, 14, 34, 44, juce::Justification::centred);
    g.setColour (kText);
    g.drawText ("Phone Effect", 68, 14, 250, 44, juce::Justification::centredLeft);
    g.setColour (kBlue);
    g.setFont (juce::FontOptions (13.f, juce::Font::italic));
    g.drawText (utf8 ("Telefónico • Radio • Teléfono"), 68, 56, 240, 18, juce::Justification::centredLeft);

    // Forma de onda de la salida
    for (int i = 0; i < 64; ++i) {
        const float x = 330.f + i * 2.6f, a = 1.f + juce::jmin (1.f, history[i]) * 28.f * (i % 2 ? 1.f : 0.6f);
        g.drawLine (x, 46.f - a, x, 46.f + a, 1.5f);
    }

    // Indicador de señal (-60 a 0 dBFS)
    const juce::Rectangle<int> meter (300, 250, 230, 98);
    g.setColour (juce::Colour (0xff07090c));
    g.fillRoundedRectangle (meter.toFloat(), 8.f);
    const float norm = juce::jlimit (0.f, 1.f, (juce::Decibels::gainToDecibels (level, -60.f) + 60.f) / 60.f);
    for (int i = 0; i < 12; ++i) {
        g.setColour (i < juce::roundToInt (norm * 12) ? kBlue : juce::Colour (0xff17202c));
        for (int x : { meter.getX() + 14, meter.getRight() - 48 })
            g.fillRect (x, meter.getBottom() - 12 - i * 7, 34, 4);
    }
    g.setColour (kText);
    g.setFont (juce::FontOptions (12.f));
    g.drawText (level > 0.001f ? juce::String (juce::Decibels::gainToDecibels (level), 1) + " dB" : utf8 ("Sin señal"),
                meter, juce::Justification::centred);
}

void CPhoneEditor::resized() {
    presets.setBounds (606, 18, 92, 28);
    previous.setBounds (540, 18, 28, 28);
    next.setBounds (572, 18, 28, 28);
    presetName.setBounds (500, 52, 200, 22);

    auto place = [this] (int i, int x, int y, int w, int h) {
        labels[i].setBounds (x, y, w, 18);
        knobs[i].setBounds (x, y + 18, w, h - 18);
    };
    for (int i = 0; i < 5; ++i) place (i, 20 + i * 136, 98, 136, 128);
    place (cpe::LowCut, 20, 244, 130, 112);
    place (cpe::HighCut, 155, 244, 130, 112);
    place (cpe::Volume, 560, 244, 130, 112);
    for (int i = 0; i < 4; ++i) place (cpe::Saturation + i, 50 + i * 165, 372, 125, 97);
}

void CPhoneEditor::timerCallback() {
    const float peak = proc.outputPeak.exchange (0.f);
    level = juce::jmax (peak, level * 0.85f);
    std::move (std::begin (history) + 1, std::end (history), std::begin (history));
    history[63] = peak;

    // Un asterisco indica que el preset de fábrica fue modificado
    auto name = proc.getPresetName();
    const int index = proc.getPresetIndex();
    if (juce::isPositiveAndBelow (index, cpe::kNumPresets))
        for (int i = 0; i < cpe::NumParams; ++i)
            if (std::abs ((float) knobs[i].getValue() - cpe::kPresets[index].params.v[i]) > 0.15f) { name << " *"; break; }
    presetName.setText (name, juce::dontSendNotification);
    repaint (kHeader.withWidth (500));
    repaint (300, 250, 230, 98);
}

void CPhoneEditor::showPresetMenu() {
    juce::PopupMenu menu;
    const int current = proc.getPresetIndex();
    for (int c = 0; c < cpe::kNumCategories; ++c) {
        juce::PopupMenu sub;
        bool here = false;
        for (int i = 0; i < cpe::kNumPresets; ++i)
            if (cpe::kPresets[i].category == c) {
                sub.addItem (i + 1, utf8 (cpe::kPresets[i].name), true, i == current);
                here |= i == current;
            }
        menu.addSubMenu (juce::String (c + 1) + ". " + utf8 (cpe::kCategories[c]), sub, true, nullptr, here);
    }
    auto files = CPhoneProcessor::userPresetFolder().findChildFiles (juce::File::findFiles, false, "*.cphone");
    files.sort();
    juce::PopupMenu mine;
    for (int i = 0; i < files.size(); ++i) mine.addItem (1000 + i, files[i].getFileNameWithoutExtension());
    menu.addSeparator();
    menu.addSubMenu ("Mis presets", mine, ! files.isEmpty());
    menu.addItem (901, "Guardar preset...");
    menu.addItem (902, "Cargar preset...");

    juce::Component::SafePointer<CPhoneEditor> safe (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (presets), [safe, files] (int id) {
        if (safe == nullptr || id == 0) return;
        if (id >= 1 && id <= cpe::kNumPresets) safe->proc.loadFactoryPreset (id - 1);
        else if (id == 901 || id == 902) safe->chooseFile (id == 901);
        else if (juce::isPositiveAndBelow (id - 1000, files.size())) safe->proc.loadUserPreset (files[id - 1000]);
    });
}

void CPhoneEditor::chooseFile (bool saving) {
    const auto folder = CPhoneProcessor::userPresetFolder();
    folder.createDirectory();
    chooser = std::make_unique<juce::FileChooser> (saving ? "Guardar preset" : "Cargar preset",
                  saving ? folder.getChildFile ("Mi preset.cphone") : folder, "*.cphone");
    const int flags = juce::FileBrowserComponent::canSelectFiles
        | (saving ? juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting
                  : juce::FileBrowserComponent::openMode);
    juce::Component::SafePointer<CPhoneEditor> safe (this);
    chooser->launchAsync (flags, [safe, saving] (const juce::FileChooser& fc) {
        const auto file = fc.getResult();
        if (safe == nullptr || file == juce::File()) return;
        const bool ok = saving ? safe->proc.saveUserPreset (file.withFileExtension ("cphone"))
                               : safe->proc.loadUserPreset (file);
        if (! ok)
            juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "C Phone Effect",
                saving ? "No se pudo guardar el preset." : "El archivo no es un preset de C Phone Effect.");
    });
}
