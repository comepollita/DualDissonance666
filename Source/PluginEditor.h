#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class DualDissonanceAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit DualDissonanceAudioProcessorEditor (DualDissonanceAudioProcessor&);
    ~DualDissonanceAudioProcessorEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    DualDissonanceAudioProcessor& processor;
    juce::Image background;
    struct InvisibleKnobLookAndFeel : juce::LookAndFeel_V4
    {
        void drawRotarySlider (juce::Graphics&, int, int, int, int, float,
                               float, float, juce::Slider&) override {}
    } lookAndFeel;

    juce::Slider downPitch, downMix, masterMix, upPitch, upMix, rate, amount;
    juce::ToggleButton syncButton, saturationButton;
    juce::ComboBox divisionBox;
    juce::TextButton editDown { "EDITAR DOWN" }, editUp { "EDITAR UP" };
    juce::Label downInfo, upInfo;
    juce::String voice { "DOWN" };
    void selectVoice (const juce::String&);
    juce::Label downPitchValue, downMixValue, masterValue, upPitchValue, upMixValue, rateValue, amountValue;

    std::unique_ptr<SliderAttachment> aDownPitch, aDownMix, aMaster, aUpPitch, aUpMix, aRate, aAmount;
    std::unique_ptr<ButtonAttachment> aSync, aSaturation;
    std::unique_ptr<ComboAttachment> aDivision;

    void styleSlider (juce::Slider&, juce::Label&, const juce::String& suffix);
    void updateReadouts();
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DualDissonanceAudioProcessorEditor)
};
