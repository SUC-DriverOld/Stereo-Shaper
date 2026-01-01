#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

class StereoShaperAudioProcessorEditor  : public juce::AudioProcessorEditor
{
public:
    StereoShaperAudioProcessorEditor (StereoShaperAudioProcessor&);
    ~StereoShaperAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    StereoShaperAudioProcessor& audioProcessor;

    juce::Slider llSlider, lrSlider, rlSlider, rrSlider;
    juce::Slider delaySlider, phaseSlider;
    juce::ToggleButton prePostButton;

    juce::Label llLabel, lrLabel, rlLabel, rrLabel;
    juce::Label delayLabel, phaseLabel, prePostLabel;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> llAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> lrAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> rlAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> rrAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> delayAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> phaseAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> prePostAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StereoShaperAudioProcessorEditor)
};
