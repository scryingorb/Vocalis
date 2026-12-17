#include "Readouts.h"
#include "../dsp/BloomMapping.h"

using namespace VocalisTheme;

LevelMeter::LevelMeter(const juce::String& title)
{
    setName(title+" peak meter");
    setInterceptsMouseClicks(false,false);
}

void LevelMeter::setPeak(float next)
{
    peak = juce::jmax(peak*0.82f, std::isfinite(next) ? juce::jlimit(0.0f,2.0f,next) : 0.0f);
    if (peak<0.001f) peak=0;
    const float db = peak>0 ? 20.0f*std::log10(peak) : -60.0f;
    const int value = peak>=1 ? 38 : juce::jlimit(0,37,int(std::ceil((db+60)*37/60)));
    if (value != lit) { lit=value; repaint(); }
}

void LevelMeter::paint(juce::Graphics& g)
{
    const auto r=getLocalBounds().toFloat();
    g.setColour(juce::Colour(0xff2b2a27));
    g.fillRoundedRectangle(r,3);
    const float step = (r.getWidth()-4)/38;
    for (int i=0;i<38;++i)
    {
        g.setColour(juce::Colour(i>=lit ? 0xff4d4d47 : i>=36 ? 0xffff4822 : i>=30 ? 0xffffa341 : 0xffffdb99));
        g.fillRoundedRectangle(2.8f+step*i,2,step-1.55f,r.getHeight()-4,0.7f);
    }
}

BloomReadout::BloomReadout()
{
    setName("Bloom values");
    setInterceptsMouseClicks(false,false);
}

void BloomReadout::update(Values bases, float bloom)
{
    if (previous==bloom && bases==base) return;
    base=bases;
    previous=bloom;
    // Share the processor's exact mapping. Never feed effective values back to attachments.
    const auto result = BloomMapping::apply(bloom, {base[0],base[1],0,base[2]}, base[3]);
    effective = {result.humanizer.amount,result.humanizer.vibrato,result.humanizer.smoothness,result.formant};
    setDescription("With Bloom, Humanize "+percent(effective[0])+", Vibrato "+percent(effective[1])
                   +", Smoothness "+percent(effective[2])+", Formant "+signedValue(effective[3]," st"));
    repaint();
}

void BloomReadout::paint(juce::Graphics& g)
{
    const float w=float(getWidth()), sx=w/278, sy=float(getHeight())/148;
    const float k=juce::jmin(sx,sy);
    const auto right=juce::Justification::centredRight;
    text(g,"BASE",{88*sx,1*sy,76*sx,20*sy},12.8f*k,muted,false,true,right);
    text(g,"WITH BLOOM",{184*sx,1*sy,94*sx,20*sy},12.8f*k,muted,false,true,right);
    constexpr const char* names[]={"Humanize","Vibrato","Smoothness","Formant"};
    for (size_t i=0;i<4;++i)
    {
        const auto y=(24+float(i)*32)*sy;
        g.setColour(i==0?divider:ink.withAlpha(0.16f));
        g.drawLine(0,y,w,y,0.85f*k);
        const auto stringFor = [i](float v) { return i==3 ? signedValue(v," st") : percent(v); };
        text(g,names[i],{0,y+sy,89*sx,32*sy},16*k,ink,false,false,juce::Justification::centredLeft);
        text(g,stringFor(base[i]),{90*sx,y+sy,76*sx,32*sy},14.5f*k,muted,false,true,right);
        g.setColour(juce::Colour(0xff76746f));
        g.drawLine(178*sx,y+16*sy,190*sx,y+16*sy,k);
        for (float sign : {-1.0f,1.0f})
            g.drawLine(187*sx,y+16*sy+sign*3*k,190*sx,y+16*sy,1.1f*k);
        text(g,stringFor(effective[i]),{196*sx,y+sy,82*sx,32*sy},15*k,ink,true,true,right);
    }
}
