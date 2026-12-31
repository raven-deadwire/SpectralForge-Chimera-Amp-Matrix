#pragma once
#include "PluginProcessor.h"
#include <iostream>
#include <memory>
#include <stdexcept>
#include <tuple>

namespace postParallelTests {
inline void check(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
inline void set(ChimeraProcessor& p,const juce::String& id,float value) {
    auto* param=p.parameters().getParameter(id);
    check(param!=nullptr,"Missing POST routing fixture parameter");
    param->setValueNotifyingHost(param->convertTo0to1(value));
}

inline void routing(ChimeraProcessor& p) {
    using namespace spectralforge;
    const auto order=PostOrder::initial();
    PostParallel rack;rack.bind(p.parameters());rack.prepare(48000,257,32,order);
    set(p,"postSplit",1);
    check(!rack.requested(order).parallel && !rack.changed(rack.requested(order)),
          "A split edit disturbed serial POST");
    juce::AudioBuffer<float> serial(2,257);
    for(int i=0;i<257;++i){serial.setSample(0,i,float(i-130)/257);serial.setSample(1,i,float(30-i)/193);}
    const auto before=serial;
    int calls=0;
    rack.process(serial,[&](auto& data,const PostOrder& sequence,int first,int last){
        ++calls;check(&data==&serial && sequence==order && first==0 && last==postBlockCount,"Serial POST lost its original buffer or range");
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
        rack.activate(rack.requested(order),order);
        int offset=0;
        for(int frames:{1,3,7,19,257}){
            juce::AudioBuffer<float> samples(channels,frames);samples.clear();
            if(offset==0)for(int c=0;c<channels;++c)samples.setSample(c,0,c?-.5f:1.f);
            calls=0;
            rack.process(samples,[&](auto& data,const PostOrder& sequence,int first,int last){
                const bool a=++calls==1;
                check(sequence==order && first==(a?0:split) && last==(a?split:postBlockCount),"POST split lost or duplicated positions");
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
    const auto constant=[](auto& data,const PostOrder&,int first,int){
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
    // Neither all-A nor all-B may fall back to serial. The empty branch is
    // a phase-aligned dry copy, and interleaved sends preserve rack order.
    const auto moved=order.placed(27,0).placed(0,17).placed(13,22);
    for(std::uint32_t mask:{0u,0xfffffffu,0x5555555u,0xaaaaaaau,0x8000001u}){
        const PostChains chains{true,mask};
        rack.activate(chains,moved);
        set(p,"postBlend",.5f);
        calls=0;
        serial.clear();
        int processed=0;
        rack.process(serial,[&](auto& data,const PostOrder& sequence,int first,int last){
            const bool b=calls++==1;
            int index=first;
            for(int id:moved.slots)if(chains.isB(id)==b){
                check(index<last && sequence.slots[size_t(index++)]==id,"POST chain lost saved order");
                ++processed;
            }
            check(index==last,"POST ran a block twice");
            if(first<last)data.setSample(0,0,1.f);
            return 0;
        });
        check(processed==postBlockCount && calls==2,"Parallel POST skipped a block or the dry chain");
        check(serial.getSample(0,0)==((mask==0u || mask==0xfffffffu)?.5f:1.f),"POST dry chain blend incorrect");
    }
    std::cout<<"PASS POST serial sample identity, split boundaries, per-block assignments, dual impulse alignment and blend ramp\n";
}

inline void rackCases(ChimeraProcessor& p) {
    using namespace spectralforge;
    p.resetOrder(OrderRegion::post);
    set(p,"postParallel",1);set(p,"postSplit",4);
    set(p,"postChainLo",-1);set(p,"postChainHi",-1);
    set(p,"postPinnedLo",63);set(p,"postPinnedHi",0);
    const auto legacy=p.requestedPostChains();
    check(p.movePostRackWithinChain(0,3) && p.requestedOrder().post==PostOrder::initial().placed(0,3),
          "Legacy POST case drag lost its target");
    set(p,"postSplit",1);
    check(p.requestedPostChains()==legacy && p.undoOrder(),"A case drag did not freeze legacy assignments");
    // A: 0,2,4,6. B: 1,3. CREATIVE and hidden rows retain their positions.
    for(int id=0;id<postBlockCount;++id)p.setPostChain(id,(id%2)!=0);
    const auto before=p.requestedOrder().post;
    const auto assignments=p.requestedPostChains();
    auto expected=before;
    expected.slots[0]=2;expected.slots[2]=4;expected.slots[4]=6;expected.slots[6]=0;
    check(p.movePostRackWithinChain(0,6) && p.requestedOrder().post==expected && p.requestedPostChains()==assignments,
          "Dragging A changed B or the saved position of CREATIVE");
    check(p.movePostRackWithinChain(0,2) && p.requestedOrder().post==before,"Reverse case drag failed");
    check(!p.movePostRackWithinChain(0,1) && !p.movePostRackWithinChain(0,8)
          && !p.movePostRackToChain(postCreativeModule,false) && p.addPostRackToChain(postCreativeModule,false)<0
          && !p.movePostRackWithinChain(-1,2) && !p.movePostRackToChain(postBlockCount,true)
          && p.requestedOrder().post==before && p.requestedPostChains()==assignments,"Invalid POST case edit mutated routing");
    for(int id=0;id<postBlockCount;++id)p.setPostChain(id,false);
    const int first=p.addPostRackToChain(postDelayModule,true);
    check(first==postBlock(postDelayModule,1) && p.postBlockOn(first)
          && p.requestedPostChains().bMask==(1u<<first) && p.requestedOrder().post==before.placed(first,postBlockCount-1),
          "Adding to an empty case routed the new rack incorrectly");
    const bool power=p.postBlockOn(0);
    const auto next=p.requestedOrder().post.placed(0,postBlockCount-1);
    check(p.movePostRackToChain(0,true) && p.requestedOrder().post==next && p.postBlockOn(0)==power
          && p.requestedPostChains().bMask==((1u<<first)|1u),"Case transfer changed another rack or the power state");
    check(p.movePostRackToChain(0,false) && !p.movePostRackToChain(0,false)
          && p.requestedOrder().post==next && p.requestedPostChains().bMask==(1u<<first),"Tail transfer failed");
    check(p.movePostRackToChain(first,false) && p.requestedPostChains().bMask==0u,"Could not empty a case");
    p.setPostBlockOn(first,false);
    // Each edit is one step: Undo and Redo carry its case, power and panel.
    const auto state=[&]{
        std::uint32_t on=0,shown=0;
        for(int id=0;id<postBlockCount;++id){if(p.postBlockOn(id))on|=1u<<id;if(p.postBlockPinned(id))shown|=1u<<id;}
        return std::tuple(p.requestedOrder().post.slots,p.requestedPostChains().bMask,on,shown);
    };
    const auto roundTrip=[&](const char* message,auto&& edit){
        const auto old=state();check(edit(),message);
        const auto changed=state();check(changed!=old,message);
        check(p.undoOrder() && state()==old,message);
        check(p.redoOrder() && state()==changed,message);
        check(p.undoOrder() && state()==old,message);
    };
    p.setPostBlockOn(0,true);
    roundTrip("Undo lost a case transfer",[&]{return p.movePostRackToChain(0,true);});
    const int tail=p.requestedOrder().post.slots[size_t(postBlockCount-1)];
    p.setPostBlockOn(tail,true);
    roundTrip("Undo lost a transfer from the last position",[&]{return p.movePostRackToChain(tail,!p.requestedPostChains().isB(tail));});
    p.setPostBlockOn(tail,false);
    roundTrip("Undo lost the replaced rack",[&]{return p.changePostRack(0,p.freePostBlock(postDelayModule),false);});
    roundTrip("Undo lost a swap",[&]{return p.changePostRack(0,1,true);});
    roundTrip("Undo left an added rack on",[&]{return p.addPostRackToChain(postDelayModule,true)>=0;});
    roundTrip("Undo left an inserted rack on",[&]{return p.addPostBlock(postEQModule,0)>=0;});
    // A later change to another rack is not part of the undone edit.
    check(p.movePostRackToChain(0,true),"Undo isolation fixture failed");
    p.setPostChain(2,true);p.setPostBlockOn(2,true);
    check(p.undoOrder() && !p.requestedPostChains().isB(0) && p.requestedPostChains().isB(2) && p.postBlockOn(2),
          "Undo overwrote a later change to another rack");
    p.setPostChain(2,false);p.setPostBlockOn(2,false);p.setPostBlockOn(0,power);
    std::cout<<"PASS POST case add, transfer, interleaved drag and legacy assignment freeze\n";
}

inline void recall(ChimeraProcessor& p) {
    using namespace spectralforge;
    set(p,"postParallel",1);set(p,"postSplit",13);set(p,"postBlend",.25f);
    check(p.placeModule(OrderRegion::post,27,0),"POST recall fixture order failed");
    juce::MemoryBlock saved;p.getStateInformation(saved);
    set(p,"postParallel",0);set(p,"postSplit",1);set(p,"postBlend",1);
    const auto value=[&](const char* id){return p.parameters().getRawParameterValue(id)->load();};
    p.setStateInformation(saved.getData(),int(saved.getSize()));
    check(value("postParallel")==1 && value("postSplit")==13 && value("postBlend")==.25f,"POST routing did not survive recall");
    const auto xml=p.getXmlFromBinary(saved.getData(),int(saved.getSize()));
    check(xml!=nullptr,"Cannot decode POST state");
    auto old=juce::ValueTree::fromXml(*xml);
    for(const char* id:{"postChainLo","postChainHi","postPinnedLo","postPinnedHi"}){
        const auto parameter=old.getChildWithProperty("id",id);
        check(parameter.isValid(),"Missing POST masks in saved session");
        old.removeChild(parameter,nullptr);
    }
    juce::MemoryBlock prior;juce::AudioProcessor::copyXmlToBinary(*old.createXml(),prior);
    p.setPostChain(27,true);set(p,"postPinnedLo",1);set(p,"postPinnedHi",4095);
    p.setStateInformation(prior.getData(),int(prior.getSize()));
    const auto fromSplit=p.requestedPostChains();
    check(fromSplit.parallel && value("postPinnedLo")==63 && value("postPinnedHi")==0,"Legacy POST lost panel defaults");
    for(int id=0;id<postBlockCount;++id)
        check(fromSplit.isB(id)==(p.requestedOrder().post.position(id)>=13),"Legacy split ignored saved order");
    p.setPostChain(27,true);
    const auto pinned=p.requestedPostChains();
    check(pinned.bMask==(fromSplit.bMask|(1u<<27)),"First assignment changed other chains");
    for(int id=0;id<postBlockCount;++id)p.setPostChain(id,id%2==0);
    const auto alternating=p.requestedPostChains();
    check(alternating.bMask==0x5555555u && p.placeModule(OrderRegion::post,27,26),"POST masks lost a bit");
    set(p,"postSplit",1);
    check(p.requestedPostChains()==alternating,"Reorder or split overwrote a direct assignment");
    set(p,"postParallel",0);
    check(!p.requestedPostChains().parallel && p.requestedPostChains().bMask==alternating.bMask,"Serial cleared POST assignments");
    p.setPostChain(-1,true);p.setPostChain(postBlockCount,true);
    set(p,"postParallel",1);
    const int inserted=p.addPostBlock(postDelayModule,postDynamicsModule);
    check(inserted==postBlock(postDelayModule,1) && p.requestedPostChains().isB(inserted)
          && p.requestedOrder().post.position(inserted)==p.requestedOrder().post.position(postDynamicsModule)+1,
          "Inserting a POST block lost the anchor chain");
    p.setPostBlockOn(inserted,false);
    p.setPostChain(inserted,alternating.isB(inserted));
    check(p.undoOrder() && p.requestedPostChains()==alternating,"Insert undo lost the saved assignments");
    set(p,"postPinnedLo",1985);set(p,"postPinnedHi",4003);
    juce::MemoryBlock direct;p.getStateInformation(direct);p.setPostChain(0,false);p.setPostChain(27,true);
    p.setStateInformation(direct.getData(),int(direct.getSize()));
    check(p.requestedPostChains()==alternating && p.requestedOrder().post.position(27)==26
          && value("postPinnedLo")==1985 && value("postPinnedHi")==4003,"POST assignments, order or panels failed recall");
    for(const char* id:{"postParallel","postSplit","postBlend"}){
        const auto parameter=old.getChildWithProperty("id",id);
        check(parameter.isValid(),"Missing POST parameter in saved session");
        old.removeChild(parameter,nullptr);
    }
    rackCases(p);
    juce::MemoryBlock legacy;juce::AudioProcessor::copyXmlToBinary(*old.createXml(),legacy);
    p.setStateInformation(legacy.getData(),int(legacy.getSize()));
    check(value("postParallel")==0 && value("postSplit")==4 && value("postBlend")==.5f,"A legacy project inherited live POST routing");
    check(value("postChainLo")==-1 && value("postChainHi")==-1,"Pre-routing session inherited assignments");
    p.resetOrder(OrderRegion::post);
    std::cout<<"PASS POST state round trip, assignment persistence, legacy split and serial defaults\n";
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
    // A later rack in A and an earlier rack in B are impossible with a
    // single split. The 40 ms echo must move to B without cascading.
    p.setPostChain(spectralforge::postBlock(spectralforge::postDelayModule,1),false);
    const auto directB=impulse(127);
    set(p,"postBlend",0);const auto directA=impulse(521);
    check(directB[1]>.001f && directA[2]>.001f && directB[2]<directB[1]*.001f && directA[1]<directA[2]*.001f
          && directA[3]<serial[3]*.001f && directB[3]<serial[3]*.001f,"Direct A/B assignment split or cascaded the wrong delay");
    check(p.getLatencySamples()==latency,"Direct A/B assignment altered PDC");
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
