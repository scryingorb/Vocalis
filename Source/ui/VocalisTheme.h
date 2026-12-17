#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>

namespace VocalisTheme
{
using Rect = juce::Rectangle<float>;
inline const juce::Colour ink {0xff20201e}, muted {0xff565650}, divider {0xffafafa8},
    orange {0xffff501b}, warm {0xffe04715}, paper {0xfff4f3ed}, focus {0xffad360f};

inline juce::Font font(float pixels, bool bold = false, bool mono = false)
{
    return juce::Font(juce::FontOptions(mono ? "Consolas" : "Arial", pixels,
                                        bold ? juce::Font::bold : juce::Font::plain));
}

inline void text(juce::Graphics& g, const juce::String& message, Rect area, float height,
                 juce::Colour colour = ink, bool bold = false, bool mono = false,
                 juce::Justification align = juce::Justification::centred)
{
    g.setFont(font(height, bold, mono));
    g.setColour(colour);
    g.drawFittedText(message, area.toNearestInt(), align, 1, 0.72f);
}

// Gain text shares its box with the stepper. Tall and narrow windows must
// scale the digits to the available width as well as the height.
inline float gainScale(const juce::Label& label)
{
    return juce::jmin(float(label.getWidth()) / 96.0f, float(label.getHeight()) / 31.0f);
}

inline juce::String percent(double value)
{
    const int tenths = int(std::lround(value * 10.0));
    return juce::String(tenths / 10.0, tenths % 10 == 0 ? 0 : 1) + "%";
}

inline juce::String signedValue(double value, const char* unit)
{
    const int hundredths = int(std::lround(value * 100.0));
    return (hundredths > 0 ? "+" : "") + juce::String(hundredths / 100.0, 2) + unit;
}

inline void keyline(juce::Graphics& g, Rect r, bool focused)
{
    if (focused)
    {
        g.setColour(focus);
        g.drawRoundedRectangle(r.reduced(1), 5, 1.8f);
    }
}

inline void well(juce::Graphics& g, Rect r, bool hover, bool down)
{
    r = r.reduced(1);
    g.setGradientFill(juce::ColourGradient(down ? divider : (hover ? juce::Colours::white : juce::Colour(0xfff8f8f5)),
                                          0, r.getY(), down ? paper : juce::Colour(0xffe6e5e0),
                                          0, r.getBottom(), false));
    g.fillRoundedRectangle(r, 6);
    g.setColour(hover ? muted : juce::Colour(0xffacaba5));
    g.drawRoundedRectangle(r, 6, 1);
    g.setColour(juce::Colours::white.withAlpha(0.72f));
    g.drawRoundedRectangle(r.reduced(1), 5.5f, 1);
}

inline void chevron(juce::Graphics& g, float x, float y, float size, float angle)
{
    juce::Path path;
    path.startNewSubPath(-size, -size * 0.5f);
    path.lineTo(0, size * 0.5f);
    path.lineTo(size, -size * 0.5f);
    g.setColour(ink);
    g.strokePath(path, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved,
                                            juce::PathStrokeType::rounded),
                 juce::AffineTransform::rotation(angle).translated(x, y));
}
}
