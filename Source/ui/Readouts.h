#pragma once
#include "VocalisTheme.h"
#include <array>

class LevelMeter final : public juce::Component
{
public:
    explicit LevelMeter(const juce::String& title);
    void setPeak(float);
    void paint(juce::Graphics&) override;
    int segments() const { return lit; }
private:
    float peak = 0;
    int lit = 0;
};

class BloomReadout final : public juce::Component
{
public:
    using Values = std::array<float,4>;
    BloomReadout();
    void update(Values bases, float bloom);
    void paint(juce::Graphics&) override;
    const Values& effectiveValues() const { return effective; }
private:
    Values base {}, effective {};
    float previous = -1;
};
