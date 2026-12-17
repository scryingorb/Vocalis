#pragma once
#include "VocalisTheme.h"

class VocalisLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    VocalisLookAndFeel();
    juce::Slider::SliderLayout getSliderLayout(juce::Slider&) override;
    void drawLabel(juce::Graphics&, juce::Label&) override;
    void drawRotarySlider(juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawLinearSlider(juce::Graphics&, int, int, int, int, float, float, float,
                          juce::Slider::SliderStyle, juce::Slider&) override;
    void drawComboBox(juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    void positionComboBoxText(juce::ComboBox&, juce::Label&) override;
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText(juce::Graphics&, juce::TextButton&, bool, bool) override;
    void drawCornerResizer(juce::Graphics&, int, int, bool, bool) override;
    juce::Font getPopupMenuFont() override;
private:
    juce::Image dials;
};
