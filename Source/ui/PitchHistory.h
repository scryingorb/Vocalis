#pragma once
#include "VocalisTheme.h"
#include <array>

// UI-thread history of the processor's existing input detector, independent of host buffers.
class PitchHistory final : public juce::Component
{
public:
    PitchHistory();
    void update(double seconds, float inputHz, bool correctionEnabled, bool bypassed);
    void paint(juce::Graphics&) override;
    juce::String noteText() const { return note; }
    juce::String centsText() const { return cents; }
    size_t pointCount() const noexcept { return count; }

private:
    struct Point { double time; float midi; };
    static constexpr double duration = 4.0;
    std::array<Point, 128> points {};
    size_t first = 0, count = 0;
    const Point& at(size_t i) const { return points[(first+i)%points.size()]; }
    double now = 0;
    float hz = 0;
    juce::String note {"--"}, cents {"--"}, message;
};
