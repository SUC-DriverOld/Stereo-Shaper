#include "PluginProcessor.h"
#include "PluginEditor.h"

StereoShaperAudioProcessorEditor::StereoShaperAudioProcessorEditor (StereoShaperAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setSize (450, 400);

    // Helper to setup slider
    auto setupSlider = [this](juce::Slider& slider, juce::Label& label, const juce::String& name)
    {
        slider.setSliderStyle(juce::Slider::LinearVertical);
        slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        
        addAndMakeVisible(slider);

        label.setText(name, juce::dontSendNotification);
        label.setJustificationType(juce::Justification::centred);
        addAndMakeVisible(label);
    };

    setupSlider(llSlider, llLabel, "L -> L");
    setupSlider(rlSlider, rlLabel, "R -> L");
    setupSlider(lrSlider, lrLabel, "L -> R");
    setupSlider(rrSlider, rrLabel, "R -> R");

    // Knobs
    delaySlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    delaySlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 50, 20);
    addAndMakeVisible(delaySlider);
    
    delayLabel.setText("Delay", juce::dontSendNotification);
    delayLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(delayLabel);

    phaseSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    phaseSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 50, 20);
    addAndMakeVisible(phaseSlider);

    phaseLabel.setText("Phase", juce::dontSendNotification);
    phaseLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(phaseLabel);

    // Button
    prePostButton.setButtonText("Post Effects");
    addAndMakeVisible(prePostButton);
    
    prePostLabel.setText("Pre/Post", juce::dontSendNotification);
    addAndMakeVisible(prePostLabel);

    // Attachments
    llAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "LL", llSlider);
    lrAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "LR", lrSlider);
    rlAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "RL", rlSlider);
    rrAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "RR", rrSlider);
    
    delayAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "Delay", delaySlider);
    phaseAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "Phase", phaseSlider);
    prePostAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(audioProcessor.apvts, "PrePost", prePostButton);
}

StereoShaperAudioProcessorEditor::~StereoShaperAudioProcessorEditor()
{
}

void StereoShaperAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));
    g.setColour (juce::Colours::white);
    g.setFont (12.0f);

    // Draw ticks ONLY on the left side of the first slider
    // We reserved 40px on the left in resized()
    
    // Use the first slider (RL) to determine Y positions
    auto bounds = rlSlider.getBounds();
    int scaleX = 5; // Start drawing at x=5
    int scaleWidth = 35; // Width of scale area

    auto getYForValue = [&](float val)
    {
        // Slider range is -12 to 12.
        float norm = (val + 12.0f) / 24.0f;
        return bounds.getY() + bounds.getHeight() * (1.0f - norm);
    };

    struct Tick { float val; juce::String label; };
    Tick ticks[] = {
        { 12.0f, "+12" },
        { 6.0f, "+0" },
        { 0.0f, "-Inf" },
        { -6.0f, "-0" },
        { -12.0f, "-12" }
    };

    g.setColour(juce::Colours::grey);
    for (const auto& t : ticks)
    {
        float y = getYForValue(t.val);
        // Draw line
        g.drawLine((float)scaleX + scaleWidth - 5, y, (float)scaleX + scaleWidth, y);
        // Draw text
        g.drawText(t.label, scaleX, (int)y - 6, scaleWidth - 8, 12, juce::Justification::centredRight, false);
    }
}

void StereoShaperAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced(10);
    
    auto leftSide = area.removeFromLeft(250); 
    auto rightSide = area;

    // Matrix Sliders
    // Layout: RL, LL, RR, LR (Cross, Main, Main, Cross)
    
    int sliderWidth = leftSide.getWidth() / 4;
    int padding = 5; // Gap between sliders

    auto placeSlider = [&](juce::Slider& slider, juce::Label& label, int index)
    {
        auto r = leftSide.getX() + index * sliderWidth;
        auto bounds = juce::Rectangle<int>(r + padding / 2, leftSide.getY(), sliderWidth - padding, leftSide.getHeight());
        
        label.setBounds(bounds.removeFromTop(20));
        slider.setBounds(bounds);
    };

    // Order: RL, LL, RR, LR
    placeSlider(rlSlider, rlLabel, 0);
    placeSlider(llSlider, llLabel, 1);
    placeSlider(rrSlider, rrLabel, 2);
    placeSlider(lrSlider, lrLabel, 3);
    placeSlider(llSlider, llLabel, 1);
    placeSlider(rrSlider, rrLabel, 2);
    placeSlider(lrSlider, lrLabel, 3);

    // Right Side
    rightSide.removeFromLeft(20); // Gap from sliders
    
    // Knobs - make them bigger
    int knobHeight = (rightSide.getHeight() - 60) / 2; // 60 for labels/buttons/spacing
    if (knobHeight > 150) knobHeight = 150; // Max size cap

    auto delayArea = rightSide.removeFromTop(knobHeight);
    delayLabel.setBounds(delayArea.removeFromTop(20));
    delaySlider.setBounds(delayArea);

    rightSide.removeFromTop(10); // Spacer

    auto phaseArea = rightSide.removeFromTop(knobHeight);
    phaseLabel.setBounds(phaseArea.removeFromTop(20));
    phaseSlider.setBounds(phaseArea);

    rightSide.removeFromTop(20); // Spacer
    
    prePostButton.setBounds(rightSide.removeFromTop(30));
}
