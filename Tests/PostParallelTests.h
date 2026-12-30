#pragma once
#include "PluginProcessor.h"
#include <iostream>
#include <memory>
#include <stdexcept>

namespace postParallelTests {
inline void check(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
inline void set(ChimeraProcessor& p,const juce::String& id,float value) {
    auto* param=p.parameters().getParameter(id);
    check(param!=nullptr,"Missing POST routing fixture parameter");
    param->setValueNotifyingHost(param->convertTo0to1(value));
}

inline void routing(ChimeraProcessor& p) {
    using namespace spectralforge;
    PostParallel rack;rack.bind(p.parameters());rack.prepare(48000,257,32);
    set(p,"postSplit",1);
    check(rack.activeSplit()==postBlockCount && rack.requestedSplit()==postBlockCount,
          "A split edit disturbed serial POST");
    juce::AudioBuffer<float> serial(2,257);
    for(int i=0;i<257;++i){serial.setSample(0,i,float(i-130)/257);serial.setSample(1,i,float(30-i)/193);}
    const auto before=serial;
    int calls=0;
    rack.process(serial,[&](auto& data,int first,int last){
        ++calls;check(&data==&serial && first==0 && last==postBlockCount,"Serial POST lost its original buffer or range");
        return 7;
    });
    check(calls==1,"Serial POST ran twice");
    for(int c=0;c<2;++c)for(int i=0;i<257;++i)
        check(serial.getSample(c,i)==before.getSample(c,i),"Serial POST altered samples or inserted padding");

    // Two impulse responses with unequal, known delays. The second lane must
    // receive the original input, even after the first has overwritten it.
    set(p,"postParallel",1);
    for(int split:{1,4,postBlockCount-1})for(float mix:{0.f,.5f,1.f})for(int channels:{1,2}) {
        set(p,"postSplit",float(split));set(p,"postBlend",mix);
        rack.activate(rack.requestedSplit());
        int offset=0;
        for(int frames:{1,3,7,19,257}){
            juce::AudioBuffer<float> samples(channels,frames);samples.clear();
            if(offset==0)for(int c=0;c<channels;++c)samples.setSample(c,0,c?-.5f:1.f);
            calls=0;
            rack.process(samples,[&](auto& data,int first,int last){
                const bool a=++calls==1;
                check(first==(a?0:split) && last==(a?split:postBlockCount),"POST split lost or duplicated positions");
                const int delay=a?5:11;
                for(int c=0;c<channels;++c)for(int i=0;i<frames;++i){
                    const float input=c?-.5f:1.f;
                    check(data.getSample(c,i)==(offset+i==0?input:0.f),"Cross-lane signal or stale POST input");
                    data.setSample(c,i,offset+i==delay?input*(a?.25f:.75f):0.f);
                }
                return delay;
            });
            check(calls==2,"Parallel POST must run exactly two ranges");
            for(int c=0;c<channels;++c)for(int i=0;i<frames;++i){
                const float expected=offset+i==16?(c?-.5f:1.f)*(.25f+.5f*mix):0.f;
                check(samples.getSample(c,i)==expected,"POST alignment or blend failed across block boundaries");
            }
            offset+=frames;
        }
    }

    // A constant difference isolates the 20 ms ramp from any DSP smoothing.
    const auto constant=[](auto& data,int first,int){
        for(int c=0;c<2;++c)std::fill_n(data.getWritePointer(c),data.getNumSamples(),first==0?0.f:1.f);
        return 0;
    };
    set(p,"postBlend",0);rack.reset();rack.process(serial,constant);set(p,"postBlend",1);
    int n=0;
    for(int frames:{257,3,257,257,199}){
        juce::AudioBuffer<float> data(2,frames);data.clear();rack.process(data,constant);
        for(int i=0;i<frames;++i){
            const float expected=juce::jmin(1.f,float(++n)/960.f);
            check(std::abs(data.getSample(0,i)-expected)<.0001f && data.getSample(0,i)==data.getSample(1,i),
                  "POST blend jumped, restarted at a block boundary or drifted across channels");
        }
    }
    std::cout<<"PASS POST serial sample identity, split boundaries, dual impulse alignment and blend ramp\n";
}

inline void recall(ChimeraProcessor& p) {
    set(p,"postParallel",1);set(p,"postSplit",13);set(p,"postBlend",.25f);
    juce::MemoryBlock saved;p.getStateInformation(saved);
    set(p,"postParallel",0);set(p,"postSplit",1);set(p,"postBlend",1);
    const auto value=[&](const char* id){return p.parameters().getRawParameterValue(id)->load();};
    p.setStateInformation(saved.getData(),int(saved.getSize()));
    check(value("postParallel")==1 && value("postSplit")==13 && value("postBlend")==.25f,"POST routing did not survive recall");
    const auto xml=p.getXmlFromBinary(saved.getData(),int(saved.getSize()));
    check(xml!=nullptr,"Cannot decode POST state");
    auto old=juce::ValueTree::fromXml(*xml);
    for(const char* id:{"postParallel","postSplit","postBlend"}){
        const auto parameter=old.getChildWithProperty("id",id);
        check(parameter.isValid(),"Missing POST parameter in saved session");
        old.removeChild(parameter,nullptr);
    }
    juce::MemoryBlock legacy;juce::AudioProcessor::copyXmlToBinary(*old.createXml(),legacy);
    p.setStateInformation(legacy.getData(),int(legacy.getSize()));
    check(value("postParallel")==0 && value("postSplit")==4 && value("postBlend")==.5f,"A legacy project inherited live POST routing");
    std::cout<<"PASS POST state round trip and legacy serial defaults\n";
}

inline void processor(ChimeraProcessor& p) {
    // 40 and 75 ms delays with zero feedback. A 115 ms echo is possible
    // only when the first delay feeds the second in series.
    set(p,"mode",0);set(p,"ampon1",0);set(p,"cab1",0);set(p,"gateon",0);
    for(int slot:{0,1}){
        const auto write=[&](const char* id,float v){set(p,spectralforge::postSlotID(slot,id),v);};
        write("delayon",1);write("delaytime",slot?75.f:40.f);write("delayfeedback",0);write("delaymix",.5f);
    }
    p.setRateAndBufferSizeDetails(48000,256);p.prepareToPlay(48000,256);
    const auto impulse=[&](int frames){
        constexpr int onset=8192;
        juce::AudioBuffer<float> data(2,16384);data.clear();juce::MidiBuffer midi;
        for(int c=0;c<2;++c)data.setSample(c,onset,.25f);
        for(int offset=0;offset<data.getNumSamples();offset+=frames){
            juce::AudioBuffer<float> part(data.getArrayOfWritePointers(),2,offset,juce::jmin(frames,data.getNumSamples()-offset));
            p.processBlock(part,midi);
        }
        const auto peak=[&](int ms){return data.getMagnitude(0,onset+48*ms-96,192);};
        return std::array<float,4>{peak(0),peak(40),peak(75),peak(115)};
    };
    const auto serial=impulse(256);const int latency=p.getLatencySamples();
    check(serial[0]>.001f && serial[3]>serial[0]*.25f,"Legacy POST did not cascade both delays");
    set(p,"postSplit",5);set(p,"postParallel",1);
    const auto both=impulse(521);  // host block larger than the preparation hint
    set(p,"postBlend",0);const auto a=impulse(127);
    set(p,"postBlend",1);const auto b=impulse(256);
    check(a[1]>.001f && b[2]>.001f && a[2]<a[1]*.001f && b[1]<b[2]*.001f,
          "Isolating a POST branch leaked the opposite delay");
    check(both[3]<serial[3]*.001f && std::abs(both[1]/a[1]-.5f)<.01f && std::abs(both[2]/b[2]-.5f)<.01f,
          "POST midpoint lost a branch or mixed a cascaded echo");
    check(p.getLatencySamples()==latency,"Parallel POST changed the serial PDC contract");
    set(p,"postSplit",4);const auto moved=impulse(256);
    check(moved[3]>serial[3]*.9f,"The active split did not move both delays into B");
    set(p,"slot2_pn_preamp_m0_bypass",0);impulse(256);
    check(p.postSecondPreampActive() && p.getLatencySamples()>latency,"Parallel POST lost the active preamp latency");
    set(p,"slot2_pn_preamp_m0_bypass",1);set(p,"postParallel",0);const auto restored=impulse(256);
    check(p.getLatencySamples()==latency && restored[3]>serial[3]*.9f,"Returning to serial POST lost the chain or PDC");
    std::cout<<"PASS processor POST serial/parallel delay isolation, 50/50 mix, live split, preamp PDC and serial return\n";
}

inline void run() {
    auto p=std::make_unique<ChimeraProcessor>();
    routing(*p);recall(*p);processor(*p);
}
} // namespace postParallelTests
