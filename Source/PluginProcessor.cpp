#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace {
enum class Unit { dB, Tone, Percent, Hz };
struct Info { const char* id; const char* name; float min, max, centre; Unit unit; };
// Mismo orden que cpe::ParamIndex
const Info kInfo[cpe::NumParams] = {
    { "gain", "Ganancia", -24, 24, 0, Unit::dB },       { "tone", "Tono", -12, 12, 0, Unit::Tone },
    { "character", "Radio / Teléfono", 0, 100, 50, Unit::Percent },
    { "intensity", "Intensidad", 0, 100, 50, Unit::Percent }, { "mix", "Mezcla", 0, 100, 50, Unit::Percent },
    { "lowcut", "Filtro de Corte", 20, 2000, 300, Unit::Hz }, { "highcut", "Filtro de Agudos", 1000, 20000, 5000, Unit::Hz },
    { "volume", "Volumen", -24, 12, -6, Unit::dB },     { "saturation", "Saturación", 0, 100, 50, Unit::Percent },
    { "distortion", "Distorsión", 0, 100, 50, Unit::Percent }, { "compression", "Compresión", 0, 100, 50, Unit::Percent },
    { "noise", "Ruido", 0, 100, 50, Unit::Percent } };

juce::String format (Unit u, float v) {
    switch (u) {
        case Unit::dB:      return juce::String (v, 1) + " dB";
        case Unit::Tone:    return (v >= 0 ? "+" : "") + juce::String (v, 1);
        case Unit::Percent: return juce::String (juce::roundToInt (v)) + "%";
        case Unit::Hz:      break;
    }
    return v >= 1000.f ? juce::String (v / 1000.f, 1) + " kHz" : juce::String (juce::roundToInt (v)) + " Hz";
}
}

juce::AudioProcessorValueTreeState::ParameterLayout CPhoneProcessor::createLayout() {
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    const cpe::Params defaults = cpe::kPresets[0].params;
    for (int i = 0; i < cpe::NumParams; ++i) {
        const auto info = kInfo[i];
        juce::NormalisableRange<float> range (info.min, info.max, 0.1f);
        if (info.unit == Unit::Hz || i == cpe::Volume) range.setSkewForCentre (info.centre);
        const auto unit = info.unit;
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { info.id, 1 }, utf8 (info.name), range, defaults.v[i],
            juce::AudioParameterFloatAttributes()
                .withStringFromValueFunction ([unit] (float v, int) { return format (unit, v); })
                .withValueFromStringFunction ([unit] (const juce::String& s) {
                    const float v = s.getFloatValue();
                    return unit == Unit::Hz && s.containsIgnoreCase ("k") ? v * 1000.f : v; })));
    }
    return layout;
}

CPhoneProcessor::CPhoneProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "CPhoneEffect", createLayout())
{
    for (int i = 0; i < cpe::NumParams; ++i) raw[i] = apvts.getRawParameterValue (kInfo[i].id);
    apvts.state.setProperty ("presetIndex", 0, nullptr);
    apvts.state.setProperty ("presetName", utf8 (cpe::kPresets[0].name), nullptr);
}

bool CPhoneProcessor::isBusesLayoutSupported (const BusesLayout& l) const {
    const auto out = l.getMainOutputChannelSet();
    return out == l.getMainInputChannelSet()
        && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

void CPhoneProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) {
    juce::ScopedNoDenormals noDenormals;
    for (int c = getTotalNumInputChannels(); c < buffer.getNumChannels(); ++c)
        buffer.clear (c, 0, buffer.getNumSamples());

    cpe::Params p;
    for (int i = 0; i < cpe::NumParams; ++i) p.v[i] = raw[i]->load (std::memory_order_relaxed);
    dsp.process (buffer.getArrayOfWritePointers(), getTotalNumInputChannels(), buffer.getNumSamples(), p);

    const float peak = buffer.getMagnitude (0, buffer.getNumSamples());
    outputPeak.store (juce::jmax (peak, outputPeak.load()), std::memory_order_relaxed);
}

void CPhoneProcessor::loadFactoryPreset (int index) {
    index = (index % cpe::kNumPresets + cpe::kNumPresets) % cpe::kNumPresets;
    const auto& preset = cpe::kPresets[index];
    for (int i = 0; i < cpe::NumParams; ++i) {
        auto* param = apvts.getParameter (kInfo[i].id);
        param->beginChangeGesture();
        param->setValueNotifyingHost (param->convertTo0to1 (preset.params.v[i]));
        param->endChangeGesture();
    }
    apvts.state.setProperty ("presetIndex", index, nullptr);
    apvts.state.setProperty ("presetName", utf8 (preset.name), nullptr);
}

juce::String CPhoneProcessor::getPresetName() const { return apvts.state.getProperty ("presetName").toString(); }
int CPhoneProcessor::getPresetIndex() const { return (int) apvts.state.getProperty ("presetIndex", -1); }

void CPhoneProcessor::getStateInformation (juce::MemoryBlock& data) {
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, data);
}
bool CPhoneProcessor::restoreXml (const juce::XmlElement& xml) {
    if (! xml.hasTagName (apvts.state.getType())) return false;
    apvts.replaceState (juce::ValueTree::fromXml (xml));
    return true;
}
void CPhoneProcessor::setStateInformation (const void* data, int size) {
    if (auto xml = getXmlFromBinary (data, size)) restoreXml (*xml);
}

juce::File CPhoneProcessor::userPresetFolder() {
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("C Phone Effect").getChildFile ("Presets");
}
bool CPhoneProcessor::saveUserPreset (const juce::File& file) {
    const auto oldName = getPresetName();
    const int oldIndex = getPresetIndex();
    apvts.state.setProperty ("presetName", file.getFileNameWithoutExtension(), nullptr);
    apvts.state.setProperty ("presetIndex", -1, nullptr);
    auto xml = apvts.copyState().createXml();
    if (xml != nullptr && xml->writeTo (file)) return true;
    apvts.state.setProperty ("presetName", oldName, nullptr);
    apvts.state.setProperty ("presetIndex", oldIndex, nullptr);
    return false;
}
bool CPhoneProcessor::loadUserPreset (const juce::File& file) {
    auto xml = juce::XmlDocument::parse (file);
    if (xml == nullptr || ! restoreXml (*xml)) return false;
    apvts.state.setProperty ("presetName", file.getFileNameWithoutExtension(), nullptr);
    apvts.state.setProperty ("presetIndex", -1, nullptr);
    return true;
}

juce::AudioProcessorEditor* CPhoneProcessor::createEditor() { return new CPhoneEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new CPhoneProcessor(); }
