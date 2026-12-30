#pragma once
#include "../Source/RigMixer.h"
#include "NativeUITests.h"
#include <cmath>
#include <iostream>
#include <memory>
#include <stdexcept>

namespace rigMixerUITests {
inline void run(const juce::File& directory) {
    using nativeUITests::require;
    using spectralforge::LoudnessMeter;
    constexpr int frames=256;
    auto storage=std::make_unique<ChimeraProcessor>();
    auto& p=*storage;
    const auto set=[&](const char* id,float value){nativeUITests::set(p,id,value);};
    const auto value=[&](const char* id){
        auto* raw=p.parameters().getRawParameterValue(id);
        require(raw!=nullptr,"Missing mixer state");
        return raw->load();
    };
    const auto withinTolerance=[](float first,float second){return std::abs(first-second)<.001f;};
    for(const auto* key:{"mode","gateon","ampon1","ampon2","ampon3","cab1","cab2","cab3",
                         "liveLimiterOn","limiterMode","roomOn","input","output","cabtype1","cabBtype1"})set(key,0);
    p.setRateAndBufferSizeDetails(48000,frames);
    p.prepareToPlay(48000,frames);
    spectralforge::rigMixer::Panel panel(p);
    panel.setVisible(true);
    const auto slider=[&](const char* id)->juce::Slider& {
        auto* control=nativeUITests::find<juce::Slider>(panel,"mixer."+juce::String(id));
        require(control!=nullptr,"Missing mixer slider");
        return *control;
    };
    const auto click=[&](const char* id){
        auto* button=nativeUITests::find<juce::TextButton>(panel,"mixer."+juce::String(id));
        require(button && button->isVisible() && button->isEnabled(),"Unavailable mixer command");
        struct Receipt final : juce::Button::Listener {
            int calls{};
            void buttonClicked(juce::Button*) override {++calls;}
        } receipt;
        button->addListener(&receipt);
        button->triggerClick();
        const bool arrived=nativeUITests::dispatchUntilNative([&]{return receipt.calls>0;});
        button->removeListener(&receipt);
        require(arrived && receipt.calls==1,"Mixer command was lost or duplicated");
        panel.refresh();
    };
    // Fixed, periodic low / mid / high test tones. Keep the phase continuous
    // when the block size is half the period of the low-frequency probe.
    juce::AudioBuffer<float> audio(2,frames);
    juce::MidiBuffer midi;
    int offset=0;
    const auto play=[&](int blocks,float gain){
        for(int k=0;k<blocks;++k) {
            for(int n=0;n<frames;++n){
                const auto phase=juce::MathConstants<float>::twoPi*float((offset+n)%512)/512.f;
                const float x=gain*(.40f*std::sin(phase)+.32f*std::sin(8.f*phase)+.22f*std::sin(48.f*phase));
                audio.setSample(0,n,x);audio.setSample(1,n,x*.93f);
            }
            offset=(offset+frames)%512;
            p.processBlock(audio,midi);
        }
        panel.refresh();
        return audio.getMagnitude(0,frames);
    };
    const auto capture=[&](const char* name){
        panel.refresh();
        const auto output=directory.getChildFile(juce::String(name)+".png");
        juce::MemoryOutputStream stream;
        const auto image=panel.createComponentSnapshot(panel.getLocalBounds());
        require(image.isValid() && juce::PNGImageFormat{}.writeImageToStream(image,stream)
                && output.replaceWithData(stream.getData(),stream.getDataSize()),"Cannot save mixer screenshot");
    };

    const float dry=play(24,.76f);
    require(dry>.40f && !panel.truePeakMode(),"Invalid limiter input fixture");
    click("liveLimiterOn");
    require(value("liveLimiterOn")>.5f && slider("liveLimiterCeiling").isEnabled(),"Limiter button not attached");
    slider("liveLimiterCeiling").setValue(-12.,juce::sendNotificationSync);
    const float limited=play(96,.76f);
    const float ceiling=juce::Decibels::decibelsToGain(-12.f);
    require(withinTolerance(value("liveLimiterCeiling"),-12.f) && limited>ceiling*.92f && limited<=ceiling+.0001f,
            "Mixer ceiling did not limit the actual output");
    require(panel.reductionTenths()>0 && p.commonDynamics().limitReduction.load()>0.f,
            "Audible limiting did not register on the master strip");
    require(p.outputLoudness().integrated()>LoudnessMeter::silent,"Loudness did not accumulate");
    click("resetLoudness");
    play(1,0.f);
    require(p.outputLoudness().integrated()==LoudnessMeter::silent && withinTolerance(value("liveLimiterCeiling"),-12.f),
            "Reset failed to clear the reading or changed the ceiling");
    set("limiterMode",1);panel.refresh();
    require(!panel.truePeakMode(),"Mixer announced true peak before the DSP switched");
    // Include a complete three-second short-term measurement by the first snapshot.
    play(480,.42f);
    require(panel.truePeakMode() && p.commonDynamics().limiterModeInUse()==1,"Mixer missed active true-peak mode");

    set("cabblend1",.63f);set("ocab1_Aon",1);set("ocab1_Bon",0);panel.refresh();
    require(!slider("cabblend1").isEnabled() && panel.blendCaption()=="CAB OFF","Bypassed cabinet offered an active blend");
    set("cab1",1);panel.refresh();
    require(!slider("cabblend1").isEnabled() && panel.blendCaption()=="MIC A ONLY","Missing single-mic A state");
    set("ocab1_Aon",0);set("ocab1_Bon",1);panel.refresh();
    require(!slider("cabblend1").isEnabled() && panel.blendCaption()=="MIC B ONLY","Missing single-mic B state");
    set("ocab1_Aon",1);panel.refresh();
    require(slider("cabblend1").isEnabled() && withinTolerance(value("cabblend1"),.63f),"Mic activation lost the stored blend");
    set("ocab1_Bon",0);set("ampon1",1);set("roomOn",1);set("roomSend1",33);set("roomReturn",-8);
    set("input",1.5f);set("output",-2.f);set("rigFader1",-2.5f);
    p.setAmpModel(0,spectralforge::firstOriginalAmpModel);
    play(96,.34f);
    require(p.outputLoudness().shortTerm()>LoudnessMeter::silent,"Short-term loudness stayed empty");
    capture("mixer-classic");

    set("mode",1);set("dualtype",0);set("dualblend",.42f);set("ampon2",1);
    set("solo1",1);set("solo2",1);set("solo3",1);set("mute1",1);set("polarity2",1);panel.refresh();
    click("clearSolo");
    require(value("solo1")<.5f && value("solo2")<.5f && value("solo3")>.5f
            && value("mute1")>.5f && value("polarity2")>.5f,
            "Dual solo clear changed an inactive rig, mute, or polarity");
    set("mute1",0);set("polarity2",0);set("rigFader2",-4.f);set("roomSend2",57);
    p.setAmpModel(0,spectralforge::firstOriginalAmpModel);
    p.setAmpModel(1,spectralforge::niflheimrAmpModel);
    play(96,.34f);capture("mixer-dual");

    set("mode",2);set("ampon1",0);set("lowampmix",.44f);set("roomSend1",24);panel.refresh();
    require(panel.blendCaption()=="LOW AMP OFF" && !slider("lowampmix").isEnabled() && !slider("roomSend1").isEnabled(),
            "DI-only LOW offered an inaudible AMP or room feed");
    click("clearSolo");
    require(value("solo3")<.5f,"Matrix did not clear the third solo");
    set("ampon1",1);panel.refresh();
    require(slider("lowampmix").isEnabled() && slider("roomSend1").isEnabled()
            && withinTolerance(value("lowampmix"),.44f) && withinTolerance(value("roomSend1"),24),"Restoring LOW lost the saved blend or send");
    set("lowampmix",0);panel.refresh();
    require(slider("lowampmix").isEnabled() && !slider("roomSend1").isEnabled() && withinTolerance(value("roomSend1"),24),
            "A zero LOW amp blend should leave mix editable and keep the dormant send");
    set("lowampmix",.44f);set("ampon3",1);set("rigFader1",-1.f);set("rigFader3",-3.f);
    set("roomSend3",43);set("postParallel",1);set("postBlend",.40f);set("x1",135);set("x2",1450);
    p.setAmpModel(0,spectralforge::niflheimrAmpModel);
    p.setAmpModel(1,int(spectralforge::AmpModel::ironTube));
    p.setAmpModel(2,spectralforge::firstOriginalAmpModel);
    play(96,.34f);capture("mixer-matrix");
    require(p.rigMeter(0)>0 && p.rigMeter(1)>0 && p.rigMeter(2)>0 && p.outputMeter()>0,
            "An active matrix strip has no signal");
    std::cout<<"PASS mixer UI: limiter ceiling / GR / mode, loudness reset, single mics, active solo clear, LOW DI send and stored values\n";
}
} // namespace rigMixerUITests
