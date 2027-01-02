#pragma once
#include "PedalBoardCatalog.h"
#include <memory>
#include <juce_audio_processors/juce_audio_processors.h>

namespace spectralforge {
// Model-specific parameter banks never repurpose an old ID for another function.
// The model integer reserves 0..255 from the first version: adding a model does
// not change the normalized host position of any existing model selection.
namespace pedal_detail {
inline void addModelBank(juce::AudioProcessorValueTreeState::ParameterLayout& layout,int owner,int model,int version) {
    using ID=juce::ParameterID;
    const auto& m=pedalModel(model);
    layout.add(std::make_unique<juce::AudioParameterBool>(ID{pedalBypassID(owner,model),version},"PRE owner "+juce::String(owner+1)+" "+m.name+" bypass",false));
    for(int c=0;c<m.controlCount;++c) {
        const auto& p=m.controls[(size_t)c];
        layout.add(std::make_unique<juce::AudioParameterFloat>(ID{pedalControlID(owner,model,c),version},
            "PRE "+juce::String(owner+1)+" "+m.name+" "+p.label,
            juce::NormalisableRange<float>(p.minimum,p.maximum,p.interval),p.initial,juce::AudioParameterFloatAttributes().withAutomatable(p.connected)));
    }
}
}
// Models from releasedPedalModelCount on append their banks after every
// released parameter, one expansion group after another (each group owner by
// owner), so a later group never moves an earlier one's indices.
struct PedalExpansionGroup { int firstModel,endModel,version; };
inline constexpr int preAnalogModelCount=52; // End of both pre-expansion owner ranges.
inline constexpr std::array<PedalExpansionGroup,2> pedalExpansionGroups{{
    {releasedPedalModelCount,46,16},   // 1.4 PRE Expansion A
    {46,preAnalogModelCount,17}}};         // 1.5 PRE Expansion B
inline constexpr int pedalExpansionParameterVersion=16;
inline constexpr int pedalExpansionParameterCount=[]{int n=0;for(int model=releasedPedalModelCount;model<preAnalogModelCount;++model)n+=1+pedalModels[(size_t)model].controlCount;return releasedPedalBoardCapacity*n;}();
inline void addPedalBoardParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout) {
    using ID=juce::ParameterID;
    // Keep the host names, ranges and ordinals of the released board. Restore
    // explicitly writes zero when the old project has no boardEnabled field.
    layout.add(std::make_unique<juce::AudioParameterBool>(ID{"boardEnabled",1},"PRE five-slot board",true,juce::AudioParameterBoolAttributes().withAutomatable(false)));
    layout.add(std::make_unique<juce::AudioParameterInt>(ID{"boardLowTap",1},"PRE LOW tap after position",0,releasedPedalBoardCapacity,2,juce::AudioParameterIntAttributes().withAutomatable(false)));
    for(int owner=0;owner<releasedPedalBoardCapacity;++owner) {
        layout.add(std::make_unique<juce::AudioParameterInt>(ID{pedalModelID(owner),1},"PRE owner "+juce::String(owner+1)+" model",0,255,0,juce::AudioParameterIntAttributes().withAutomatable(false)));
        layout.add(std::make_unique<juce::AudioParameterInt>(ID{pedalOrderID(owner),1},"PRE position "+juce::String(owner+1)+" owner",0,releasedPedalBoardCapacity-1,owner,juce::AudioParameterIntAttributes().withAutomatable(false)));
        for(int model=0;model<releasedPedalModelCount;++model)pedal_detail::addModelBank(layout,owner,model,1);
    }
}
inline void appendPedalExpansionParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout) {
    for(const auto& group:pedalExpansionGroups)
        for(int owner=0;owner<releasedPedalBoardCapacity;++owner)
            for(int model=group.firstModel;model<group.endModel;++model)pedal_detail::addModelBank(layout,owner,model,group.version);
}
// The extra owners append after ALL released banks. They use the same stable
// model/control IDs as the first five, with their own owner number.
inline constexpr int extraPedalParameterVersion=55;
inline constexpr int extraPedalParameterCount=[] {
    int perOwner=2; // model selection and order insertion rank
    for(int m=0;m<preAnalogModelCount;++m)perOwner+=1+pedalModels[size_t(m)].controlCount;
    return (pedalBoardCapacity-releasedPedalBoardCapacity)*perOwner+3; // LOW extension, split and blend
}();
inline void appendExtraPedalParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout) {
    using ID=juce::ParameterID;
    constexpr int version=extraPedalParameterVersion;
    const auto structural=juce::AudioParameterIntAttributes().withAutomatable(false);
    for(int owner=releasedPedalBoardCapacity;owner<pedalBoardCapacity;++owner) {
        const auto name="PRE owner "+juce::String(owner+1);
        layout.add(std::make_unique<juce::AudioParameterInt>(ID{pedalModelID(owner),version},name+" model",0,255,0,structural));
        layout.add(std::make_unique<juce::AudioParameterInt>(ID{pedalOrderID(owner),version},name+" insertion rank",0,owner,owner,structural));
        for(int model=0;model<preAnalogModelCount;++model)pedal_detail::addModelBank(layout,owner,model,version);
    }
    layout.add(std::make_unique<juce::AudioParameterInt>(ID{"boardLowTapExtra",version},
        "PRE LOW tap beyond position 5",0,pedalBoardCapacity-releasedPedalBoardCapacity,0,structural));
    layout.add(std::make_unique<juce::AudioParameterBool>(ID{"boardParallel",version},
        "PRE parallel routing",false,juce::AudioParameterBoolAttributes().withAutomatable(false)));
    layout.add(std::make_unique<juce::AudioParameterFloat>(ID{"boardBlend",version},
        "PRE parallel A to B",juce::NormalisableRange<float>{0.f,1.f},.5f));
}
// Never extend the owner-major v17/v55 loops. Otherwise each new bank
// would shift every later owner's parameter indices in existing projects.
inline constexpr int analogPedalParameterVersion=60;
inline constexpr int analogPedalModelEnd=54;
inline constexpr int analogPedalParameterCount=[] {
    int perOwner=0;
    for(int m=preAnalogModelCount;m<analogPedalModelEnd;++m)perOwner+=1+pedalModels[size_t(m)].controlCount;
    return pedalBoardCapacity*perOwner;
}();
inline void appendAnalogPedalParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout) {
    for(int owner=0;owner<pedalBoardCapacity;++owner)
        for(int m=preAnalogModelCount;m<analogPedalModelEnd;++m)
            pedal_detail::addModelBank(layout,owner,m,analogPedalParameterVersion);
}
struct PedalBoardParameterCache {
    std::atomic<float>* enabled{};
    std::atomic<float>* lowTap{};
    std::atomic<float>* lowTapExtra{};
    std::atomic<float>* parallel{};
    std::atomic<float>* blend{};
    std::array<std::atomic<float>*,pedalBoardCapacity> models{},order{};
    // Avoid increasing the processor's stack footprint. Bind once on creation.
    struct OwnerBank {
        std::array<std::atomic<float>*,pedalModelCount> bypass{};
        std::array<std::array<std::atomic<float>*,pedalMaxControls>,pedalModelCount> controls{};
    };
    std::unique_ptr<OwnerBank[]> banks=std::make_unique<OwnerBank[]>(pedalBoardCapacity);
    void bind(juce::AudioProcessorValueTreeState& state) {
        enabled=state.getRawParameterValue("boardEnabled"); lowTap=state.getRawParameterValue("boardLowTap");
        lowTapExtra=state.getRawParameterValue("boardLowTapExtra");
        parallel=state.getRawParameterValue("boardParallel");
        blend=state.getRawParameterValue("boardBlend");
        for(int owner=0;owner<pedalBoardCapacity;++owner) {
            models[(size_t)owner]=state.getRawParameterValue(pedalModelID(owner));
            for(int model=0;model<pedalModelCount;++model)banks[size_t(owner)].bypass[(size_t)model]=state.getRawParameterValue(pedalBypassID(owner,model));
            order[(size_t)owner]=state.getRawParameterValue(pedalOrderID(owner));
            for(int model=1;model<pedalModelCount;++model) for(int c=0;c<pedalModel(model).controlCount;++c)
                banks[size_t(owner)].controls[(size_t)model][(size_t)c]=state.getRawParameterValue(pedalControlID(owner,model,c));
        }
    }
    PedalBoardState read() const noexcept {
        PedalBoardState s;
        s.enabled=enabled!=nullptr && enabled->load()>.5f;
        s.parallel=parallel!=nullptr && parallel->load()>.5f;
        if(blend)s.blend=blend->load();
        if(lowTap)s.lowTap=juce::roundToInt(lowTap->load());
        if(s.lowTap==releasedPedalBoardCapacity && lowTapExtra)
            s.lowTap+=juce::jlimit(0,pedalBoardCapacity-releasedPedalBoardCapacity,juce::roundToInt(lowTapExtra->load()));
        for(int owner=0;owner<pedalBoardCapacity;++owner) {
            const auto index=(size_t)owner;
            if(order[index])s.order[index]=juce::roundToInt(order[index]->load());
            const int raw=models[index]?juce::roundToInt(models[index]->load()):0;
            auto& instance=s.instances[index];instance=defaultPedalInstance(raw>=0 && raw<pedalModelCount?raw:0);
            const auto* bypassValue=banks[index].bypass[(size_t)instance.model];
            instance.bypass=bypassValue!=nullptr && bypassValue->load()>.5f;
            for(int c=0;c<pedalModel(instance.model).controlCount;++c)
                if(const auto* value=banks[index].controls[(size_t)instance.model][(size_t)c])instance.controls[(size_t)c]=value->load();
        }
        s.order=decodePedalOrder(s.order);
        sanitisePedalBoard(s);return s;
    }
};
} // namespace spectralforge
