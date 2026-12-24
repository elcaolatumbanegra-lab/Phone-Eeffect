#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PresetData.h"

inline juce::String utf8 (const char* s) { return juce::String::fromUTF8 (s); }

class CPhoneProcessor : public juce::AudioProcessor {
public:
    CPhoneProcessor();

    void prepareToPlay (double sampleRate, int) override { dsp.prepare (sampleRate); }
    void releaseResources() override {}
    void reset() override { dsp.reset(); }
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "C Phone Effect"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.05; }

    // Los presets se gestionan en la interfaz: así el host no puede sobrescribir ajustes al reabrir.
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // Solo desde el hilo de la interfaz
    void loadFactoryPreset (int index);
    bool saveUserPreset (const juce::File&);
    bool loadUserPreset (const juce::File&);
    juce::String getPresetName() const;
    int getPresetIndex() const;
    static juce::File userPresetFolder();

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> outputPeak { 0.f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    bool restoreXml (const juce::XmlElement&);

    cpe::PhoneDSP dsp;
    std::atomic<float>* raw[cpe::NumParams] {};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CPhoneProcessor)
};
