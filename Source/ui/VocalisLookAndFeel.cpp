#include "VocalisLookAndFeel.h"
#include <BinaryData.h>

using namespace VocalisTheme;
namespace
{
constexpr auto pi = juce::MathConstants<float>::pi;
bool gain(const juce::Slider& s) { return s.getComponentID() == "inputGain" || s.getComponentID() == "outputGain"; }
bool isSilver(const juce::Slider& s) { return s.getProperties().getWithDefault("silver", false); }

void dial(juce::Graphics& g, juce::Point<float> centre, float radius, float position,
          bool bipolar, bool silver, bool bloom, bool primary, bool hover, const juce::Image& dials)
{
    juce::Graphics::ScopedSaveState save(g);
    g.addTransform(juce::AffineTransform::scale(radius / 50.0f).translated(centre.x, centre.y));
    constexpr float start = 0.75f * pi, span = 1.5f * pi;
    const float angle = start + position * span;
    auto arc = [&](float a, float b, juce::Colour colour, float thickness)
    {
        if (std::abs(b - a) < 0.0001f) return;
        juce::Path path;
        path.addCentredArc(0, 0, 55, 55, 0, juce::jmin(a,b) + pi*0.5f,
                           juce::jmax(a,b) + pi*0.5f, true);
        g.setColour(colour);
        g.strokePath(path, juce::PathStrokeType(thickness));
    };
    const int ticks = bloom ? 64 : (silver ? 24 : 40);
    for (int i = 0; i <= ticks; ++i)
    {
        const float a = start + span * float(i) / float(ticks);
        const bool large = i % (ticks/8) == 0;
        const float r = large ? 66.6f : 63.5f;
        g.setColour(large ? juce::Colour(0xff47463f) : juce::Colour(0xff75746e));
        g.drawLine(60*std::cos(a), 60*std::sin(a), r*std::cos(a), r*std::sin(a), large ? 1.75f : 1.2f);
    }
    arc(start, start + span, divider, 3.2f);
    arc(bipolar ? 1.5f*pi : start, angle, bloom || primary ? juce::Colour(0xfff2470c) : juce::Colour(0xff242420), 3.9f);

    // The same three unmarked faces as the design. The scale, value arc and pointer
    // are drawn independently, so even fine host automation is continuous.
    const int side = dials.getHeight();
    const int index = bloom ? 2 : silver ? 1 : 0;
    g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
    g.drawImage(dials.getClippedImage({side * index, 0, side, side}), Rect(-67.6f,-67.6f,135.2f,135.2f));
    if (hover)
    {
        g.setColour(juce::Colours::white.withAlpha(0.55f));
        g.drawEllipse(-41, -44, 82, 82, 1.8f);
    }
    g.setColour(bloom ? juce::Colour(0xff481809) : silver ? ink : paper);
    g.drawLine(19*std::cos(angle), 19*std::sin(angle)-3, 42.6f*std::cos(angle), 42.6f*std::sin(angle)-3, 4.8f);
}
}

VocalisLookAndFeel::VocalisLookAndFeel()
    : dials(juce::ImageCache::getFromMemory(BinaryData::Dials_png, BinaryData::Dials_pngSize))
{
    jassert(dials.isValid());
    setColour(juce::Slider::textBoxTextColourId, ink);
    setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour(juce::Slider::textBoxHighlightColourId, focus);
    setColour(juce::Label::textColourId, ink);
    setColour(juce::ComboBox::textColourId, ink);
    setColour(juce::ComboBox::backgroundColourId, paper);
    setColour(juce::PopupMenu::backgroundColourId, paper);
    setColour(juce::PopupMenu::textColourId, ink);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, ink);
    setColour(juce::PopupMenu::highlightedTextColourId, paper);
    setColour(juce::TooltipWindow::backgroundColourId, paper);
    setColour(juce::TooltipWindow::textColourId, ink);
    setColour(juce::TextEditor::textColourId, ink);
    setColour(juce::TextEditor::backgroundColourId, juce::Colours::white);
    setColour(juce::TextEditor::highlightColourId, focus);
    setColour(juce::TextEditor::highlightedTextColourId, juce::Colours::white);
    setColour(juce::TextEditor::focusedOutlineColourId, focus);
}

