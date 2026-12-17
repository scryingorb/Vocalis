#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <limits>
#include <set>
#include <juce_audio_utils/juce_audio_utils.h>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <vector>

void processWithoutAllocations(juce::AudioProcessor&,juce::AudioBuffer<float>&,juce::MidiBuffer&,bool);
namespace {
void check(bool b,const char* message){if(!b)throw std::runtime_error(message);}
void writeSnapshot(juce::Component& editor,const juce::String& name)
{
    auto snapshot=editor.createComponentSnapshot(editor.getLocalBounds());
    juce::FileOutputStream stream(juce::File::getCurrentWorkingDirectory().getChildFile(name));stream.setPosition(0);stream.truncate();
    juce::PNGImageFormat png;check(png.writeImageToStream(snapshot,stream),"UI image export failed");
}
void layoutTests()
{
    PitchHistory history;
    history.update(0,220*std::pow(2.f,-.07f/12),true,false);
    check(history.noteText()=="A3" && history.centsText()=="-07","Pitch note or cents");
    history.update(.04,440,true,false);
    check(history.noteText()=="A4" && history.centsText()=="+00","Pitch zero cents");
    history.update(.08,std::numeric_limits<float>::quiet_NaN(),true,false);
    check(history.noteText()=="--" && history.pointCount()==2,"Invalid detector input");
    history.update(4.05,0,true,false);
    check(history.pointCount()==0,"History exceeded four seconds");
    history.update(4.09,220,true,false);
    history.update(4.13,220,false,false);
    check(history.pointCount()==0 && history.centsText()=="--","Correction off left stale history");
    history.update(4.17,330,true,false);
    history.update(4.21,330,true,true);
    check(history.pointCount()==0 && history.noteText()=="--","Bypass left stale pitch");
    LevelMeter meter("Input");
    meter.setPeak(1.2f);
    check(meter.segments()==38,"Clip segment");
    for(int i=0;i<60;++i) meter.setPeak(0);
    check(meter.segments()==0,"Meter did not return to silence");
    BloomReadout table;
    table.update({20,30,50,-1},100);
    check(table.effectiveValues()==BloomReadout::Values{68,65,77.5f,-.25f},"Macro display diverged from mapping");
    table.update({20,30,50,6},100);
    check(table.effectiveValues()[3]==6,"Formant readout exceeded range");
    table.update({20,30,50,-1},0);
    check(table.effectiveValues()==BloomReadout::Values{20,30,50,-1},"Macro changed base values");

    table.update({60,70,65,.75f},75);
    const auto airy=table.effectiveValues();
    check(VocalisTheme::percent(airy[0])=="78%" && VocalisTheme::percent(airy[1])=="81.3%"
          && VocalisTheme::percent(airy[2])=="79.4%" && VocalisTheme::signedValue(airy[3]," st")=="+1.31 st",
          "Airy comparison must match the reference display");
    VocalisAudioProcessor p;
    std::unique_ptr<juce::AudioProcessorEditor> editor(p.createEditor());
    check(editor->isResizable(),"Editor not resizable");
    check(editor->getWidth()==1120 && editor->getHeight()==800,"Default design size changed");
    writeSnapshot(*editor,"Vocalis-idle.png");
    auto set=[&](const char* id,float v)
    {
        auto* param=p.parameters.getParameter(id);
        param->setValueNotifyingHost(param->convertTo0to1(v));
    };
    set(ParameterIDs::key,9); set(ParameterIDs::scale,1);
    juce::ComboBox* menu=nullptr;
    StudioSlider* bloom=nullptr;
    for(auto* child:editor->getChildren())
    {
        if(child->getName()=="Preset") menu=dynamic_cast<juce::ComboBox*>(child);
        if(child->getComponentID()==ParameterIDs::bloom) bloom=dynamic_cast<StudioSlider*>(child);
    }
    check(menu && bloom,"Missing Bloom or preset");
    check(bloom->getValueFromText("+13.5%")==13.5 && bloom->getValueFromText("13,5")==13.5
          && bloom->getValueFromText("")==bloom->getValue(),"Numeric entry failed");
    menu->setSelectedId(1,juce::sendNotificationSync);
    check(p.presets.activeIndex()==0 && std::abs(bloom->getValue()-15)<0.01,"Factory slider attachment");
    const float base=p.parameters.getRawParameterValue(ParameterIDs::humanize)->load();
    bloom->keyPressed(juce::KeyPress(juce::KeyPress::endKey));
    check(p.parameters.getRawParameterValue(ParameterIDs::bloom)->load()==100,"Bloom key edit did not reach host");
    check(p.parameters.getRawParameterValue(ParameterIDs::humanize)->load()==base,"Macro overwrote Humanize");
    check(p.presets.activeIndex()==-1,"Manual change must be Custom");
    menu->setSelectedId(6,juce::sendNotificationSync);
    check(p.presets.activeIndex()==5,"Airy preset");
    for(auto* child:editor->getChildren())
    {
        if(auto* plot=dynamic_cast<PitchHistory*>(child))
        {
            // Sample the design's test melody at the real display rate, ending on G3.
            // The production editor always gets its pitch from the input detector.
            constexpr int notes[]={57,60,59,57,55,57,59,60,64,62,60,59,57};
            constexpr double tau=juce::MathConstants<double>::twoPi;
            for(int n=0;n<=100;++n)
            {
                const double t=3.07-(100-n)*0.04;
                const double u=std::fmod(t+8.0,8.0)*1.5;
                const int i=int(u);
                const double r=juce::jlimit(0.,1.,(u-i-.71)/.28);
                const double midi=notes[i]+(notes[i+1]-notes[i])*r*r*(3-2*r)
                    +.215*std::sin(t*tau*4.75+.32*std::sin(t*tau*2.25))
                    +.105*std::sin(t*tau*1.125)+.04*std::cos(t*tau*11)+.04;
                plot->update(t,float(440*std::pow(2.0,(midi-69)/12)),true,false);
            }
            check(plot->pointCount()==101 && plot->noteText()=="G3","Unexpected reference phrase");
        }
        if(auto* bar=dynamic_cast<LevelMeter*>(child))
            bar->setPeak(bar->getName().startsWith("Input") ? .164f : .046f);
    }
    for(auto size:{juce::Point<int>{900,700},{1000,750},{1000,800},{1120,800},{1120,900},{1600,1200},{1450,850},{900,1200},{1600,700}})
    {
        editor->setSize(size.x,size.y);
        std::vector<juce::Component*> interactive;
        std::set<juce::String> sliderIDs;
        for(auto* child:editor->getChildren())
        {
            if(!child->isVisible())continue;
            check(editor->getLocalBounds().contains(child->getBounds()),"Resized child outside editor");
            if(dynamic_cast<juce::Slider*>(child)||dynamic_cast<juce::ComboBox*>(child)||dynamic_cast<juce::Button*>(child))
            {
                const bool arrow=child->getName()=="Previous preset" || child->getName()=="Next preset";
                check(child->getWidth()>=(arrow ? 30 : 60) && child->getHeight()>=26,"Control too small after resize");
                interactive.push_back(child);
            }
            if(auto* slider=dynamic_cast<juce::Slider*>(child))
            {
                check(sliderIDs.insert(slider->getComponentID()).second &&
                      p.parameters.getParameter(slider->getComponentID())!=nullptr,"Duplicate or unbound slider");
                bool foundValueField=false;
                for(auto* sliderChild:slider->getChildren())
                    if(auto* valueField=dynamic_cast<juce::Label*>(sliderChild))
                    {
                        foundValueField=true;
                        if (child->getComponentID()==ParameterIDs::inputGain || child->getComponentID()==ParameterIDs::outputGain)
                        {
                            const auto k=VocalisTheme::gainScale(*valueField);
                            const auto font=VocalisTheme::font(juce::jlimit(12.f,23.f,15.5f*k),false,true);
                            for (double limit : {-24.0,24.0})
                            {
                                juce::GlyphArrangement glyphs;
                                glyphs.addLineOfText(font,slider->getTextFromValue(limit),0,0);
                                check(glyphs.getBoundingBox(0,-1,true).getWidth() <= valueField->getWidth()-2-9*k,
                                      "Gain digits or dB clipped at range limit");
                            }
                        }
                        check(valueField->isVisible()&&valueField->isEditable(),"Slider value field is not editable");
                        check(slider->getLocalBounds().contains(valueField->getBounds()),"Slider value field outside control");
                        check(valueField->getWidth()>=slider->getTextBoxWidth()
                              &&valueField->getHeight()>=slider->getTextBoxHeight(),"Slider value field compressed after resize");
                    }
                check(foundValueField,"Slider value field missing");
            }
        }
        for(size_t i=0;i<interactive.size();++i)for(size_t j=i+1;j<interactive.size();++j)
            check(!interactive[i]->getBounds().intersects(interactive[j]->getBounds()),"Interactive controls overlap");
        check(sliderIDs.size()==15 && interactive.size()==21,"Expected 18 parameters, selector and two arrows");
        std::vector<int> focusOrders;
        for(auto* control:interactive)
        {
            check(control->getWantsKeyboardFocus(),"Control missing keyboard access");
            focusOrders.push_back(control->getExplicitFocusOrder());
        }
        std::sort(focusOrders.begin(),focusOrders.end());
        for(size_t i=0;i<focusOrders.size();++i)
            check(focusOrders[i]==int(i)+1,"Keyboard order is missing or duplicated");
        writeSnapshot(*editor,"Vocalis-ui-"+juce::String(size.x)+"x"+juce::String(size.y)+".png");
    }
}
void unchangedAudioTests()
{
    // Compare against the actual Phase 7 DLL copied before any Phase 8 changes.
    auto baseline=juce::File::getCurrentWorkingDirectory().getChildFile("phase8-baseline/Vocalis.vst3");
    if(!baseline.exists()){std::cout<<"SKIP: historical Phase 7 binary comparison (baseline bundle absent)\n";return;}
    juce::VST3PluginFormat format;juce::OwnedArray<juce::PluginDescription> descriptions;
    format.findAllTypesForFile(descriptions,baseline.getFullPathName());check(descriptions.size()==1,"Baseline VST3 discovery");
    juce::String error;auto old=format.createInstanceFromDescription(*descriptions[0],48000,256,error);
    check(old!=nullptr,"Baseline VST3 load failed");
    check(old->getParameters().size()==18,"Baseline parameter layout changed");
    for(double rate:{44100.,48000.,88200.,96000.})for(size_t preset=0;preset<PresetManager::factoryCount;++preset)
    {
        VocalisAudioProcessor current;current.presets.apply(preset);
        for(int i=0;i<18;++i)old->getParameters()[i]->setValueNotifyingHost(current.getParameters()[i]->getValue());
        current.prepareToPlay(rate,511);old->prepareToPlay(rate,511);old->reset();
        check(current.getLatencySamples()==old->getLatencySamples(),"UI change altered host latency");
        std::unique_ptr<juce::AudioProcessorEditor> editor(current.createEditor());
        juce::AudioBuffer<float> a(2,511),b(2,511);juce::MidiBuffer midi;
        for(int block=0;block<100;++block)
        {
            for(int ch=0;ch<2;++ch)for(int i=0;i<511;++i)
            {
                const double phase=6.283185307179586*(block*511+i)*(ch==0?225:330)/rate;
                const float x=float(.08*std::sin(phase)+.025*std::sin(phase*2));a.setSample(ch,i,x);b.setSample(ch,i,x);
            }
            processWithoutAllocations(*old,a,midi,false);processWithoutAllocations(current,b,midi,false);
            for(int ch=0;ch<2;++ch)for(int i=0;i<511;++i)
                check(a.getSample(ch,i)==b.getSample(ch,i),"Redesign changed audio versus Phase 7 binary");
            // Consume meter data as the UI does; it must not change future audio.
            check(current.inputPeak.exchange(0)>=0&&current.outputPeak.exchange(0)>=0,"Invalid meter telemetry");
        }
        old->releaseResources();
    }
    std::cout<<"PASS: sample-exact audio versus Phase 7 VST3 across all presets/rates\n";
}
}
void runUiTests()
{
    layoutTests();unchangedAudioTests();
    std::cout<<"PASS: studio layouts, pitch history, meters and Bloom\n";
}

