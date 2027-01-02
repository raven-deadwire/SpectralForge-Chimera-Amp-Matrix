#pragma once
#include "PluginProcessor.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <memory>
#include <stdexcept>

namespace analogRoutingTests {
using namespace spectralforge;
inline void check(bool valid, const char* reason) {
    if (!valid) throw std::runtime_error(reason);
}
inline void setParam(ChimeraProcessor& p, const juce::String& id, float value) {
    auto* parameter = p.parameters().getParameter(id);
    if (!parameter) throw std::runtime_error("Missing parameter " + id.toStdString());
    parameter->setValueNotifyingHost(parameter->convertTo0to1(value));
}
inline void delayAndPolarity(int channels, double rate, int frames) {
    const juce::dsp::ProcessSpec spec{rate, juce::uint32(frames), juce::uint32(channels)};
    MixerDirect mixer;
    constexpr int delay = 17;
    mixer.prepare(spec, delay);
    AnalogRoutingSettings state;
    state.enabled = state.solo = state.invert = true;
    state.trimDb = 6.f;
    state.faderDb = -6.f;
    juce::AudioBuffer<float> audio(channels, frames), room(channels, frames);
    struct Tail {
        int calls{};
        void process(juce::AudioBuffer<float>*, juce::AudioBuffer<float>& out) {
            ++calls;
            for (int c=0;c<out.getNumChannels();++c)
                juce::FloatVectorOperations::add(out.getWritePointer(c),.13f,out.getNumSamples());
        }
    } tail;
    int clock = 0;
    for (int length : {1, 9, frames, 13, frames}) {
        audio.setSize(channels, length, false, false, true);
        room.setSize(channels, length, false, false, true);
        audio.clear();
        if (!clock) for (int ch = 0; ch < channels; ++ch) audio.setSample(ch, 0, .2f * float(ch+1));
        mixer.capture(audio);
        for (int ch = 0; ch < channels; ++ch) for (int n = 0; n < length; ++n) {
            audio.setSample(ch,n,.33f); room.setSample(ch,n,.11f);
        }
        mixer.mix(audio,&room,state,false,.99f);
        mixer.returnRoom(tail,&room,audio);
        for (int ch = 0; ch < channels; ++ch) for (int n = 0; n < length; ++n) {
            const float expected = clock+n == delay ? -.2f*float(ch+1) : 0.f;
            check(std::abs(audio.getSample(ch,n)-expected)<1.e-6f,"DI alignment, isolation or polarity failed");
            check(std::abs(room.getSample(ch,n))<1.e-7f,"DI solo fed the room");
        }
        clock += length;
    }
    check(tail.calls==5,"DI solo stopped the room decay");
    check(mixer.peak()>.18f,"DI meter lost impulse");
    mixer.reset();
    state.enabled=false; // saved solo must be inert while disabled
    mixer.capture(audio);
    audio.setSample(0,0,.31f);
    mixer.mix(audio,nullptr,state,false,.9f);
    check(audio.getSample(0,0)==.31f && mixer.peak()==0.f,"Off DI changed the rig");
    // A soloed rig excludes the DI unless it is also soloed. Simultaneous
    // solos still pass the rig's own room return.
    for (const bool both:{false,true}) {
        mixer.reset();
        state.enabled=true;
        state.solo=both;
        for(int c=0;c<channels;++c)juce::FloatVectorOperations::fill(audio.getWritePointer(c),.2f,frames);
        mixer.capture(audio);
        mixer.mix(audio,nullptr,state,true,.9f);
        mixer.returnRoom(tail,nullptr,audio);
        check(std::abs(audio.getSample(0,frames-1)-(both?.13f:.33f))<1.e-6f,"Rig and DI solo arbitration");
    }
}

inline void route(double rate, int frames, int mode) {
    auto proc=std::make_unique<ChimeraProcessor>();
    auto& p=*proc;
    const auto set=[&](const juce::String& id,float v){ setParam(p,id,v); };
    set("gateon",0);set("output",0);set("input",0);set("mode",float(mode));
    set("cleanCompOn",0);set("liveLimiterOn",0);set("boardEnabled",1);
    set("roomOn",0);set("mixDIOn",1);set("mixDISolo",1);
    set("boardParallel",mode==1?1.f:0.f);
    p.setRateAndBufferSizeDetails(rate,frames);
    p.prepareToPlay(rate,frames);
    juce::MidiBuffer midi;
    juce::AudioBuffer<float> b(2,frames);
    const auto play=[&](int blocks) {
        for(int block=0;block<blocks;++block){
            for(int n=0;n<frames;++n){
                const float input=.075f*std::sin(juce::MathConstants<float>::twoPi*float(n)/float(frames));
                b.setSample(0,n,input); b.setSample(1,n,-input*.7f);
            }
            p.processBlock(b,midi);
            for(int c=0;c<2;++c)for(int n=0;n<frames;++n)
                check(std::isfinite(b.getSample(c,n)),"Non-finite processor output");
        }
        return b.getRMSLevel(0,0,frames);
    };
    const int delay=p.getLatencySamples();
    const float direct=play(100);
    const auto original=b;
    check(std::abs(direct-.075f/std::sqrt(2.f))<.001f && p.mixerDIPeak()>.07f,"DI solo is not unity");
    set("mixDIInvert",1);set("mixDITrim",3);set("mixDIFader",-9);
    play(80);
    for(int n=0;n<frames;++n)
        check(std::abs(b.getSample(0,n)+original.getSample(0,n)*juce::Decibels::decibelsToGain(-6.f))<.0002f,"DI trim/fader/polarity");
    set("mixDIMute",1);
    check(play(60)<1.e-6f,"Muted DI solo leaked dry or amp");
    set("mixDIMute",0);set("mixDITrim",0);set("mixDIFader",0);set("mixDIInvert",0);
    set("bufferStudio",1);
    check(std::abs(play(40)-direct)<.0002f && p.getLatencySamples()==delay,"Off buffer added latency or changed audio");
    for(int model=1;model<=3;++model) {
        set("inputBuffer",float(model));set("bufferTrim",12);
        const float value=play(60);
        check(value>.005f && p.getLatencySamples()>delay,"Studio input missing signal or PDC");
    }
    set("bufferStudio",0);set("inputBuffer",2);set("bufferLoad",12);
    play(60);
    check(p.getLatencySamples()==delay,"Live input retains oversampling delay");
    set("inputBuffer",0);set("bufferTrim",0);
    check(std::abs(play(60)-direct)<.0002f,"Input bypass did not restore original DI");

    // Exercise both branches before the DI tap, also with the matrix low tap
    // left at the input. A PRE B pedal must be heard only at the B endpoint.
    set("boardParallel",1);set("boardLowTap",0);
    set(pedalModelID(0),52);set(pedalModelID(5),53);
    set(pedalControlID(0,52,5),1);set(pedalControlID(0,52,2),-18);
    set(pedalControlID(5,53,0),6);set("boardBlend",0);
    const auto a=play(120);
    set("boardBlend",1);const auto other=play(120);
    check(a>0.f && other>3.f*a,"DI was not taken after PRE A/B blend");
    set("boardBlend",.5f);
    const auto both=play(120);
    check(both>a && both<other,"DI blend is not continuous");
    set("transpose",-2);set("transposeon",1);play(65);
    check(p.getLatencySamples()>delay,"DI bypassed transpose latency");
    std::cout<<"PASS analog routing "<<rate<<" Hz / "<<frames<<" mode "<<mode
             <<" DI RMS "<<direct<<" A "<<a<<" B "<<other<<" merge "<<both<<"\n";
    p.releaseResources();
}

// Compare the entire DI solo against exactly one input stage and one board.
// The reference contains no head or POST. Only their PDC remains to be applied.
inline void tenSlots(float blend) {
    constexpr int frames=128, blocks=96, count=frames*blocks;
    constexpr double rate=48000.;
    auto p=std::make_unique<ChimeraProcessor>();
    const auto set=[&](const juce::String& id,float v){setParam(*p,id,v);};
    set("gateon",0);set("output",0);set("input",0);set("cleanCompOn",0);set("liveLimiterOn",0);
    set("boardEnabled",1);set("boardParallel",blend>=0.f);set("boardBlend",std::max(0.f,blend));
    set("roomOn",0);set("mixDIOn",1);set("mixDISolo",1);
    set("inputBuffer",2);set("bufferLoad",38);set("bufferTrim",9);set("bufferStudio",1);
    for(int i=0;i<pedalBoardCapacity;++i){
        const int model=i<pedalParallelSplit?52:53;
        set(pedalModelID(i),float(model));
        set(pedalControlID(i,model,0),float(i%3));
    }
    p->setRateAndBufferSizeDetails(rate,frames);
    p->prepareToPlay(rate,frames);
    const juce::dsp::ProcessSpec spec{rate,frames,2};
    AnalogRoutingParameters inputParams;
    inputParams.bind(p->parameters());
    const auto inputs=inputParams.read();
    AnalogInput input;
    input.prepare(spec,inputs);
    auto board=std::make_unique<PedalBoardDSP>();
    board->prepare(spec);
    PedalBoardParameterCache cache;
    cache.bind(p->parameters());
    const auto state=cache.read();
    const int pad=p->getLatencySamples()-input.latency()-board->latency(state);
    check(pad>=0 && pad<count/2,"Unexpected PDC for full PRE");
    juce::AudioBuffer<float> wet(2,frames),reference(2,count);
    juce::MidiBuffer midi;
    float delta=0.f,peak=0.f;
    for(int k=0;k<blocks;++k){
        juce::AudioBuffer<float> chunk(reference.getArrayOfWritePointers(),2,k*frames,frames);
        for(int n=0;n<frames;++n){
            const double t=juce::MathConstants<double>::twoPi*(k*frames+n)/rate;
            const float v=float(.052*std::sin(55.*t)+.025*std::sin(997.*t));
            for(int c=0;c<2;++c)chunk.setSample(c,n,c?-.7f*v:v);
        }
        for(int c=0;c<2;++c)wet.copyFrom(c,0,chunk,c,0,frames);
        input.process(chunk,inputs);
        board->process(chunk,state);
        p->processBlock(wet,midi);
        if(k<blocks/2)continue;
        for(int c=0;c<2;++c)for(int n=0;n<frames;++n){
            const float x=reference.getSample(c,k*frames+n-pad);
            peak=std::max(peak,std::abs(x));
            delta=std::max(delta,std::abs(wet.getSample(c,n)-x));
        }
    }
    std::cout<<"Ten slots, blend "<<blend<<" residual "<<delta<<" peak "<<peak<<" pad "<<pad<<"\n";
    check(peak>.01f && delta<.0001f,"DI solo diverged from single-pass PRE reference");
    // Drain the bypass history, then check an impulse against reported PDC.
    const int delay=p->getLatencySamples();
    for(int k=0;k<delay+frames;k+=frames){wet.clear();p->processBlockBypassed(wet,midi);}
    for(int k=0;k<delay+frames;k+=frames){
        wet.clear();
        if(!k)wet.setSample(0,0,.25f);
        p->processBlockBypassed(wet,midi);
        for(int n=0;n<frames;++n)
            check(wet.getSample(0,n)==(k+n==delay?.25f:0.f)&&wet.getSample(1,n)==0.f,"Host bypass gain, PDC or leakage");
    }
    p->releaseResources();
}

inline void restore() {
    auto p=std::make_unique<ChimeraProcessor>();
    auto& params=p->parameters();
    const std::array<float,10> values{2.f,6.f,45.f,1.f,1.f,3.f,-9.f,1.f,1.f,1.f};
    for(size_t i=0;i<values.size();++i)setParam(*p,analogRoutingIDs[i],values[i]);
    juce::MemoryBlock saved; p->getStateInformation(saved);
    auto xml=juce::AudioProcessor::getXmlFromBinary(saved.getData(),int(saved.getSize()));
    check(xml!=nullptr,"DI snapshot missing");
    auto tree=juce::ValueTree::fromXml(*xml);
    for(int i=tree.getNumChildren()-1;i>=0;--i){
        const auto* q=params.getParameter(tree.getChild(i).getProperty("id").toString());
        if(q && q->getVersionHint()>=60)tree.removeChild(i,nullptr);
    }
    juce::MemoryBlock old;juce::AudioProcessor::copyXmlToBinary(*tree.createXml(),old);
    p->setStateInformation(old.getData(),int(old.getSize()));
    for(const auto* id:analogRoutingIDs){
        const auto* q=params.getParameter(id);
        check(std::abs(q->getValue()-q->getDefaultValue())<1.e-5f,"v59 project inherited an active buffer/DI");
    }
    p->setStateInformation(saved.getData(),int(saved.getSize()));
    for(size_t i=0;i<values.size();++i)
        check(std::abs(params.getRawParameterValue(analogRoutingIDs[i])->load()-values[i])<.001f,"DI parameter project recall");
    std::cout<<"PASS analog v59 defaults and full project recall\n";
}

inline void run() {
    restore();
    for(float blend:{-1.f,0.f,.5f,1.f})tenSlots(blend);
    for (const auto rate:{48000.,96000.}) for (int frames:{64,128}) {
        for(int ch:{1,2})delayAndPolarity(ch,rate,frames);
        for(int mode=0;mode<3;++mode)route(rate,frames,mode);
    }
}
} // namespace analogRoutingTests
