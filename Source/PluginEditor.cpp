#include "PluginEditor.h"
#include <BinaryData.h>

using namespace VocalisTheme;
namespace
{
constexpr int customId = 100;
bool isGain(const StudioSlider& s) { return s.getComponentID()==ParameterIDs::inputGain || s.getComponentID()==ParameterIDs::outputGain; }
}

juce::String StudioSlider::getTextFromValue(double v)
{
    if (isGain(*this)) return signedValue(v," dB");
    if (getComponentID()==ParameterIDs::pitch || getComponentID()==ParameterIDs::formantShift)
        return signedValue(v," st");
    return percent(v);
}

double StudioSlider::getValueFromText(const juce::String& s)
{
    const auto trimmed = s.trim().replaceCharacter(',', '.');
    if (!trimmed.containsAnyOf("0123456789")) return getValue();
    const auto value = trimmed.startsWithChar('+') ? trimmed.substring(1).trimStart() : trimmed;
    return value.getDoubleValue();
}

bool StudioSlider::keyPressed(const juce::KeyPress& key)
{
    const int code=key.getKeyCode();
    if (code==juce::KeyPress::returnKey) { showTextBox(); return true; }
    if (key.getModifiers().isAnyModifierKeyDown() && !key.getModifiers().isShiftDown())
        return juce::Slider::keyPressed(key);
    const double step=key.getModifiers().isShiftDown() ? getInterval() : getMaximum()==100 ? 1.0 : 0.1;
    double val=getValue();
    if (code==juce::KeyPress::upKey || code==juce::KeyPress::rightKey) val+=step;
    else if (code==juce::KeyPress::downKey || code==juce::KeyPress::leftKey) val-=step;
    else if (code==juce::KeyPress::homeKey) val=getMinimum();
    else if (code==juce::KeyPress::endKey) val=getMaximum();
    else if (code==juce::KeyPress::pageUpKey) val+=10*step;
    else if (code==juce::KeyPress::pageDownKey) val-=10*step;
    else return juce::Slider::keyPressed(key);
    const ScopedDragNotification gesture(*this);
    setValue(val,juce::sendNotificationSync);
    return true;
}

void StudioSlider::mouseDown(const juce::MouseEvent& e)
{
    if (isGain(*this) && e.x<22 && e.mods.isLeftButtonDown() && e.getNumberOfClicks()==1)
    {
        const ScopedDragNotification gesture(*this);
        setValue(getValue()+(e.y<getHeight()/2 ? 0.5 : -0.5),juce::sendNotificationSync);
    }
    setMouseDragSensitivity(e.mods.isShiftDown()?2050:205);
    juce::Slider::mouseDown(e);
}

void StudioSlider::mouseDrag(const juce::MouseEvent& e)
{
    setMouseDragSensitivity(e.mods.isShiftDown()?2050:205);
    if (isHorizontal()) { juce::Slider::mouseDrag(e); return; }
    const float dx = e.position.x-e.getMouseDownPosition().getX();
    juce::Slider::mouseDrag(e.withNewPosition(juce::Point<float>(e.position.x-0.7f*dx,e.position.y)));
}