juce::Slider::SliderLayout VocalisLookAndFeel::getSliderLayout(juce::Slider& s)
{
    auto l = juce::LookAndFeel_V4::getSliderLayout(s);
    if (gain(s))
    {
        l.sliderBounds = s.getLocalBounds();
        l.textBoxBounds = l.sliderBounds.withTrimmedLeft(22);
    }
    else if (s.isHorizontal())
    {
        l.textBoxBounds.setX(s.getWidth() - l.textBoxBounds.getWidth() - 8);
        l.textBoxBounds.translate(0,juce::roundToInt(l.textBoxBounds.getHeight()*0.08f));
        l.sliderBounds = s.getLocalBounds().withTrimmedTop(s.getTextBoxHeight()).reduced(10, 0);
    }
    else if (!isSilver(s))
    {
        const float shift = s.getComponentID() == "bloom" ? 0.54f : 0.18f;
        l.textBoxBounds.translate(0,-juce::roundToInt(l.textBoxBounds.getHeight()*shift));
    }
    return l;
}

void VocalisLookAndFeel::drawLabel(juce::Graphics& g, juce::Label& l)
{
    if (auto* s = dynamic_cast<juce::Slider*>(l.getParentComponent()))
    {
        if (!l.isBeingEdited())
        {
            const bool macro = s->getComponentID() == "bloom";
            const float k = gain(*s) ? gainScale(l)
                           : float(l.getHeight()) / (macro ? 26 : s->isHorizontal() ? 25 : isSilver(*s) ? 22 : 24);
            const float size = (macro ? 18.6f : isSilver(*s) ? 14.5f : gain(*s) || s->isHorizontal() ? 15.5f : 16.2f) * k;
            auto r = l.getLocalBounds().toFloat().reduced(1,0);
            if (gain(*s)) r = r.withTrimmedRight(9*k).translated(0,1*k);
            text(g, l.getText(), r, juce::jlimit(12.0f,23.0f,size), ink, macro, true,
                 s->isHorizontal() || gain(*s) ? juce::Justification::centredRight : juce::Justification::centred);
        }
        return;
    }
    juce::LookAndFeel_V4::drawLabel(g,l);
}

void VocalisLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h,
                                         float fraction, float, float, juce::Slider& s)
{
    const auto bounds = s.getLocalBounds().toFloat();
    if (gain(s))
    {
        const auto r = bounds.reduced(1);
        g.setColour(juce::Colours::white.withAlpha(s.isMouseOverOrDragging() ? 0.6f : 0.29f));
        g.fillRoundedRectangle(r, 5);
        g.setColour(juce::Colour(0xffb3b2aa));
        g.drawRoundedRectangle(r, 5, 0.9f);
        chevron(g, 15, bounds.getCentreY()-4, 3, pi);
        chevron(g, 15, bounds.getCentreY()+5, 3, 0);
    }
    else
    {
        const auto region = juce::Rectangle<int>(x,y,w,h).toFloat();
        const float r = juce::jmin(region.getWidth(), region.getHeight()) * 0.363f;
        dial(g, region.getCentre(), r, fraction, s.getMinimum() < 0, isSilver(s),
             s.getComponentID() == "bloom", s.getComponentID() == "correctionAmount", s.isMouseOverOrDragging(), dials);
    }
    keyline(g, bounds, s.hasKeyboardFocus(true));
}

void VocalisLookAndFeel::drawLinearSlider(juce::Graphics& g, int x, int y, int w, int h, float pos,
                                          float, float, juce::Slider::SliderStyle, juce::Slider& s)
{
    const float mid = float(y) + float(h)*0.5f;
    g.setColour(divider);
    g.fillRoundedRectangle(float(x), mid-3, float(w), 6, 3);
    g.setColour(ink);
    g.fillRoundedRectangle(float(x), mid-3, juce::jmax(0.0f,pos-float(x)), 6, 3);
    g.fillEllipse(pos-9, mid-9, 18, 18);
    g.setColour(orange);
    g.fillEllipse(pos-3.5f, mid-3.5f, 7, 7);
    keyline(g, s.getLocalBounds().toFloat(), s.hasKeyboardFocus(true));
}