/** Compare the shipped plugin wrappers through the same host, independently of the
    source-level rendering tests above. Use full bundle paths, not the inner DLL. */
void compareEditorBuilds(const juce::String& before, const juce::String& after)
{
    check(before!=after,"Two distinct VST3 bundles are required");
    juce::VST3PluginFormat format;
    auto openPlugin=[&](const juce::String& path)
    {
        juce::OwnedArray<juce::PluginDescription> types;
        format.findAllTypesForFile(types,path);
        check(types.size()==1,"Could not discover comparison plugin");
        juce::String error;
        auto plugin=format.createInstanceFromDescription(*types[0],48000,511,error);
        check(plugin!=nullptr,"Could not instantiate comparison plugin");
        check(plugin->getParameters().size()==18,"VST3 parameter count changed");
        return plugin;
    };
    const auto original=openPlugin(before);
    const auto redesigned=openPlugin(after);
    VocalisAudioProcessor controls;
    for(int i=0;i<18;++i)
    {
        const auto name=original->getParameters()[i]->getName(128);
        check(name==redesigned->getParameters()[i]->getName(128),"Host parameter order changed");
        check(name==controls.getParameters()[i]->getName(128),"Preset to host mapping changed");
    }
    for(double rate : {44100.,48000.,88200.,96000.})
    {
        for(size_t index=0;index<PresetManager::factoryCount;++index)
        {
            controls.presets.apply(index);
            for(int i=0;i<18;++i)
            {
                const auto value=controls.getParameters()[i]->getValue();
                original->getParameters()[i]->setValueNotifyingHost(value);
                redesigned->getParameters()[i]->setValueNotifyingHost(value);
            }
            original->prepareToPlay(rate,511);
            redesigned->prepareToPlay(rate,511);
            original->reset();
            redesigned->reset();
            check(original->getLatencySamples()==redesigned->getLatencySamples(),"Host latency changed");
            juce::AudioBuffer<float> a(2,511), b(2,511);
            juce::MidiBuffer midi;
            double energy=0;
            for(int block=0;block<100;++block)
            {
                for(int ch=0;ch<2;++ch)
                    for(int i=0;i<511;++i)
                    {
                        const double phase=juce::MathConstants<double>::twoPi*(block*511+i)*(ch==0?225:330)/rate;
                        const float x=float(.08*std::sin(phase)+.025*std::sin(phase*2));
                        a.setSample(ch,i,x);
                        b.setSample(ch,i,x);
                    }
                original->processBlock(a,midi);
                redesigned->processBlock(b,midi);
                for(int ch=0;ch<2;++ch)
                    for(int i=0;i<511;++i)
                    {
                        const auto sample=a.getSample(ch,i);
                        check(std::isfinite(sample) && sample==b.getSample(ch,i),"Audio output differs from the previous editor");
                        energy+=sample*sample;
                    }
            }
            check(energy>0.01,"Comparison produced silence");
            original->releaseResources();
            redesigned->releaseResources();
        }
        std::cout<<"PASS: matching audio samples and latency for all nine factory presets at "<<rate<<" Hz\n";
    }
}
