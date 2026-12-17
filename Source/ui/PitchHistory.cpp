#include "PitchHistory.h"

using namespace VocalisTheme;
namespace
{
juce::String noteName(int n)
{
    static constexpr const char* names[] = {"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
    return names[(n % 12 + 12) % 12] + juce::String(int(std::floor(n / 12.0)) - 1);
}
}

PitchHistory::PitchHistory()
{
    setName("Input pitch");
    setTitle("Detected input note and last four seconds of pitch");
    setInterceptsMouseClicks(false,false);
}

void PitchHistory::update(double seconds, float inputHz, bool enabled, bool bypassed)
{
    const auto oldCount = count;
    const auto oldMessage = message;
    if (!enabled || bypassed || seconds < now) count = 0;
    now = seconds;
    while (count > 0 && now - at(0).time > duration)
    {
        first = (first+1)%points.size();
        --count;
    }
    hz = enabled && !bypassed && std::isfinite(inputHz) && inputHz >= 1 && inputHz < 24000 ? inputHz : 0;
    if (hz > 0)
    {
        const double midi = 69 + 12 * std::log2(double(hz)/440.0);
        const auto nearest = juce::roundToInt(midi);
        const auto offset = juce::roundToInt((midi-nearest)*100);
        note = noteName(nearest);
        cents = (offset < 0 ? "-" : "+") + juce::String(std::abs(offset)).paddedLeft('0',2);
        if (count == points.size())
        {
            first = (first+1)%points.size();
            --count;
        }
        points[(first+count)%points.size()] = {now,float(midi)};
        ++count;
        message.clear();
    }
    else
    {
        note = cents = "--";
        message = bypassed ? "Bypassed" : !enabled ? "Raise Correction to track pitch"
                                                   : count == 0 ? "Waiting for input" : "";
    }
    if (count > 0 || oldCount > 0 || oldMessage != message) repaint();
}

void PitchHistory::paint(juce::Graphics& g)
{
    const float w = float(getWidth()), h = float(getHeight());
    if (w < 10 || h < 10) return;
    const float k = juce::jmin(w/1068.0f,h/217.0f);
    const float inset = 2*k;
    auto bounds = getLocalBounds().toFloat();
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff878781),0,0,paper,0,h,false));
    g.fillRoundedRectangle(bounds,13*k);
    g.setColour(juce::Colour(0xff0c0c0b));
    g.fillRoundedRectangle(bounds.reduced(inset),11*k);
    juce::ColourGradient bg(juce::Colour(0xff252523),0,0,juce::Colour(0xff111211),w*0.7f,h*2,false);
    bg.addColour(0.5,juce::Colour(0xff161715));
    g.setGradientFill(bg);
    g.fillRoundedRectangle(bounds.reduced(3*k),10*k);

    const juce::Colour amber(0xffff672b), dim(0xffbcbcb3);
    const float split=163*k, x0=225*k, end=w-35*k, bottom=h-28*k;
    g.setColour(juce::Colour(0xff474842));
    g.drawLine(split,20*k,split,h-20*k,k);
    g.setColour(hz>0 ? amber : muted);
    g.fillEllipse(25*k,30*k,7*k,7*k);
    text(g,"INPUT PITCH",{40*k,20*k,115*k,26*k},15*k,dim,false,true,juce::Justification::centredLeft);
    text(g,note,{6*k,43*k,151*k,h-130*k},(note.length()>2?63:78)*k,paper);
    text(g,cents+" cents",{3*k,h-90*k,158*k,30*k},18*k,hz>0?amber:dim,true,true);
    text(g,hz>0 ? juce::String(hz,1)+" Hz" : "-- Hz",{3*k,h-40*k,158*k,25*k},16*k,dim,false,true);

    // Anchor around the visible range, with at least ten semitones of space.
    float lo=55, hi=64;
    if (count != 0)
    {
        lo=hi=at(0).midi;
        for(size_t i=1;i<count;++i) { lo=juce::jmin(lo,at(i).midi); hi=juce::jmax(hi,at(i).midi); }
    }
    const float centre = std::floor((lo+hi)*0.5f)+0.5f;
    const float range = juce::jmax(10.0f, 2*std::ceil(juce::jmax(hi-centre,centre-lo)));
    const auto yFor = [&](float midi) { return (bottom+24*k)*0.5f+(centre-midi)*(bottom-48*k)/range; };
    const int stride = juce::jmax(1,int(std::ceil(range/11)));
    for (int n=int(std::ceil(centre-range/2)); n<=int(std::floor(centre+range/2)); n+=stride)
    {
        const auto y=yFor(float(n));
        g.setColour(juce::Colour(0x18ffffff));
        g.drawLine(x0,y,w-17*k,y,0.8f*k);
        const auto name=noteName(n);
        if (stride>1 || !name.containsChar('#'))
            text(g,name,{split+3*k,y-8*k,x0-split-19*k,16*k},14*k,dim,false,true,juce::Justification::centredRight);
    }
    for (int i=0;i<=16;++i)
    {
        const float x=x0+(end-x0)*float(i)/16;
        g.setColour(juce::Colour(i%4==0 ? 0x26ffffff : 0x0dffffff));
        g.drawLine(x,16*k,x,bottom,0.85f*k);
        if (i%4==0)
            text(g,i==16 ? juce::String("NOW") : juce::String(i/4-4)+"s",
                 {x-25*k,bottom+1,50*k,20*k},13*k,dim,false,true);
    }
    if (message.isNotEmpty())
    {
        auto panel=Rect(juce::jmin(540*k,(end-x0)*0.8f),60*k).withCentre({(x0+end)/2,h/2});
        g.setColour(juce::Colour(0xff191a18));
        g.fillRoundedRectangle(panel,8*k);
        text(g,message,panel,23*k,paper);
        return;
    }
    if (count == 0) return;
    const auto xFor = [&](const Point& p) { return end-float((now-p.time)/duration)*(end-x0); };
    juce::Path trace, under;
    float lastX=0;
    for (size_t i=0;i<count;++i)
    {
        const auto& p=at(i);
        const auto x=xFor(p), y=yFor(p.midi);
        if (i==0 || p.time-at(i-1).time>0.075)
        {
            if (i!=0) { under.lineTo(lastX,bottom); under.closeSubPath(); }
            trace.startNewSubPath(x,y);
            under.startNewSubPath(x,bottom);
        }
        else trace.lineTo(x,y);
        under.lineTo(x,y);
        lastX=x;
    }
    under.lineTo(lastX,bottom);
    under.closeSubPath();
    g.setGradientFill(juce::ColourGradient(juce::Colour(0x43ff6b29),0,18*k,juce::Colour(0x00ff4414),0,bottom,false));
    g.fillPath(under);
    g.setColour(juce::Colour(0x24ff5c18));
    g.strokePath(trace,juce::PathStrokeType(7*k,juce::PathStrokeType::curved));
    juce::ColourGradient light(juce::Colour(0x55ff5113),x0,0,juce::Colour(0xffff8a41),end,0,false);
    light.addColour(0.21,amber);
    g.setGradientFill(light);
    g.strokePath(trace,juce::PathStrokeType(2.4f*k,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
    if (hz>0)
    {
        const auto y=yFor(at(count-1).midi);
        g.setColour(amber.withAlpha(0.5f));
        g.drawLine(end,16*k,end,bottom,k);
        g.setGradientFill(juce::ColourGradient(amber.withAlpha(0.68f),end,y,amber.withAlpha(0.0f),end+18*k,y,true));
        g.fillEllipse(end-18*k,y-18*k,36*k,36*k);
        g.setColour(amber);
        g.fillEllipse(end-5*k,y-5*k,10*k,10*k);
        g.setColour(juce::Colour(0xfffff4d4));
        g.fillEllipse(end-2.9f*k,y-2.9f*k,5.8f*k,5.8f*k);
    }
}
