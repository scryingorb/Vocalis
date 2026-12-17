#pragma once
#include "PluginProcessor.h"
#include "ui/PitchHistory.h"
#include "ui/Readouts.h"
#include "ui/VocalisLookAndFeel.h"

// The parameter attachment owns the range and reset value. Keep unit formatting
// and precision here so editing the readout never writes a display-only value.
class StudioSlider final : public juce::Slider
{
public:
    juce::String getTextFromValue(double) override;
    double getValueFromText(const juce::String&) override;
    bool keyPressed(const juce::KeyPress&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
};

class VocalisAudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit VocalisAudioProcessorEditor(VocalisAudioProcessor&);
    ~VocalisAudioProcessorEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void refreshValues();
    void loadPreset(int);
    juce::Rectangle<int> area(float x, float y, float w, float h) const;
    VocalisAudioProcessor& processor;
    VocalisLookAndFeel lookAndFeel;
    std::unique_ptr<juce::Drawable> mark, wordmark;
    juce::ComboBox preset, keySelector, scaleSelector;
    juce::TextButton previous {"Previous preset"}, next {"Next preset"}, bypass {"Bypass"};
    int lastFactory = 0;
    PitchHistory history;
    std::array<StudioSlider,4> tune, movement;
    std::array<StudioSlider,3> voice;
    StudioSlider bloom, input, mix, output;
    BloomReadout readout;
    LevelMeter inputMeter {"Input"}, outputMeter {"Output"};

    using State = juce::AudioProcessorValueTreeState;
    std::vector<std::unique_ptr<State::SliderAttachment>> sliderAttachments;
    std::unique_ptr<State::ComboBoxAttachment> keyAttachment, scaleAttachment;
    std::unique_ptr<State::ButtonAttachment> bypassAttachment;
    juce::TooltipWindow tooltip {this,650};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VocalisAudioProcessorEditor)
};
