#pragma once
#include "HostBypass.h"
#include "SignalOrder.h"
#include <cstdint>
#include <juce_audio_processors/juce_audio_processors.h>

namespace spectralforge {
inline constexpr int postParallelParameterVersion=56,postParallelParameterCount=3;
inline constexpr int postSplitDefault=4;

inline void appendPostParallelParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout) {
    using ID=juce::ParameterID;
    layout.add(std::make_unique<juce::AudioParameterBool>(ID{"postParallel",postParallelParameterVersion},
        "POST parallel routing",false,juce::AudioParameterBoolAttributes().withAutomatable(false)));
    layout.add(std::make_unique<juce::AudioParameterInt>(ID{"postSplit",postParallelParameterVersion},
        "POST chain A length",1,postBlockCount-1,postSplitDefault,juce::AudioParameterIntAttributes().withAutomatable(false)));
    layout.add(std::make_unique<juce::AudioParameterFloat>(ID{"postBlend",postParallelParameterVersion},
        "POST parallel A to B",juce::NormalisableRange<float>{0.f,1.f},.5f));
}

// Two 14-bit words round-trip exactly through normalised host floats. A
// negative word means an old session: derive the split from the current order
// until both words have been written by the first explicit chain assignment.
inline constexpr int postChainParameterVersion=59,postChainParameterCount=4;
inline constexpr int postWordBits=14,postWordMax=(1<<postWordBits)-1;
static_assert(postBlockCount==2*postWordBits);
inline void appendPostChainParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout) {
    const auto add=[&](const char* id,const char* name,int low,int high,int initial){
        layout.add(std::make_unique<juce::AudioParameterInt>(juce::ParameterID{id,postChainParameterVersion},
            name,low,high,initial,juce::AudioParameterIntAttributes().withAutomatable(false)));
    };
    add("postChainLo","POST chain B blocks 1-14",-1,postWordMax,-1);
    add("postChainHi","POST chain B blocks 15-28",-1,postWordMax,-1);
    add("postPinnedLo","POST pinned racks 1-12",0,4095,63);
    add("postPinnedHi","POST pinned racks 13-24",0,4095,0);
}

struct PostChains {
    bool parallel{};
    std::uint32_t bMask{};
    bool isB(int block) const noexcept {
        return block>=0 && block<postBlockCount && (bMask & (1u<<block))!=0;
    }
    bool operator==(const PostChains&) const = default;
};

class PostParallel {
public:
    void bind(juce::AudioProcessorValueTreeState& state) {
        parallel=state.getRawParameterValue("postParallel");
        split=state.getRawParameterValue("postSplit");
        blend=state.getRawParameterValue("postBlend");
        lo=state.getRawParameterValue("postChainLo");
        hi=state.getRawParameterValue("postChainHi");
    }
    bool assigned() const noexcept { return word(lo)>=0 && word(hi)>=0; }
    PostChains requested(const PostOrder& order) const noexcept {
        PostChains result{parallel->load()>.5f,0};
        const int low=word(lo),high=word(hi);
        if(low>=0 && high>=0)result.bMask=std::uint32_t(low)|(std::uint32_t(high)<<postWordBits);
        else {
            const float value=split->load();
            const int first=std::isfinite(value)?juce::roundToInt(juce::jlimit(1.f,float(postBlockCount-1),value)):postSplitDefault;
            for(int i=first;i<postBlockCount;++i)result.bMask|=1u<<order.slots[size_t(i)];
        }
        return result;
    }
    // A serial rack ignores edits to its dormant A/B routing, including a
    // legacy split change. Reading the UI still returns the saved assignments.
    bool changed(PostChains next) const noexcept {
        return next.parallel!=active.parallel || (next.parallel && next.bMask!=active.bMask);
    }
    void prepare(double sampleRate,int maxBlock,int maxLatency,const PostOrder& order) {
        scratch.setSize(2,maxBlock);
        alignA.prepare(maxLatency);alignB.prepare(maxLatency);
        mix.reset(sampleRate,.020);
        activate(requested(order),order);
    }
    void reset() noexcept {
        alignA.reset();alignB.reset();
        firstBlend=true;
    }
    // Called only on prepare or at the order switch's silent boundary.
    void activate(PostChains next,const PostOrder& order) noexcept {
        active=next;
        if(!active.parallel)execution=order;
        else {
            // Stable partition in fixed storage. Each block runs once, in
            // relative rack order, and the saved serial permutation is intact.
            int index=0;
            for(int block:order.slots)if(!next.isB(block))execution.slots[size_t(index++)]=block;
            boundary=index;
            for(int block:order.slots)if(next.isB(block))execution.slots[size_t(index++)]=block;
        }
        reset();
    }

    // runRange processes [first,last) once and returns its preamp latency.
    template<class RunRange>
    void process(juce::AudioBuffer<float>& a,RunRange&& runRange) {
        if(!active.parallel){runRange(a,execution,0,postBlockCount);return;}

        const int channels=a.getNumChannels(),samples=a.getNumSamples();
        jassert(channels<=scratch.getNumChannels() && samples<=scratch.getNumSamples());
        juce::AudioBuffer<float> b(scratch.getArrayOfWritePointers(),channels,samples);
        for(int c=0;c<channels;++c)b.copyFrom(c,0,a,c,0,samples);
        const int latencyA=runRange(a,execution,0,boundary);
        const int latencyB=runRange(b,execution,boundary,postBlockCount);

        // Keep the serial latency contract for PDC and host bypass. Each
        // branch needs exactly the delay contributed by the other branch.
        auto* const* left=a.getArrayOfWritePointers();
        auto* const* right=b.getArrayOfWritePointers();
        if(latencyB>0)alignA.process(left,channels,samples,latencyB,true);
        if(latencyA>0)alignB.process(right,channels,samples,latencyA,true);

        const float value=blend->load();
        const float target=std::isfinite(value)?juce::jlimit(0.f,1.f,value):.5f;
        if(firstBlend){mix.setCurrentAndTargetValue(target);firstBlend=false;}
        else mix.setTargetValue(target);
        for(int n=0;n<samples;++n) {
            const float weight=mix.getNextValue();
            for(int c=0;c<channels;++c)left[c][n]=std::lerp(left[c][n],right[c][n],weight);
        }
    }
private:
    static int word(const std::atomic<float>* parameter) noexcept {
        const float v=parameter->load();
        return std::isfinite(v)?juce::roundToInt(juce::jlimit(-1.f,float(postWordMax),v)):-1;
    }
    std::atomic<float>* parallel{},*split{},*blend{},*lo{},*hi{};
    PostChains active;
    PostOrder execution=PostOrder::initial();
    int boundary{postBlockCount};
    bool firstBlend{true};
    juce::SmoothedValue<float> mix;
    juce::AudioBuffer<float> scratch;
    HostBypass alignA,alignB;
};
} // namespace spectralforge
