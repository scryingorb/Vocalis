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
    const float split=163*k, x0=225*k, end=w-35*k, bottom=h-30*k;
    g.setColour(juce::Colour(0xff474842));
    g.drawLine(split,20*k,split,h-20*k,k);
    g.setColour(hz>0 ? amber : juce::Colour(0xff7c7b71));
    g.fillEllipse(25*k,30*k,7*k,7*k);
    text(g,"INPUT PITCH",{42*k,20*k,115*k,26*k},14*k,juce::Colour(0xffcbcbc3),false,true,juce::Justification::centredLeft);
    if (hz>0)
        text(g,note,{6*k,45*k,151*k,h-130*k},(note.length()>2 ? 66 : 81)*k,paper);
    else
    {
        g.setColour(paper);
        g.fillRect(62*k,(h-29*k)*0.5f-2.7f*k,41*k,5.4f*k);
    }
    const auto displayedCents = hz>0 ? (cents.startsWithChar('-') ? "-" : "+")
                                    + juce::String(cents.substring(1).getIntValue()) : juce::String("-");
    text(g,displayedCents+" cents",{3*k,h-92*k,158*k,30*k},16*k,
         hz>0 ? amber : juce::Colour(0xff989891),true,true);
    text(g,hz>0 ? juce::String(hz,1)+" Hz" : "- Hz",{3*k,h-43*k,158*k,25*k},14.5f*k,dim,false,true);

    // Keep the reference G3 to E4 grid stable until a phrase moves beyond it.
    float lo=55, hi=64;
    if (count != 0)
    {
        lo=hi=at(0).midi;
        for(size_t i=1;i<count;++i) { lo=juce::jmin(lo,at(i).midi); hi=juce::jmax(hi,at(i).midi); }
    }
    const float centre = lo>=54.5f && hi<=64.5f ? 59.5f : std::floor((lo+hi)*0.5f)+0.5f;
    const float range = juce::jmax(10.0f, 2*std::ceil(juce::jmax(hi-centre,centre-lo)));
    const auto yFor = [&](float midi) { return (h-k)*0.5f+(centre-midi)*(h-64*k)/range; };
    const int stride = juce::jmax(1,int(std::ceil(range/11)));
    for (int n=int(std::ceil(centre-range/2)); n<=int(std::floor(centre+range/2)); n+=stride)
    {
        const auto y=yFor(float(n));
        g.setColour(juce::Colour(0x13ffffff));
        g.drawLine(x0,y,w-17*k,y,0.7f*k);
        const auto name=noteName(n);
        if (stride>1 || !name.containsChar('#'))
            text(g,name,{split+3*k,y-8*k,x0-split-21*k,16*k},13*k,juce::Colour(0xffb6b5ac),false,true,juce::Justification::centredRight);
    }
    for (int i=0;i<=16;++i)
    {
        const float x=x0+(end-x0)*float(i)/16;
        g.setColour(juce::Colour(i%4==0 ? 0x26ffffff : 0x0dffffff));
        g.drawLine(x,17*k,x,bottom,0.8f*k);
        if (i%4==0)
            text(g,i==16 ? juce::String("NOW") : juce::String(i/4-4)+"s",
                 {x-25*k,bottom+3*k,50*k,20*k},12*k,juce::Colour(0xffadada3),false,true);
        else
        {
            g.setColour(juce::Colour(0x44eeeeee));
            g.drawLine(x,bottom+2*k,x,bottom+6*k,0.8f*k);
        }
    }
    if (message.isNotEmpty())
    {
        auto panel=Rect(juce::jmin(540*k,(end-x0)*0.8f),60*k).withCentre({(x0+end)/2+8*k,(h-k)/2});
        g.setColour(juce::Colour(0xff191a18));
        g.fillRoundedRectangle(panel,8*k);
        text(g,message,panel,22.3f*k,juce::Colour(0xffefeee8));
        return;
    }
    if (count == 0) return;
    // Only the centre path encodes pitch. Contours taper into the live cursor.
    // Cache the geometry once per frame and split the paths at unvoiced gaps.
    struct Sample { float x, y, width; bool start; };
    std::array<Sample,std::tuple_size<decltype(points)>::value> samples {};
    for (size_t i=0;i<count;++i)
    {
        const auto& p=at(i);
        const double f=1-(now-p.time)/duration;
        const double phase=now+4*f;
        const double spread=7+5.3*std::sin(phase*4.712)+2.4*std::cos(phase*11);
        samples[i]={x0+float(f)*(end-x0),yFor(p.midi),float(spread*(1-std::pow(f,30)))*k,
                    i==0 || p.time-at(i-1).time>0.075};
    }
    juce::Path trace, under, ribbons;
    auto append=[&](juce::Path& path,float offset,bool fill)
    {
        const auto yAt=[&](size_t i){ return samples[i].y+offset*samples[i].width; };
        for (size_t i=0;i<count;++i)
        {
            const float x=samples[i].x, y=yAt(i);
            if (samples[i].start)
            {
                path.startNewSubPath(x,fill ? bottom : y);
                if (fill) path.lineTo(x,y);
            }
            else
            {
                const float lastX=samples[i-1].x, lastY=yAt(i-1);
                const float dy=y-lastY, dx=(x-lastX)/3;
                const auto tangent=[](float a,float b) { return a*b>0 ? 2*a*b/(a+b) : 0.0f; };
                const float m0=samples[i-1].start ? dy : tangent(lastY-yAt(i-2),dy);
                const float m1=i+1==count || samples[i+1].start ? dy : tangent(dy,yAt(i+1)-y);
                path.cubicTo(lastX+dx,lastY+m0/3,x-dx,y-m1/3,x,y);
            }
            if (fill && (i+1==count || samples[i+1].start))
            {
                path.lineTo(x,bottom);
                path.closeSubPath();
            }
        }
    };
    append(under,0,true);
    append(trace,0,false);
    for (int j=-6;j<=6;++j) if (j!=0) append(ribbons,j*0.18f,false);
    juce::ColourGradient fill(juce::Colour(0x3bff6b29),0,20*k,juce::Colour(0x00ff4414),0,bottom+13*k,false);
    fill.addColour(0.5,juce::Colour(0x20ff461b));
    g.setGradientFill(fill);
    g.fillPath(under);
    g.setColour(juce::Colour(0x45ff621c));
    g.strokePath(ribbons,juce::PathStrokeType(0.75f*k,juce::PathStrokeType::curved));
    g.setColour(juce::Colour(0x21ff5c18));
    g.strokePath(trace,juce::PathStrokeType(7*k,juce::PathStrokeType::curved));
    juce::ColourGradient light(juce::Colour(0x70ff5113),x0,0,juce::Colour(0xffff8a41),end,0,false);
    light.addColour(0.2,juce::Colour(0xffff6324));
    light.addColour(0.67,juce::Colour(0xffff6927));
    g.setGradientFill(light);
    g.strokePath(trace,juce::PathStrokeType(2.3f*k,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xbd171815),x0,0,juce::Colour(0x00171815),x0+100*k,0,false));
    g.fillRect(x0-k,8*k,101*k,bottom-8*k);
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
