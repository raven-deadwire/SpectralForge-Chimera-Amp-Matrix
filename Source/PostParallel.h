#pragma once
#include "HostBypass.h"
#include "SignalOrder.h"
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

// The split counts positions in the full saved order, including inactive
// slots. Serial is a single range, so editing its unused split cannot mute it.
class PostParallel {
public:
    void bind(juce::AudioProcessorValueTreeState& state) {
        parallel=state.getRawParameterValue("postParallel");
        split=state.getRawParameterValue("postSplit");
        blend=state.getRawParameterValue("postBlend");
    }
    int requestedSplit() const noexcept {
        if(!(parallel->load()>.5f))return postBlockCount;
        const float value=split->load();
        return std::isfinite(value)?juce::roundToInt(juce::jlimit(1.f,float(postBlockCount-1),value)):postSplitDefault;
    }
    int activeSplit() const noexcept {return boundary;}
    void prepare(double sampleRate,int maxBlock,int maxLatency) {
        scratch.setSize(2,maxBlock);
        alignA.prepare(maxLatency);alignB.prepare(maxLatency);
        mix.reset(sampleRate,.020);
        activate(requestedSplit());
    }
    void reset() noexcept {
        alignA.reset();alignB.reset();
        firstBlend=true;
    }
    // Called only on prepare or at the order switch's silent boundary.
    void activate(int next) noexcept {
        boundary=next;
        reset();
    }

    // runRange processes [first,last) once and returns its preamp latency.
    template<class RunRange>
    void process(juce::AudioBuffer<float>& a,RunRange&& runRange) {
        if(boundary==postBlockCount){runRange(a,0,postBlockCount);return;}

        const int channels=a.getNumChannels(),samples=a.getNumSamples();
        jassert(channels<=scratch.getNumChannels() && samples<=scratch.getNumSamples());
        juce::AudioBuffer<float> b(scratch.getArrayOfWritePointers(),channels,samples);
        for(int c=0;c<channels;++c)b.copyFrom(c,0,a,c,0,samples);
        const int latencyA=runRange(a,0,boundary);
        const int latencyB=runRange(b,boundary,postBlockCount);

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
    std::atomic<float>* parallel{},*split{},*blend{};
    int boundary{postBlockCount};
    bool firstBlend{true};
    juce::SmoothedValue<float> mix;
    juce::AudioBuffer<float> scratch;
    HostBypass alignA,alignB;
};
} // namespace spectralforge