VocalisAudioProcessorEditor::VocalisAudioProcessorEditor(VocalisAudioProcessor& owner)
    : AudioProcessorEditor(owner), processor(owner),
      mark(juce::Drawable::createFromImageData(BinaryData::Bloom_svg,BinaryData::Bloom_svgSize)),
      wordmark(juce::Drawable::createFromImageData(BinaryData::Wordmark_svg,BinaryData::Wordmark_svgSize))
{
    jassert(mark!=nullptr && wordmark!=nullptr);
    setLookAndFeel(&lookAndFeel);
    int order=0;
    auto control=[&](juce::Component& c,const char* name)
    {
        c.setName(name);
        c.setTitle(name);
        c.setWantsKeyboardFocus(true);
        c.setExplicitFocusOrder(++order);
        addAndMakeVisible(c);
    };

    control(previous,"Previous preset");
    control(preset,"Preset");
    control(next,"Next preset");
    for (size_t i=0;i<PresetManager::factoryCount;++i)
        preset.addItem(PresetManager::factory()[i].name,int(i)+1);
    preset.addItem("Custom",customId);
    preset.setItemEnabled(customId,false);
    preset.setTooltip("Recall a factory sound. Your song key and scale are kept.");
    preset.onChange=[this]
    {
        const int selected = preset.getSelectedId();
        if (selected>=1 && selected<=int(PresetManager::factoryCount)) loadPreset(selected-1);
    };
    previous.onClick=[this]{loadPreset(lastFactory-1);};
    next.onClick=[this]{loadPreset(lastFactory+1);};
    control(keySelector,"Key");
    control(scaleSelector,"Scale");
    keySelector.addItemList({"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"},1);
    scaleSelector.addItemList({"Major","Minor","Chromatic"},1);
    keySelector.setTooltip("Song key. Chromatic tuning allows all twelve notes.");
    scaleSelector.setTooltip("Minor uses the natural minor scale.");
    keyAttachment=std::make_unique<State::ComboBoxAttachment>(owner.parameters,ParameterIDs::key,keySelector);
    scaleAttachment=std::make_unique<State::ComboBoxAttachment>(owner.parameters,ParameterIDs::scale,scaleSelector);
    control(bypass,"Bypass");
    bypass.setClickingTogglesState(true);
    bypass.setTooltip("Listen to the time-aligned original input.");
    bypassAttachment=std::make_unique<State::ButtonAttachment>(owner.parameters,ParameterIDs::bypass,bypass);

    auto attach=[&](StudioSlider& s, const char* id, const char* name, const char* tip, bool silver=false)
    {
        s.setComponentID(id);
        s.getProperties().set("silver",silver);
        s.setTooltip(tip);
        s.setSliderStyle(&s==&mix ? juce::Slider::LinearHorizontal : juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow,false,72,22);
        control(s,name);
        sliderAttachments.push_back(std::make_unique<State::SliderAttachment>(owner.parameters,id,s));
    };
    attach(tune[0],ParameterIDs::correctionAmount,"Correction","Strength of automatic tuning. Zero turns off correction and pitch detection.");
    attach(tune[1],ParameterIDs::retuneSpeed,"Retune","Higher values follow target notes faster.");
    attach(tune[2],ParameterIDs::noteTransition,"Transition","Higher values wait longer before switching target notes.");
    attach(tune[3],ParameterIDs::hardTune,"Hardness","Natural at zero. Increase for tighter, harder tuning.");
    attach(voice[0],ParameterIDs::pitch,"Pitch","Transpose the corrected vocal in semitones.",true);
    attach(voice[1],ParameterIDs::formantShift,"Formant","Change the vocal character independently of pitch.",true);
    attach(voice[2],ParameterIDs::formantPreserve,"Preserve","Compensate for changes in timbre caused by shifting pitch.",true);
    attach(movement[0],ParameterIDs::humanize,"Humanize","Keep natural movement during correction.",true);
    attach(movement[1],ParameterIDs::vibratoPreserve,"Vibrato","Retain the singer's vibrato during correction.",true);
    attach(movement[2],ParameterIDs::pitchDrift,"Drift","Retain subtle variations in the original pitch.",true);
    attach(movement[3],ParameterIDs::transitionSmoothness,"Smoothness","Ease retuning between notes.",true);
    attach(bloom,ParameterIDs::bloom,"Bloom","Adjust Humanize, Vibrato, Smoothness and Formant while preserving their base settings.");
    attach(input,ParameterIDs::inputGain,"Input","Gain into the processed path. Drag the arrows or type a value in dB.");
    attach(mix,ParameterIDs::dryWet,"Dry / Wet","Blend the original with the processed vocal.");
    attach(output,ParameterIDs::outputGain,"Output","Gain after the blend. Drag the arrows or type a value in dB.");
    addAndMakeVisible(history);
    addAndMakeVisible(readout);
    addAndMakeVisible(inputMeter);
    addAndMakeVisible(outputMeter);
    setResizable(true,true);
    setResizeLimits(900,700,1600,1200);
    setSize(1120,800);
    sendLookAndFeelChange();
    timerCallback();
    startTimerHz(25);
}

