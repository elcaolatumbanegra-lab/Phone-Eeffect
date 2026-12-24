#pragma once
#include "PluginProcessor.h"

class MetalLookAndFeel : public juce::LookAndFeel_V4 {
public:
    MetalLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float start, float end, juce::Slider&) override;
};

class CPhoneEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit CPhoneEditor (CPhoneProcessor&);
    ~CPhoneEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void showPresetMenu();
    void chooseFile (bool saving);

    CPhoneProcessor& proc;
    MetalLookAndFeel look;
    juce::Slider knobs[cpe::NumParams];
    juce::Label labels[cpe::NumParams];
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachments[cpe::NumParams];
    juce::TextButton previous { "<" }, next { ">" }, presets { "PRESETS" };
    juce::Label presetName;
    std::unique_ptr<juce::FileChooser> chooser;
    float history[64] {};
    float level = 0.f;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CPhoneEditor)
};