void VocalisLookAndFeel::positionComboBoxText(juce::ComboBox& b, juce::Label& label)
{
    const float k = juce::jlimit(0.8f,1.4f,juce::jmin(float(b.getHeight()) / 40.0f,
                                  float(b.getWidth()) / (b.getName() == "Scale" ? 189 : b.getName() == "Key" ? 112 : 212)));
    const int left = juce::roundToInt((b.getName() == "Scale" ? 65.0f : b.getName() == "Key" ? 53.0f : 48.0f)*k);
    label.setBorderSize(juce::BorderSize<int>(0));
    label.setBounds(left, 1, juce::jmax(0,b.getWidth()-left-juce::roundToInt(27*k)),b.getHeight());
    label.setFont(font(17.5f*k,true));
}

void VocalisLookAndFeel::drawComboBox(juce::Graphics& g, int width, int height, bool down,
                                     int, int, int, int, juce::ComboBox& b)
{
    const auto area = b.getLocalBounds().toFloat();
    const float k = juce::jlimit(0.8f,1.4f,juce::jmin(float(height) / 40.0f,
                                  float(width) / (b.getName() == "Scale" ? 189 : b.getName() == "Key" ? 112 : 212)));
    if (down || b.isPopupActive() || b.isMouseOver(true))
    {
        g.setColour(ink.withAlpha(down || b.isPopupActive() ? 0.12f : 0.05f));
        g.fillRoundedRectangle(area.reduced(1), 5);
    }
    if (b.getName() == "Preset")
    {
        g.setColour(ink);
        for (int i = -1; i <= 1; ++i) g.fillRoundedRectangle(19*k, area.getCentreY()+i*5*k-1, 14*k, 2*k, k);
    }
    else
        text(g,b.getName(),area.withTrimmedLeft(16*k),15.5f*k,muted,false,false,juce::Justification::centredLeft);
    chevron(g,float(width)-(b.getName()=="Preset" ? 22 : 20)*k, area.getCentreY(),4*k,0);
    keyline(g,area,b.hasKeyboardFocus(true));
}

void VocalisLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& b,
                                              const juce::Colour&, bool hover, bool down)
{
    const auto area = b.getLocalBounds().toFloat();
    if (b.getToggleState())
    {
        g.setColour(ink);
        g.fillRoundedRectangle(area.reduced(1),6);
    }
    else if (b.getName() == "Bypass") well(g,area,hover,down);
    else if (hover || down)
    {
        g.setColour(ink.withAlpha(down ? 0.12f : 0.05f));
        g.fillRoundedRectangle(area.reduced(1),5);
    }
    keyline(g,area,b.hasKeyboardFocus(true));
}

void VocalisLookAndFeel::drawButtonText(juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    const auto area = b.getLocalBounds().toFloat();
    const float k = juce::jlimit(0.78f, 1.4f, juce::jmin(area.getWidth()/120,area.getHeight()/40));
    if (b.getName() == "Bypass")
    {
        const float x = 23*k, y = area.getCentreY();
        juce::Path icon;
        icon.addCentredArc(x,y+k,7*k,7*k,0,0.67f,2*pi-0.67f,true);
        g.setColour(b.getToggleState() ? orange : ink);
        g.strokePath(icon,juce::PathStrokeType(2*k));
        g.drawLine(x,y-9*k,x,y+k,2*k);
        text(g,"Bypass",area.withTrimmedLeft(40*k),
             16.5f*k,b.getToggleState()?paper:ink,true,false,juce::Justification::centredLeft);
    }
    else chevron(g, area.getCentreX(), area.getCentreY(), 4.5f, b.getName()=="Previous preset" ? 0.5f*pi : -0.5f*pi);
}

void VocalisLookAndFeel::drawCornerResizer(juce::Graphics& g,int width,int height,bool over,bool down)
{
    const auto w = float(width), h = float(height);
    g.setColour(over || down ? warm : juce::Colour(0xff86867e));
    for (int j=0;j<3;++j)
        g.drawLine(w*(0.06f+0.22f*j),h*0.82f,w*0.82f,h*(0.06f+0.22f*j),1.0f);
}

juce::Font VocalisLookAndFeel::getPopupMenuFont() { return font(17); }