VocalisAudioProcessorEditor::~VocalisAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void VocalisAudioProcessorEditor::loadPreset(int index)
{
    const int total=int(PresetManager::factoryCount);
    processor.presets.apply(size_t((index+total)%total));
    refreshValues();
}

void VocalisAudioProcessorEditor::refreshValues()
{
    const int current=processor.presets.activeIndex();
    if (current>=0) lastFactory=current;
    const int id=current<0 ? customId : current+1;
    if (preset.getSelectedId()!=id) preset.setSelectedId(id,juce::dontSendNotification);
    readout.update({float(movement[0].getValue()),float(movement[1].getValue()),
                    float(movement[3].getValue()),float(voice[1].getValue())}, float(bloom.getValue()));
}

void VocalisAudioProcessorEditor::timerCallback()
{
    const float in=processor.inputPeak.exchange(0,std::memory_order_relaxed);
    inputMeter.setPeak(in);
    outputMeter.setPeak(processor.outputPeak.exchange(0,std::memory_order_relaxed));
    history.update(juce::Time::getMillisecondCounterHiRes()*0.001,
                   in>0.00001f ? processor.detectedPitchHz.load(std::memory_order_relaxed) : 0,
                   tune[0].getValue()>0, bypass.getToggleState());
    refreshValues();
}

juce::Rectangle<int> VocalisAudioProcessorEditor::area(float x,float y,float w,float h) const
{
    const float sx=float(getWidth())/1120, sy=float(getHeight())/800;
    return Rect(x*sx,y*sy,w*sx,h*sy).toNearestIntEdges();
}

void VocalisAudioProcessorEditor::resized()
{
    const float k=juce::jmin(float(getWidth())/1120,float(getHeight())/800);
    previous.setBounds(area(296,23,40,40));
    preset.setBounds(area(336,23,212,40));
    next.setBounds(area(548,23,40,40));
    keySelector.setBounds(area(629,23,112,40));
    scaleSelector.setBounds(area(741,23,189,40));
    bypass.setBounds(area(970,23,121,40));
    history.setBounds(area(26,83,1068,217));

    const auto rotary=[&](StudioSlider& s, float centre, float y, float width, float height, float boxHeight)
    {
        const auto bounds=area(centre-width*0.5f,y,width,height);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow,false,juce::jmin(bounds.getWidth(),juce::roundToInt(106*k)),
                          juce::jmax(20,juce::roundToInt(boxHeight*k)));
        s.setBounds(bounds);
    };
    for (size_t i=0;i<tune.size();++i) rotary(tune[i],119+float(i)*178,367,145,133,24);
    for (size_t i=0;i<voice.size();++i) rotary(voice[i],80+float(i)*99,570,94,100,22);
    for (size_t i=0;i<movement.size();++i) rotary(movement[i],402+float(i)*97,570,94,100,22);
    rotary(bloom,941,346,202,197,26);
    readout.setBounds(area(802,539,278,148));
    for (auto* s : {&input,&output})
    {
        const auto r=area(s==&input?207.0f:966.0f,716,118,31);
        s->setTextBoxStyle(juce::Slider::TextBoxRight,false,r.getWidth()-22,r.getHeight());
        s->setBounds(r);
    }
    mix.setTextBoxStyle(juce::Slider::TextBoxAbove,false,juce::roundToInt(81*k),juce::roundToInt(25*k));
    mix.setBounds(area(411,718,298,59));
    inputMeter.setBounds(area(38,753,284,14));
    outputMeter.setBounds(area(797,753,284,14));
}

