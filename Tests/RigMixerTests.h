#pragma once
#include "PluginProcessor.h"
#include <cmath>
#include <iostream>
#include <memory>
#include <stdexcept>

namespace rigMixerTests {
inline void check(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}

inline void run() {
    using namespace spectralforge;
    constexpr int frames=256;
    auto processor=std::make_unique<ChimeraProcessor>();
    auto& p=*processor;
    const auto set=[&](const juce::String& id,float value){
        auto* q=p.parameters().getParameter(id);
        check(q!=nullptr,"Missing mixer parameter");
        q->setValueNotifyingHost(q->convertTo0to1(value));
    };
    const auto trim=[&](int lane){return p.parameters().getRawParameterValue(mixerTrimID(lane))->load();};
    for(int lane=0;lane<3;++lane){
        const auto n=juce::String(lane+1);
        set("ampon"+n,0);set("cab"+n,0);
        check(std::abs(trim(lane))<.001f,"Mixer must start at unity");
    }
    set("mode",0);set("gateon",0);set("output",-12);set("level1",-3);
    set(ampNativeModelID(0),2);set(ampNativeEnabledID(0),0);
    p.setRateAndBufferSizeDetails(48000,frames);p.prepareToPlay(48000,frames);

    // Integer cycles make the final block independent of latency. Bypass
    // head and cab coloration to isolate the post-cabinet level stages.
    const auto play=[&](int cycles=2,int blocks=24){
        juce::AudioBuffer<float> b(2,frames);juce::MidiBuffer midi;
        for(int k=0;k<blocks;++k){
            for(int n=0;n<frames;++n){
                const float x=.04f*std::sin(juce::MathConstants<float>::twoPi*float(cycles*n)/frames);
                b.setSample(0,n,x);b.setSample(1,n,x);
            }
            p.processBlock(b,midi);
        }
        return b.getRMSLevel(0,0,frames);
    };
    const auto withinTolerance=[](float value,float expected){
        return std::abs(value-expected)<.003f*expected;
    };
    const auto minusSix=juce::Decibels::decibelsToGain(-6.f);
    const auto legacy=play();
    check(legacy>.0001f && p.rigMeter(0)==0.f,"Mixer metered with no observer or legacy fixture was silent");
    set("rigFader1",-6);p.observeRigLevels(true);
    check(withinTolerance(play(2,64),legacy*minusSix),"Legacy fader did not reduce RMS by 6 dB");
    const auto peak=p.rigMeter(0);
    check(peak>0 && p.rigMeter(1)==0.f && p.rigMeter(2)==0.f,"Classic metered the wrong lanes");
    set("rigFader1",0);p.observeRigLevels(true);p.observeRigLevels(false);
    check(withinTolerance(play(),legacy) && withinTolerance(p.rigMeter(0)*minusSix,peak),"Lane meter ignored fader or lost a second observer");

    set(ampNativeEnabledID(0),1);
    const auto native=play();
    check(withinTolerance(native*juce::Decibels::decibelsToGain(-3.f),legacy),"Native path inherited legacy Level");
    set("rigFader1",-6);
    check(withinTolerance(play(),native*minusSix),"Native fader did not reduce RMS by 6 dB");
    set("rigFader1",0);set("mode",1);set("dualtype",0);set("dualblend",.5f);
    // Ignore the amp/cab switch transient, since held peaks decay over 400 ms.
    p.observeRigLevels(false);play();p.observeRigLevels(true);
    const auto dual=play(2,64);
    std::cout<<"MEASURE RMS legacy "<<legacy<<" native "<<native<<" dual "<<dual
             <<" peak 1 "<<p.rigMeter(0)<<" peak 2 "<<p.rigMeter(1)<<"\n";
    check(withinTolerance(dual,native) && withinTolerance(p.rigMeter(0),p.rigMeter(1)),"Dual weights or lane meters disagree");
    set("rigFader2",-6);
    check(withinTolerance(play(),dual*(1.f+minusSix)*.5f),"Second fader changed first rig");
    set("solo2",1);
    check(withinTolerance(play(),dual*minusSix*.5f),"Solo changed blend weight or passed another rig");
    set("mute2",1);
    check(play()<1.e-6f,"Muted solo lane leaked into the main mix");
    set("mute2",0);set("solo2",0);set("rigFader2",0);set("polarity2",1);
    check(play()<1.e-6f,"Opposite polarity did not cancel matching rigs");
    set("polarity2",0);set("mode",2);set("solo3",1);
    const auto high=play(16);
    check(high>.0001f && p.rigMeter(2)>0.f,"Matrix high band did not play");
    p.observeRigLevels(false);const auto frozen=p.rigMeter(2);
    set("rigFader3",-6);
    check(withinTolerance(play(16),high*minusSix) && p.rigMeter(2)==frozen,"Third fader or observer shutdown failed");

    set("rigFader1",-22.6f);set("rigFader2",4.3f);
    juce::MemoryBlock saved;
    check(p.tryGetStateInformation(saved),"Could not save mixer state");
    for(int i=0;i<3;++i)set(mixerTrimID(i),0);
    p.setStateInformation(saved.getData(),int(saved.getSize()));
    check(std::abs(trim(0)+22.6f)<.001f && std::abs(trim(1)-4.3f)<.001f && std::abs(trim(2)+6.f)<.001f,
          "A mixer fader failed to restore");
    auto xml=juce::AudioProcessor::getXmlFromBinary(saved.getData(),int(saved.getSize()));
    check(xml!=nullptr,"Invalid mixer session");
    auto tree=juce::ValueTree::fromXml(*xml);
    for(int i=tree.getNumChildren()-1;i>=0;--i)
        if(tree.getChild(i).getProperty("id").toString().startsWith("rigFader"))tree.removeChild(i,nullptr);
    juce::MemoryBlock old;juce::AudioProcessor::copyXmlToBinary(*tree.createXml(),old);
    p.setStateInformation(old.getData(),int(old.getSize()));
    for(int i=0;i<3;++i)check(std::abs(trim(i))<.001f,"Old session inherited an active mixer trim");
    std::cout<<"PASS rig mixer: Classic legacy and native, Dual blend, Matrix high, -6 dB RMS, "
                "mute, solo, polarity, meter subscription, project recall and unity migration\n";
}
}
