#pragma once
#include "AmpDisplayNames.h"
#include "AmpNativeCatalog.h"
#include <juce_audio_processors/juce_audio_processors.h>

namespace spectralforge {
// These IDs are appended after every released parameter. None reuses amp1/2/3
// or the first corrective release's extension/channel parameter indices.
inline juce::String ampNativePrefix(int context) { return "nativeAmp_c"+juce::String(context); }
inline juce::String ampNativeEnabledID(int context) { return ampNativePrefix(context)+"_enabled"; }
inline juce::String ampNativeSoloID(int context) { return ampNativePrefix(context)+"_solo"; }
inline juce::String ampNativeModelID(int context) { return ampNativePrefix(context)+"_model"; }
inline juce::String ampNativeChannelID(int context,int model) { return ampNativePrefix(context)+"_m"+juce::String(model)+"_channel"; }
inline juce::String ampNativeRouteID(int context,int model) { return ampNativePrefix(context)+"_m"+juce::String(model)+"_route"; }
inline juce::String ampNativeControlID(int context,int model,int control,int channel=0) {
    if(model==firstOriginalAmpModel)return "originalAmp_c"+juce::String(context)+"_nastrond_"+(channel>0?"ch"+juce::String(channel)+"_":juce::String{})+original::controls[(size_t)control].id;
    if(model==niflheimrAmpModel)return "originalAmp_c"+juce::String(context)+"_niflheimr_ch"+juce::String(channel)+"_"+niflheimr::controls[(size_t)control].id;
    return ampNativePrefix(context)+"_m"+juce::String(model)+"_"+juce::String(ampNativePanel(model).controls[(size_t)control].key).replaceCharacter('.','_');
}
inline juce::String ampNativeInputTrimID(int context) { return ampNativePrefix(context)+"_inputTrim"; }
inline juce::String ampNativeOutputLevelID(int context) { return ampNativePrefix(context)+"_outputLevel"; }
inline constexpr const char* ampNativeContextNames[]{"Classic","Dual A","Dual B","Matrix Low","Matrix Mid","Matrix High"};
// Metro Clean (model 11) was released with a 14-control single-channel panel.
// Its TT-800 remodel (docs/METRO_CLEAN_TT800.md) keeps those 14 host
// parameters at their released positions, IDs, ranges and defaults. Eleven
// carry the TT-800 shared input and MODERN channel controls; the three without
// a TT-800 counterpart stay registered as retired parameters that no engine
// reads. Every other TT-800 control is appended (metroCleanTT800ParameterVersion).
struct ReleasedNativeControl {const char* key; const char* label; bool knob; float initial; float maximum;};
inline constexpr int metroCleanAmpModel=static_cast<int>(AmpModel::subwayClean);
inline constexpr ReleasedNativeControl metroCleanReleasedControls[]{
    {"hw.input","INPUT",true,.5f,1.f},{"hw.high_pass","HIGH PASS",true,.5f,1.f},{"hw.voicing","VOICING",true,.5f,1.f},
    {"hw.bass","BASS",true,.5f,1.f},{"hw.lo_mid_frequency","LO MID FREQUENCY",true,.5f,1.f},{"hw.lo_mid","LO MID",true,.5f,1.f},
    {"hw.hi_mid_frequency","HI MID FREQUENCY",true,.5f,1.f},{"hw.hi_mid","HI MID",true,.5f,1.f},{"hw.treble","TREBLE",true,.5f,1.f},
    {"hw.master","MASTER",true,.5f,1.f},{"hw.deep","DEEP",false,0.f,1.f},{"hw.bright","BRIGHT",false,0.f,1.f},
    {"hw.mute","MUTE",false,0.f,1.f},{"hw.input_type","INPUT TYPE",false,0.f,1.f}};
constexpr bool metroCleanReleasedKey(std::string_view key) noexcept {
    for(const auto& released:metroCleanReleasedControls)if(key==released.key)return true;
    return false;
}
// Retired released IDs: registered for host/session compatibility only.
inline juce::String metroCleanRetiredID(int context,const char* key) {
    return ampNativePrefix(context)+"_m"+juce::String(metroCleanAmpModel)+"_"+juce::String(key).replaceCharacter('.','_');
}
inline constexpr int metroCleanTT800ParameterVersion=34;
constexpr int metroCleanTT800ParameterCount() noexcept {
    int count=0;
    for(const auto& control:ampNativePanels[size_t(metroCleanAmpModel)].controls)if(!metroCleanReleasedKey(control.key))++count;
    return count*ampNativeContextCount;
}
inline juce::String metroCleanParameterName(int context,const AmpNativeControl& control) {
    return juce::String(ampNativeContextNames[context])+" native "+juce::String::fromUTF8(ampDisplayName(metroCleanAmpModel))+" "
        +juce::String::fromUTF8(control.group)+" "+juce::String::fromUTF8(control.label);
}
inline void addAmpNativeParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout) {
    const auto structural=juce::AudioParameterIntAttributes().withAutomatable(false);
    for(int context=0;context<ampNativeContextCount;++context) {
        const auto prefix=juce::String(ampNativeContextNames[context])+" native ";
        layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{ampNativeEnabledID(context),1},prefix+"engine",true,juce::AudioParameterBoolAttributes().withAutomatable(false)));
        layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{ampNativeSoloID(context),1},prefix+"software solo footswitch",false));
        layout.add(std::make_unique<juce::AudioParameterInt>(juce::ParameterID{ampNativeModelID(context),1},prefix+"model",0,255,2,structural));
        for(auto pair:{std::pair{ampNativeInputTrimID(context),"software input trim"},std::pair{ampNativeOutputLevelID(context),"software output level"}})
            layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{pair.first,1},prefix+pair.second,juce::NormalisableRange<float>(-24.f,24.f,.01f),0.f));
        // Freeze the released six-context ordering. New models must be added
        // AFTER the complete released layout (including POST), not here.
        for(int model=0;model<releasedNativeAmpModelCount;++model) {
            const auto& panel=ampNativePanel(model);const auto name=prefix+juce::String::fromUTF8(ampDisplayName(model))+" ";
            // Fixed raw reserved range does not renormalize host data when a
            // panel revision gains another channel or an input route.
            layout.add(std::make_unique<juce::AudioParameterInt>(juce::ParameterID{ampNativeChannelID(context,model),1},name+"channel",0,15,panel.defaultChannel,structural));
            layout.add(std::make_unique<juce::AudioParameterInt>(juce::ParameterID{ampNativeRouteID(context,model),1},name+"input route",0,15,0,structural));
            if(model==metroCleanAmpModel) {
                // Released order, ranges and defaults; never the remodelled panel order.
                for(const auto& released:metroCleanReleasedControls) {
                    const int c=ampNativeControlIndex(model,released.key);
                    const auto id=c>=0?ampNativeControlID(context,model,c):metroCleanRetiredID(context,released.key);
                    const auto label=c>=0?metroCleanParameterName(context,panel.controls[size_t(c)]):name+"retired "+released.label;
                    jassert(c<0 || (panel.controls[size_t(c)].initial==released.initial && panel.controls[size_t(c)].maximum==released.maximum
                        && (panel.controls[size_t(c)].kind==AmpNativeControlKind::knob)==released.knob));
                    layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{id,1},label,
                        juce::NormalisableRange<float>(0.f,released.maximum,released.knob?.001f:1.f),released.initial));
                }
                continue;
            }
            for(size_t c=0;c<panel.controls.size();++c) {
                const auto& k=panel.controls[c];
                layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{ampNativeControlID(context,model,(int)c),1},name+k.label,
                    juce::NormalisableRange<float>(k.minimum,k.maximum,k.kind==AmpNativeControlKind::knob?.001f:1.f),k.initial));
            }
        }
    }
}
// 1.6 reference heads (models 26-30) append after the saturation bank.
inline constexpr int referenceAmpParameterVersion=20;
inline constexpr int referenceAmpParameterCount() noexcept {
    int count=0;
    for(int model=firstReferenceAmpModel;model<firstExpansionAmpModel;++model)count+=2+int(ampNativePanels[size_t(model)].controls.size());
    return count*ampNativeContextCount;
}
// Six heads (models 31-36) append after every released bank (docs/AMP_EXPANSION_36.md).
inline constexpr int expansionAmpParameterVersion=54;
inline constexpr int expansionAmpParameterCount() noexcept {
    int count=0;
    for(int model=firstExpansionAmpModel;model<ampModelCount;++model)count+=2+int(ampNativePanels[size_t(model)].controls.size());
    return count*ampNativeContextCount;
}
// versionHint 0 keeps the released hints (1, or 3 for the originals); later
// appended groups pass their own release hint.
inline void appendNewAmpNativeParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout, int first=releasedNativeAmpModelCount, int last=firstOriginalAmpModel, int versionHint=0) {
    const auto structural=juce::AudioParameterIntAttributes().withAutomatable(false);
    for(int model=first;model<last;++model)
        for(int context=0;context<ampNativeContextCount;++context) {
            const int version=versionHint>0?versionHint:model>=firstOriginalAmpModel?3:1;
            const auto& panel=ampNativePanel(model);
            const auto name=juce::String(ampNativeContextNames[context])+" native "+juce::String::fromUTF8(ampDisplayName(model))+" ";
            layout.add(std::make_unique<juce::AudioParameterInt>(juce::ParameterID{ampNativeChannelID(context,model),version},name+"channel",0,15,panel.defaultChannel,structural));
            layout.add(std::make_unique<juce::AudioParameterInt>(juce::ParameterID{ampNativeRouteID(context,model),version},name+"input route",0,15,0,structural));
            for(size_t c=0;c<panel.controls.size();++c) {
                const auto& k=panel.controls[c];
                auto range=juce::NormalisableRange<float>(k.minimum,k.maximum,k.kind==AmpNativeControlKind::knob?.001f:1.f);
                if(model==firstOriginalAmpModel && c==size_t(original::Control::midFrequency))range.setSkewForCentre(850);
                layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{ampNativeControlID(context,model,int(c)),version},name+k.label,range,k.initial));
            }
        }
}
// Metro Clean TT-800 controls without a released D-800+ parameter (the CLASSIC
// channel and O/D SYMMETRY), version hint 34, after every earlier bank. Their
// defaults leave a released session on the MODERN channel sounding as saved.
inline void appendMetroCleanTT800Parameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout) {
    const auto& panel=ampNativePanel(metroCleanAmpModel);
    for(int context=0;context<ampNativeContextCount;++context)
        for(size_t c=0;c<panel.controls.size();++c) {
            const auto& k=panel.controls[c];
            if(metroCleanReleasedKey(k.key))continue;
            layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{ampNativeControlID(context,metroCleanAmpModel,int(c)),metroCleanTT800ParameterVersion},
                metroCleanParameterName(context,k),juce::NormalisableRange<float>(k.minimum,k.maximum,k.kind==AmpNativeControlKind::knob?.001f:1.f),k.initial));
        }
}
inline juce::String originalResponseID(int context,int channel) {return "originalAmp_c"+juce::String(context)+"_nastrond_ch"+juce::String(channel)+"_response";}
// Append after ALL v1 Original parameters. Bank zero keeps its released IDs.
inline void appendOriginalChannelParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout) {
    for(int context=0;context<ampNativeContextCount;++context)for(int channel=0;channel<original::channelCount;++channel) {
        const auto label=juce::String(ampNativeContextNames[context])+" Náströnd "+juce::String::fromUTF8(original::channelNames[channel])+" ";
        layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{originalResponseID(context,channel),4},label+"response revision",true,juce::AudioParameterBoolAttributes().withAutomatable(false)));
        if(channel==0)continue;
        for(size_t c=0;c<original::controlCount;++c) {
            const auto& k=original::controls[c];auto range=juce::NormalisableRange<float>(k.minimum,k.maximum,.001f);
            if(c==size_t(original::Control::midFrequency))range.setSkewForCentre(850);
            layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{ampNativeControlID(context,firstOriginalAmpModel,int(c),channel),4},label+k.label,range,original::channelState(channel).values[c]));
        }
    }
}
// Append after every released Náströnd channel bank. All five Niflheimr
// channels own fourteen controls; bank zero uses the same explicit ID shape.
inline void appendNiflheimrParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout) {
    const auto structural=juce::AudioParameterIntAttributes().withAutomatable(false);
    for(int context=0;context<ampNativeContextCount;++context) {
        const auto name=juce::String(ampNativeContextNames[context])+" Niflheimr ";
        layout.add(std::make_unique<juce::AudioParameterInt>(juce::ParameterID{ampNativeChannelID(context,niflheimrAmpModel),5},name+"channel",0,15,0,structural));
        layout.add(std::make_unique<juce::AudioParameterInt>(juce::ParameterID{ampNativeRouteID(context,niflheimrAmpModel),5},name+"input route",0,15,0,structural));
        for(int channel=0;channel<niflheimr::channelCount;++channel)for(size_t c=0;c<niflheimr::controlCount;++c) {
            const auto& k=niflheimr::controls[c];auto range=juce::NormalisableRange<float>(k.minimum,k.maximum,.001f);
            if(c==size_t(niflheimr::Control::midFrequency))range.setSkewForCentre(650);
            layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{ampNativeControlID(context,niflheimrAmpModel,int(c),channel),5},
                name+juce::String::fromUTF8(niflheimr::channelNames[channel])+" "+k.label,range,niflheimr::channelState(channel).values[c]));
        }
    }
}
struct AmpNativeParameterCache {
    std::array<std::atomic<float>*,ampNativeContextCount> enabled{},models{},inputTrim{},outputLevel{},solo{};
    using ModelBank=std::array<std::atomic<float>*,ampModelCount>;
    std::array<ModelBank,ampNativeContextCount> channels{},routes{};
    std::array<std::array<std::array<std::atomic<float>*,maxAmpNativeControls>,ampModelCount>,ampNativeContextCount> controls{};
    std::array<std::array<std::array<std::atomic<float>*,original::controlCount>,original::channelCount>,ampNativeContextCount> originalControls{};
    std::array<std::array<std::array<std::atomic<float>*,niflheimr::controlCount>,niflheimr::channelCount>,ampNativeContextCount> niflheimrControls{};
    std::array<std::array<std::atomic<float>*,original::channelCount>,ampNativeContextCount> originalResponse{};
    void bind(juce::AudioProcessorValueTreeState& state) {
        for(int context=0;context<ampNativeContextCount;++context) {
            const auto c=(size_t)context; enabled[c]=state.getRawParameterValue(ampNativeEnabledID(context));models[c]=state.getRawParameterValue(ampNativeModelID(context));
            for(int channel=0;channel<original::channelCount;++channel) {
                originalResponse[c][size_t(channel)]=state.getRawParameterValue(originalResponseID(context,channel));
                for(size_t k=0;k<original::controlCount;++k)originalControls[c][size_t(channel)][k]=state.getRawParameterValue(ampNativeControlID(context,firstOriginalAmpModel,int(k),channel));
            }
            for(int channel=0;channel<niflheimr::channelCount;++channel)
                for(size_t k=0;k<niflheimr::controlCount;++k)niflheimrControls[c][size_t(channel)][k]=state.getRawParameterValue(ampNativeControlID(context,niflheimrAmpModel,int(k),channel));
            solo[c]=state.getRawParameterValue(ampNativeSoloID(context));
            inputTrim[c]=state.getRawParameterValue(ampNativeInputTrimID(context));outputLevel[c]=state.getRawParameterValue(ampNativeOutputLevelID(context));
            for(int model=0;model<ampModelCount;++model) {
                const auto m=(size_t)model; channels[c][m]=state.getRawParameterValue(ampNativeChannelID(context,model));routes[c][m]=state.getRawParameterValue(ampNativeRouteID(context,model));
                for(size_t k=0;k<ampNativePanel(model).controls.size();++k)controls[c][m][k]=state.getRawParameterValue(ampNativeControlID(context,model,(int)k));
            }
        }
    }
    static float value(const std::atomic<float>* p,float fallback) noexcept { if(!p)return fallback;const float v=p->load(std::memory_order_relaxed);return std::isfinite(v)?v:fallback; }
    // channel: read that channel's state instead of the selected one (-1: the selected channel).
    AmpNativeState read(int context,int channel=-1) const noexcept {
        context=juce::jlimit(0,ampNativeContextCount-1,context);const auto c=(size_t)context;
        const int raw=(int)std::round(juce::jlimit(0.f,255.f,value(models[c],2.f)));
        auto s=defaultAmpNativeState(raw<ampModelCount?raw:2);const auto m=(size_t)s.model;
        s.soloEnabled=value(solo[c],0.f)>.5f;s.enabled=ampRequiresNative(s.model)||value(enabled[c],0.f)>.5f;s.channel=channel>=0?juce::jlimit(0,15,channel):(int)std::round(juce::jlimit(0.f,15.f,value(channels[c][m],(float)s.channel)));
        s.inputRoute=(int)std::round(juce::jlimit(0.f,15.f,value(routes[c][m],0)));
        s.inputTrimDb=juce::jlimit(-24.f,24.f,value(inputTrim[c],0));s.outputLevelDb=juce::jlimit(-24.f,24.f,value(outputLevel[c],0));
        for(size_t k=0;k<ampNativePanel(s.model).controls.size();++k)s.values[k]=value(controls[c][m][k],s.values[k]);
        if(s.model==firstOriginalAmpModel) {
            const auto channel=size_t(juce::jlimit(0,original::channelCount-1,s.channel));
            s.originalModern=value(originalResponse[c][channel],1)>.5f;
            for(size_t k=0;k<original::controlCount;++k)s.values[k]=value(originalControls[c][channel][k],original::channelState(int(channel)).values[k]);
        }
        if(s.model==niflheimrAmpModel) {
            const auto channel=size_t(juce::jlimit(0,niflheimr::channelCount-1,s.channel));
            for(size_t k=0;k<niflheimr::controlCount;++k)s.values[k]=value(niflheimrControls[c][channel][k],niflheimr::channelState(int(channel)).values[k]);
        }
        sanitiseAmpNativeState(s);return s;
    }
};
} // namespace spectralforge