void VocalisAudioProcessorEditor::paint(juce::Graphics& g)
{
    const float k=juce::jmin(float(getWidth())/1120,float(getHeight())/800);
    const auto box=[this](float x,float y,float w,float h){ return area(x,y,w,h).toFloat(); };
    const auto rule=[&](float x,float y,float x2,float y2,juce::Colour colour)
    {
        const float sx=float(getWidth())/1120, sy=float(getHeight())/800;
        g.setColour(colour);
        g.drawLine(x*sx,y*sy,x2*sx,y2*sy,k*0.9f);
    };
    g.fillAll(juce::Colour(0xffe0dfda));
    const auto bounds=getLocalBounds().toFloat();
    g.setGradientFill(juce::ColourGradient(juce::Colours::white,0,0,juce::Colour(0xff74736d),0,bounds.getHeight(),false));
    g.fillRoundedRectangle(bounds,17*k);
    juce::ColourGradient rim(juce::Colour(0xfffffefa),0,0,juce::Colour(0xffcfcec8),
                             getWidth()*0.304f,getHeight(),false);
    rim.addColour(0.5,juce::Colour(0xffdbdad3));
    g.setGradientFill(rim);
    g.fillRoundedRectangle(bounds.reduced(k).withTrimmedBottom(2*k),17*k);
    juce::ColourGradient plate(juce::Colour(0xfff3f2ec),bounds.getWidth()*0.15f,0,
                               juce::Colour(0xffdbdad3),bounds.getWidth()*0.32f,bounds.getHeight(),false);
    plate.addColour(0.25,juce::Colour(0xffe6e5df));
    plate.addColour(0.5,juce::Colour(0xffedede7));
    plate.addColour(0.75,juce::Colour(0xffe6e5df));
    g.setGradientFill(plate);
    g.fillRoundedRectangle(bounds.reduced(3*k).withTrimmedBottom(3*k),15*k);
    g.setColour(juce::Colours::white.withAlpha(0.52f));
    g.drawRoundedRectangle(bounds.reduced(3*k).withTrimmedBottom(3*k),14*k,k);

    if (mark!=nullptr)
    {
        mark->drawWithin(g,box(30,21,44,44),juce::RectanglePlacement::centred,1);
        mark->drawWithin(g,box(802,316,22,22),juce::RectanglePlacement::centred,1);
    }
    if (wordmark!=nullptr) wordmark->drawWithin(g,box(84,29,161,28),juce::RectanglePlacement::centred,1);
    well(g,box(295,22,294,42),false,false);
    well(g,box(628,22,303,42),false,false);
    for (int x:{336,548,741}) rule(float(x),24,float(x),62,juce::Colour(0xffc2c1bb));

    auto heading=[&](const char* title,float x,float y,float start,float end)
    {
        g.setColour(ink);
        g.setFont(font(14.5f*k,true).withExtraKerningFactor(0.09f));
        g.drawFittedText(title,area(x,y-14,start-x-6,20),juce::Justification::centredLeft,1);
        rule(start,y-4.4f,end,y-4.4f,juce::Colour(0xffaaa9a1));
    };
    heading("TUNING",39,332,110,734);
    heading("VOICE",39,530,100,318);
    heading("MOVEMENT",361,530,460,734);
    heading("BLOOM",836,332,902,1081);
    rule(339.5f,546,339.5f,672,divider);
    rule(766.5f,323,766.5f,677,divider);
    rule(767.5f,323,767.5f,677,juce::Colours::white.withAlpha(0.63f));
    auto names=[&](const auto& knobs,float centre,float height)
    {
        for (const auto& knob:knobs)
        {
            const auto r=knob.getBounds().toFloat();
            text(g,knob.getName(),{r.getX(),box(0,centre-11,0,22).getY(),r.getWidth(),box(0,0,0,22).getHeight()},
                 height*k,ink,true);
        }
    };
    names(tune,352,17);
    names(voice,556,16);
    names(movement,556,16);

    rule(3,703,1117,703,juce::Colour(0xffa5a59e));
    rule(3,704,1117,704,juce::Colours::white);
    g.setColour(juce::Colour(0x09262511));
    g.fillRoundedRectangle(box(3,705,1114,91),10*k);
    for (int x:{371,749}) rule(float(x),723,float(x),777,juce::Colour(0xffa5a49d));
    auto caption=[&](const StudioSlider& s,float x)
    {
        text(g,s.getName(),box(x,718,142,28),17*k,ink,true,false,juce::Justification::centredLeft);
    };
    caption(input,40);
    caption(mix,421);
    caption(output,799);
}
