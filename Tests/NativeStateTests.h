#pragma once
#include "PluginProcessor.h"
#include "ParameterLayoutChecks.h"
#include <memory>
#include <stdexcept>
#include <set>

namespace nativeStateTests {
inline void require(bool ok,const char* message) {if(!ok)throw std::runtime_error(message);}
inline void set(ChimeraProcessor& p,const juce::String& id,float value) {
    auto* parameter=p.parameters().getParameter(id);require(parameter!=nullptr,"Native state parameter missing");
    parameter->setValueNotifyingHost(parameter->convertTo0to1(value));
}
inline float get(ChimeraProcessor& p,const juce::String& id) {
    const auto* parameter=p.parameters().getRawParameterValue(id);require(parameter!=nullptr,"Native state raw parameter missing");return parameter->load();
}
inline void run(const juce::File& directory) {
    using namespace spectralforge;
    const auto storage=std::make_unique<ChimeraProcessor>();auto& p=*storage;
    const auto recalledStorage=std::make_unique<ChimeraProcessor>();auto& recalled=*recalledStorage;
    juce::StringArray checked;
    // Released host ordinals (including POST) precede all new E670FE banks.
    const int throughV53=parameterLayoutTests::countThroughV53(p);
    const int throughV55=parameterLayoutTests::countThroughV55(p);
    static_assert(postParallelParameterVersion==56 && postParallelParameterCount==3);
    constexpr std::array<const char*,3> routingIDs{"postParallel","postSplit","postBlend"};
    static_assert(cabEightTenParameterVersion==57 && mixerParameterVersion==58);
    static_assert(postChainParameterVersion==59 && postChainParameterCount==4);
    constexpr std::array<const char*,4> chainIDs{"postChainLo","postChainHi","postPinnedLo","postPinnedHi"};
    static_assert(analogPedalParameterVersion==60 && analogPedalParameterCount==110);
    static_assert(analogRoutingVersion==61 && analogRoutingParameterCount==10);
    const int throughV59=parameterLayoutTests::countThroughV59(p);
    int preDI=0,routingDI=0;
    int extraPedalCount=0,routingCount=0,cab810=0,mixFaders=0,chainCount=0;
    bool sawAppended=false;int expansionAmpCount=0,reverbKeyAutoCount=0,synthFxOrderCount=0,reverbKeyMidiCount=0,reverbDrawCount=0,reverbKeyCount=0,reverbShimmerCount=0,reverbCharacterCount=0,reverbShapeMoreCount=0,reverbDecayCount=0,reverbShapeCount=0,reverbControlsCount=0,synthTableImportCount=0,synthEffectsCount=0,synthSequencerCount=0,synthFiltersCount=0,wavetableCount=0,extraSlotCount=0,creativePageCount=0,eqCount=0,appended=0,originalCount=0,channelCount=0,niflheimrCount=0,cabCount=0,originalCabCount=0,expandedCabCount=0,layoutCabCount=0,tunerCount=0,dynamicsCount=0,independentDynamicsCount=0,extraGateCount=0,cutBypassCount=0,pedalExpansionCount=0,stereoCount=0,saturationCount=0,referenceAmpCount=0,fltCount=0,postExpansionCount=0,effectExtensionCount=0,creativeCount=0,synthCount=0,sidechainCount=0,orderCount=0,modulationCount=0,sixBandCount=0,truePeakCount=0,autoOversamplingCount=0,metroCleanCount=0,secondSlotCount=0,roomCount=0,roomAdvancedCount=0,roomSpaceCount=0;
    juce::StringArray tunerIDs{"tunerProfile","tunerDisplay","tunerString"};
    for(int i=1;i<=8;++i){tunerIDs.add("tunerNote"+juce::String(i));tunerIDs.add("tunerOffset"+juce::String(i));}
    juce::StringArray independentDynamicsIDs{"mbOn","mbMix","mbDetector","mbCrossover1","mbCrossover2","mbCrossover3"};
    for(int band=0;band<4;++band)for(const auto* field:{"bypass","mode","threshold","range","ratio","attack","release","knee","makeup","solo"})independentDynamicsIDs.add(multibandID(band,field));
    for(const auto* id:{"deEsserOn","deEsserFrequency","deEsserThreshold","deEsserRange","deEsserAttack","deEsserRelease","deEsserRatio","deEsserKnee","deEsserListen"})independentDynamicsIDs.add(id);
    for(auto* parameter:p.getParameters()) {
        const auto* id=dynamic_cast<juce::AudioProcessorParameterWithID*>(parameter);
        require(id!=nullptr,"Parameter lacks a stable ID");
        const bool isNew=id->paramID.startsWith("nativeAmp_") && id->paramID.contains("_m23_");
        const bool isNiflheimr=(id->paramID.startsWith("originalAmp_") && id->paramID.contains("_niflheimr_ch"))
            || (id->paramID.startsWith("nativeAmp_") && id->paramID.contains("_m25_"));
        const bool isCab=id->paramID.startsWith("cabA") || id->paramID.startsWith("cabB") || id->paramID.startsWith("cabblend");
        const int tunerIndex=tunerIDs.indexOf(id->paramID);
        // POST second slots (docs/POST_SECOND_SLOTS.md): the last bank, version 35, orderPost8-14 then "slot2_" copies.
        // CREATIVE page (docs/CREATIVE_PAGE.md): the last bank, version 36, slot 1 then slot 2.
        if(parameter->getVersionHint()==analogRoutingVersion){
            constexpr std::array<const char*,10> ids{"inputBuffer","bufferTrim","bufferLoad","bufferStudio","mixDIOn",
                "mixDITrim","mixDIFader","mixDIInvert","mixDIMute","mixDISolo"};
            const auto* ranged=dynamic_cast<const juce::RangedAudioParameter*>(parameter);
            require(routingDI<analogRoutingParameterCount && id->paramID==ids[size_t(routingDI)]
                    && parameter->getParameterIndex()==throughV59+analogPedalParameterCount+routingDI
                    && parameter->isAutomatable()==(routingDI!=3) && ranged
                    && std::abs(ranged->convertFrom0to1(parameter->getDefaultValue())-(routingDI==2?100.f:0.f))<.001f,
                    "Analog routing identity, ordinal, automation or default changed");
            ++routingDI;
        }
        else if(parameter->getVersionHint()==analogPedalParameterVersion){
            const int owner=preDI/11, slot=preDI%11, model=slot<7?52:53, field=slot<7?slot:slot-7;
            require(owner<pedalBoardCapacity && parameter->getParameterIndex()==throughV59+preDI
                && id->paramID==(field==0?pedalBypassID(owner,model):pedalControlID(owner,model,field-1)),
                "Analog pedal bank identity or ordinal changed");
            ++preDI;
        }
        else if(parameter->getVersionHint()==postChainParameterVersion){
            const auto* ranged=dynamic_cast<const juce::RangedAudioParameter*>(parameter);
            const int index=throughV55+postParallelParameterCount+cabEightTenParameterCount+mixerParameterCount+chainCount;
            require(chainCount<postChainParameterCount && id->paramID==chainIDs[size_t(chainCount)]
                    && parameter->getParameterIndex()==index && !parameter->isAutomatable() && ranged
                    && ranged->convertFrom0to1(0.f)==(chainCount<2?-1.f:0.f)
                    && ranged->convertFrom0to1(1.f)==(chainCount<2?16383.f:4095.f)
                    && ranged->convertFrom0to1(parameter->getDefaultValue())==(chainCount<2?-1.f:(chainCount==2?63.f:0.f)),
                    "POST assignment mask identity, ordinal, range or default changed");
            ++chainCount;
        }
        else if(parameter->getVersionHint()==mixerParameterVersion){
            const auto* ranged=dynamic_cast<const juce::RangedAudioParameter*>(parameter);
            require(mixFaders<3 && id->paramID==mixerTrimID(mixFaders) && parameter->isAutomatable()
                    && parameter->getParameterIndex()==throughV55+postParallelParameterCount+cabEightTenParameterCount+mixFaders
                    && ranged && std::abs(ranged->convertFrom0to1(parameter->getDefaultValue()))<.001f,
                    "Mixer trim identity, ordinal or unity default changed");
            ++mixFaders;
        }
        else if(parameter->getVersionHint()==cabEightTenParameterVersion){
            require(cab810<3 && id->paramID==cabLayoutID(cab810,"eightTen") && parameter->isBoolean()
                    && parameter->getParameterIndex()==throughV55+postParallelParameterCount+cab810
                    && parameter->getDefaultValue()==0.f,"8x10 CAB append-only contract");
            ++cab810;
        }
        else if(parameter->getVersionHint()==postParallelParameterVersion){
            require(routingCount<postParallelParameterCount && id->paramID==routingIDs[size_t(routingCount)]
                    && parameter->getParameterIndex()==throughV55+routingCount && parameter->isAutomatable()==(routingCount==2),
                    "Version 56 POST routing IDs, ordinals or automation changed");
            const auto* ranged=dynamic_cast<const juce::RangedAudioParameter*>(parameter);
            require(ranged!=nullptr,"POST routing parameter has no range");
            const auto initial=ranged->convertFrom0to1(parameter->getDefaultValue());
            if(routingCount==0)
                require(parameter->isBoolean() && initial==0.f,"POST routing must default to serial");
            else if(routingCount==1)
                require(ranged->convertFrom0to1(0.f)==1.f && ranged->convertFrom0to1(1.f)==postBlockCount-1
                        && parameter->getNumSteps()==postBlockCount-1 && initial==4.f,"POST split range or default changed");
            else
                require(ranged->convertFrom0to1(0.f)==0.f && ranged->convertFrom0to1(1.f)==1.f && initial==.5f,
                        "POST blend range or default changed");
            ++routingCount;
        }
        else if(parameter->getVersionHint()==extraPedalParameterVersion){
            require(parameter->getParameterIndex()==throughV53+expansionAmpParameterCount()+extraPedalCount && id->paramID.startsWith("board"),
                    "Extra PRE owners must append after the six version 54 heads");++extraPedalCount;}
        else if(parameter->getVersionHint()==spectralforge::expansionAmpParameterVersion){
            require(parameter->getParameterIndex()==throughV53+expansionAmpCount && id->paramID.startsWith("nativeAmp_"),"Version 54 six-head ordinals changed");++expansionAmpCount;}
        else if(parameter->getVersionHint()==spectralforge::synthFxOrderParameterVersion){   // SYNTH effect order (docs/SYNTH_EFFECT_ORDER.md), between the reverb key and the reverb's drawn shape
            require(parameter->getParameterIndex()==throughV53-(spectralforge::synthFxOrderParameterCount+spectralforge::postReverbDrawParameterCount+spectralforge::postReverbKeyMidiParameterCount+spectralforge::postReverbKeyAutoParameterCount) && id->paramID=="synthFxOrder" && !parameter->isAutomatable(),"SYNTH effect order must follow the reverb key, at version 50, and not automatable");++synthFxOrderCount;}
        else if(parameter->getVersionHint()==spectralforge::postReverbDecayParameterVersion){   // POST reverb decay (docs/POST_REVERB_DECAY.md), appended last
            require(parameter->getParameterIndex()==throughV53-spectralforge::postReverbAfterShapeParameterCount+reverbDecayCount && reverbDecayCount<spectralforge::postReverbDecayParameterCount && id->paramID==spectralforge::reverbDecayID(reverbDecayCount) && parameter->isAutomatable(),"POST reverb decay must follow the reverb shape, at version 45, slot 1 first");++reverbDecayCount;}
        else if(parameter->getVersionHint()==spectralforge::postReverbShapeMoreParameterVersion){   // more of the POST reverb shape (docs/POST_REVERB_SHAPE_MORE.md), appended last
            require(parameter->getParameterIndex()==throughV53-(spectralforge::postReverbShapeMoreParameterCount+spectralforge::postReverbCharacterParameterCount+spectralforge::postReverbShimmerParameterCount+spectralforge::postReverbKeyParameterCount+spectralforge::synthFxOrderParameterCount+spectralforge::postReverbDrawParameterCount+spectralforge::postReverbKeyMidiParameterCount+spectralforge::postReverbKeyAutoParameterCount)+reverbShapeMoreCount && reverbShapeMoreCount<spectralforge::postReverbShapeMoreParameterCount && id->paramID==spectralforge::reverbShapeMoreID(reverbShapeMoreCount/spectralforge::postReverbShapeMorePerSlot,reverbShapeMoreCount%spectralforge::postReverbShapeMorePerSlot) && parameter->isAutomatable(),"More of the POST reverb shape must follow the reverb decay, at version 46, slot 1 first");++reverbShapeMoreCount;}
        else if(parameter->getVersionHint()==spectralforge::postReverbCharacterParameterVersion){   // POST reverb character (docs/POST_REVERB_CHARACTER.md), appended last
            require(parameter->getParameterIndex()==throughV53-(spectralforge::postReverbCharacterParameterCount+spectralforge::postReverbShimmerParameterCount+spectralforge::postReverbKeyParameterCount+spectralforge::synthFxOrderParameterCount+spectralforge::postReverbDrawParameterCount+spectralforge::postReverbKeyMidiParameterCount+spectralforge::postReverbKeyAutoParameterCount)+reverbCharacterCount && reverbCharacterCount<spectralforge::postReverbCharacterParameterCount && id->paramID==spectralforge::reverbCharacterID(reverbCharacterCount/spectralforge::postReverbCharacterPerSlot,reverbCharacterCount%spectralforge::postReverbCharacterPerSlot) && parameter->isAutomatable(),"POST reverb character must follow the added shape controls, at version 47, slot 1 first");++reverbCharacterCount;}
        else if(parameter->getVersionHint()==spectralforge::postReverbShimmerParameterVersion){   // POST reverb shimmer (docs/POST_REVERB_SHIMMER.md), appended last
            require(parameter->getParameterIndex()==throughV53-(spectralforge::postReverbShimmerParameterCount+spectralforge::postReverbKeyParameterCount+spectralforge::synthFxOrderParameterCount+spectralforge::postReverbDrawParameterCount+spectralforge::postReverbKeyMidiParameterCount+spectralforge::postReverbKeyAutoParameterCount)+reverbShimmerCount && reverbShimmerCount<spectralforge::postReverbShimmerParameterCount && id->paramID==spectralforge::reverbShimmerID(reverbShimmerCount/spectralforge::postReverbShimmerPerSlot,reverbShimmerCount%spectralforge::postReverbShimmerPerSlot) && parameter->isAutomatable(),"POST reverb shimmer must follow the character, at version 48, slot 1 first");++reverbShimmerCount;}
        else if(parameter->getVersionHint()==spectralforge::postReverbKeyParameterVersion){   // POST reverb key (docs/POST_REVERB_KEY.md), appended last
            require(parameter->getParameterIndex()==throughV53-(spectralforge::postReverbKeyParameterCount+spectralforge::synthFxOrderParameterCount+spectralforge::postReverbDrawParameterCount+spectralforge::postReverbKeyMidiParameterCount+spectralforge::postReverbKeyAutoParameterCount)+reverbKeyCount && reverbKeyCount<spectralforge::postReverbKeyParameterCount && id->paramID==spectralforge::reverbKeyID(reverbKeyCount/spectralforge::postReverbKeyPerSlot,reverbKeyCount%spectralforge::postReverbKeyPerSlot) && parameter->isAutomatable(),"POST reverb key must follow the shimmer, at version 49, slot 1 first");++reverbKeyCount;}
        else if(parameter->getVersionHint()==spectralforge::postReverbDrawParameterVersion){   // POST reverb drawn shape (docs/POST_REVERB_DRAW.md), appended last
            require(parameter->getParameterIndex()==throughV53-(spectralforge::postReverbDrawParameterCount+spectralforge::postReverbKeyMidiParameterCount+spectralforge::postReverbKeyAutoParameterCount)+reverbDrawCount && reverbDrawCount<spectralforge::postReverbDrawParameterCount && id->paramID==spectralforge::reverbDrawID(reverbDrawCount/spectralforge::postReverbDrawPerSlot,reverbDrawCount%spectralforge::postReverbDrawPerSlot) && parameter->isAutomatable(),"POST reverb drawn shape must follow the SYNTH effect order, at version 51, slot 1 first");++reverbDrawCount;}
        else if(parameter->getVersionHint()==spectralforge::postReverbKeyMidiParameterVersion){   // POST reverb key from MIDI (docs/POST_REVERB_KEY_MIDI.md), appended last
            require(parameter->getParameterIndex()==throughV53-(spectralforge::postReverbKeyMidiParameterCount+spectralforge::postReverbKeyAutoParameterCount)+reverbKeyMidiCount && reverbKeyMidiCount<spectralforge::postReverbKeyMidiParameterCount && id->paramID==spectralforge::reverbKeyMidiID(reverbKeyMidiCount) && parameter->isAutomatable(),"POST reverb key from MIDI must follow the drawn shape, at version 52, slot 1 first");++reverbKeyMidiCount;}
        else if(parameter->getVersionHint()==spectralforge::postReverbKeyAutoParameterVersion){   // POST reverb key found from the playing (docs/POST_REVERB_KEY_AUTO.md), appended last
            require(parameter->getParameterIndex()==throughV53-spectralforge::postReverbKeyAutoParameterCount+reverbKeyAutoCount && reverbKeyAutoCount<spectralforge::postReverbKeyAutoParameterCount && id->paramID==spectralforge::reverbKeyAutoID(reverbKeyAutoCount) && parameter->isAutomatable(),"POST reverb key auto must be last, at version 53, slot 1 first");++reverbKeyAutoCount;}
        else if(parameter->getVersionHint()==spectralforge::postReverbShapeParameterVersion){   // POST reverb tempo shape (docs/POST_REVERB_SHAPE.md), appended last
            require(parameter->getParameterIndex()==throughV53-(spectralforge::postReverbShapeParameterCount+spectralforge::postReverbAfterShapeParameterCount)+reverbShapeCount && reverbShapeCount<spectralforge::postReverbShapeParameterCount && id->paramID==spectralforge::reverbShapeID(reverbShapeCount/spectralforge::postReverbShapePerSlot,reverbShapeCount%spectralforge::postReverbShapePerSlot) && parameter->isAutomatable(),"POST reverb shape must be last, at version 44, slot 1 first");++reverbShapeCount;}
        else if(parameter->getVersionHint()==spectralforge::postReverbControlsParameterVersion){   // POST reverb controls (docs/POST_REVERB_CONTROLS.md), appended last
            const int slot=reverbControlsCount/spectralforge::postReverbControlsPerSlot,control=reverbControlsCount%spectralforge::postReverbControlsPerSlot;
            require(parameter->getParameterIndex()==throughV53-(spectralforge::postReverbControlsParameterCount+(spectralforge::postReverbShapeParameterCount+spectralforge::postReverbAfterShapeParameterCount))+reverbControlsCount && reverbControlsCount<spectralforge::postReverbControlsParameterCount && id->paramID==spectralforge::reverbControlID(slot,control) && parameter->isAutomatable(),"POST reverb controls must be last, at version 43, slot 1 first");++reverbControlsCount;}
        else if(parameter->getVersionHint()==spectralforge::synthTableImportParameterVersion){   // SYNTH imported-table switches (docs/SYNTH_WAVETABLE_IMPORT.md), appended last
            require(parameter->getParameterIndex()==throughV53-(spectralforge::synthTableImportParameterCount+spectralforge::postReverbControlsParameterCount+(spectralforge::postReverbShapeParameterCount+spectralforge::postReverbAfterShapeParameterCount))+synthTableImportCount && id->paramID.startsWith("synthOsc") && id->paramID.endsWith("Imported"),"SYNTH imported-table switches must be last, at version 42");++synthTableImportCount;}
        else if(parameter->getVersionHint()==spectralforge::synthEffectsParameterVersion){   // SYNTH effect rack (docs/SYNTH_EFFECTS.md), appended last
            require(parameter->getParameterIndex()==throughV53-(spectralforge::synthEffectsParameterCount+(spectralforge::synthTableImportParameterCount+spectralforge::postReverbControlsParameterCount+(spectralforge::postReverbShapeParameterCount+spectralforge::postReverbAfterShapeParameterCount)))+synthEffectsCount && id->paramID.startsWith("synthFx"),"SYNTH effect bank must precede the imported-table switches, at version 41");++synthEffectsCount;}
        else if(parameter->getVersionHint()==spectralforge::synthSequencerParameterVersion){   // SYNTH sequencer, macros, second matrix bank (docs/SYNTH_SEQUENCER.md)
            require(parameter->getParameterIndex()==throughV53-(spectralforge::synthEffectsParameterCount+(spectralforge::synthTableImportParameterCount+spectralforge::postReverbControlsParameterCount+(spectralforge::postReverbShapeParameterCount+spectralforge::postReverbAfterShapeParameterCount)))-spectralforge::synthSequencerParameterCount+synthSequencerCount && (id->paramID.startsWith("synthSeq") || id->paramID.startsWith("synthMacro") || id->paramID.startsWith("synthModB")),"SYNTH sequencer bank must follow the filter bank, at version 40");++synthSequencerCount;}
        else if(parameter->getVersionHint()==spectralforge::synthFiltersParameterVersion){   // SYNTH filter 2, routing, distortion (docs/SYNTH_FILTERS.md)
            require(parameter->getParameterIndex()==throughV53-(spectralforge::synthEffectsParameterCount+(spectralforge::synthTableImportParameterCount+spectralforge::postReverbControlsParameterCount+(spectralforge::postReverbShapeParameterCount+spectralforge::postReverbAfterShapeParameterCount)))-spectralforge::synthSequencerParameterCount-spectralforge::synthFiltersParameterCount+synthFiltersCount && (id->paramID.startsWith("synthFilter") || id->paramID.startsWith("synthDist")),"SYNTH filter 2 / distortion bank must follow the wavetable bank, at version 39");++synthFiltersCount;}
        else if(parameter->getVersionHint()==spectralforge::synthWavetableParameterVersion){   // SYNTH wavetables (docs/SYNTH_WAVETABLE.md), appended last
            require(parameter->getParameterIndex()==throughV53-(spectralforge::synthOscCount*spectralforge::synthWavetableParametersPerOsc+spectralforge::synthFiltersParameterCount+spectralforge::synthSequencerParameterCount+(spectralforge::synthEffectsParameterCount+(spectralforge::synthTableImportParameterCount+spectralforge::postReverbControlsParameterCount+(spectralforge::postReverbShapeParameterCount+spectralforge::postReverbAfterShapeParameterCount))))+wavetableCount && id->paramID.startsWith("synthOsc"),"SYNTH wavetable bank must be last, at version 38");++wavetableCount;}
        else if(parameter->getVersionHint()==spectralforge::postExtraSlotParameterVersion){   // POST slots 3 and 4 (docs/POST_FOUR_SLOTS.md), appended last
            const bool order=extraSlotCount<spectralforge::postExtraSlotOrderParameterCount;
            require(parameter->getParameterIndex()==throughV53-(spectralforge::synthOscCount*spectralforge::synthWavetableParametersPerOsc+spectralforge::synthFiltersParameterCount+spectralforge::synthSequencerParameterCount+(spectralforge::synthEffectsParameterCount+(spectralforge::synthTableImportParameterCount+spectralforge::postReverbControlsParameterCount+(spectralforge::postReverbShapeParameterCount+spectralforge::postReverbAfterShapeParameterCount))))-spectralforge::postExtraSlotParameterCount()+extraSlotCount && (order?id->paramID.startsWith("orderPost") && !parameter->isAutomatable():id->paramID.startsWith("slot3_") || id->paramID.startsWith("slot4_")),"POST slot 3 / 4 bank must be last, at version 37, order slots first");++extraSlotCount;}
        else if(parameter->getVersionHint()==spectralforge::creativePageParameterVersion){require(parameter->getParameterIndex()==throughV53-(spectralforge::synthOscCount*spectralforge::synthWavetableParametersPerOsc+spectralforge::synthFiltersParameterCount+spectralforge::synthSequencerParameterCount+(spectralforge::synthEffectsParameterCount+(spectralforge::synthTableImportParameterCount+spectralforge::postReverbControlsParameterCount+(spectralforge::postReverbShapeParameterCount+spectralforge::postReverbAfterShapeParameterCount))))-spectralforge::postExtraSlotParameterCount()-spectralforge::creativePageTotalParameterCount+creativePageCount && id->paramID.contains("creative") && id->paramID.startsWith("slot2_")==(creativePageCount>=spectralforge::creativePageParameterCount),"CREATIVE page parameter is not appended last");++creativePageCount;}
        else if(parameter->getVersionHint()==spectralforge::postSecondSlotParameterVersion){require(parameter->getParameterIndex()==throughV53-(spectralforge::postSecondSlotParameterCount()+spectralforge::creativePageTotalParameterCount+spectralforge::postExtraSlotParameterCount()+(spectralforge::synthOscCount*spectralforge::synthWavetableParametersPerOsc+spectralforge::synthFiltersParameterCount+spectralforge::synthSequencerParameterCount+(spectralforge::synthEffectsParameterCount+(spectralforge::synthTableImportParameterCount+spectralforge::postReverbControlsParameterCount+(spectralforge::postReverbShapeParameterCount+spectralforge::postReverbAfterShapeParameterCount)))))+secondSlotCount && (id->paramID.startsWith("slot2_") || (secondSlotCount<spectralforge::postSecondSlotOrderParameterCount && id->paramID==spectralforge::orderSlotID(spectralforge::OrderRegion::post,spectralforge::postModuleCount+secondSlotCount) && !parameter->isAutomatable())),"POST second-slot bank must be last, at version 35, order slots first");++secondSlotCount;}
        else if(parameter->getVersionHint()==spectralforge::metroCleanTT800ParameterVersion){require(parameter->getParameterIndex()==throughV53-(spectralforge::postSecondSlotParameterCount()+spectralforge::creativePageTotalParameterCount+spectralforge::postExtraSlotParameterCount()+(spectralforge::synthOscCount*spectralforge::synthWavetableParametersPerOsc+spectralforge::synthFiltersParameterCount+spectralforge::synthSequencerParameterCount+(spectralforge::synthEffectsParameterCount+(spectralforge::synthTableImportParameterCount+spectralforge::postReverbControlsParameterCount+(spectralforge::postReverbShapeParameterCount+spectralforge::postReverbAfterShapeParameterCount)))))-spectralforge::metroCleanTT800ParameterCount()+metroCleanCount && id->paramID.startsWith("nativeAmp_c") && id->paramID.contains("_m11_hw_") && parameter->isAutomatable(),"Metro Clean TT-800 bank must precede the POST second-slot bank, at version 34");++metroCleanCount;}
        else if(parameter->getVersionHint()==spectralforge::oversamplingAutoParameterVersion){require(parameter->getParameterIndex()==throughV53-(spectralforge::postSecondSlotParameterCount()+spectralforge::creativePageTotalParameterCount+spectralforge::postExtraSlotParameterCount()+(spectralforge::synthOscCount*spectralforge::synthWavetableParametersPerOsc+spectralforge::synthFiltersParameterCount+spectralforge::synthSequencerParameterCount+(spectralforge::synthEffectsParameterCount+(spectralforge::synthTableImportParameterCount+spectralforge::postReverbControlsParameterCount+(spectralforge::postReverbShapeParameterCount+spectralforge::postReverbAfterShapeParameterCount)))))-spectralforge::metroCleanTT800ParameterCount()-spectralforge::oversamplingAutoParameterCount+autoOversamplingCount && id->paramID=="oversamplingAuto" && parameter->isAutomatable(),"OVERSAMPLING Auto must precede the Metro Clean TT-800 bank, at version 33");++autoOversamplingCount;}
        else if(parameter->getVersionHint()==spectralforge::truePeakLimiterParameterVersion){require(parameter->getParameterIndex()==throughV53-(spectralforge::postSecondSlotParameterCount()+spectralforge::creativePageTotalParameterCount+spectralforge::postExtraSlotParameterCount()+(spectralforge::synthOscCount*spectralforge::synthWavetableParametersPerOsc+spectralforge::synthFiltersParameterCount+spectralforge::synthSequencerParameterCount+(spectralforge::synthEffectsParameterCount+(spectralforge::synthTableImportParameterCount+spectralforge::postReverbControlsParameterCount+(spectralforge::postReverbShapeParameterCount+spectralforge::postReverbAfterShapeParameterCount)))))-spectralforge::metroCleanTT800ParameterCount()-spectralforge::oversamplingAutoParameterCount-spectralforge::truePeakLimiterParameterCount+truePeakCount && id->paramID=="limiterMode" && parameter->isAutomatable(),"True-peak limiter bank must precede OVERSAMPLING Auto, at version 32");++truePeakCount;}
        else if(parameter->getVersionHint()==spectralforge::multibandSixBandParameterVersion){require(parameter->getParameterIndex()==throughV53-(spectralforge::postSecondSlotParameterCount()+spectralforge::creativePageTotalParameterCount+spectralforge::postExtraSlotParameterCount()+(spectralforge::synthOscCount*spectralforge::synthWavetableParametersPerOsc+spectralforge::synthFiltersParameterCount+spectralforge::synthSequencerParameterCount+(spectralforge::synthEffectsParameterCount+(spectralforge::synthTableImportParameterCount+spectralforge::postReverbControlsParameterCount+(spectralforge::postReverbShapeParameterCount+spectralforge::postReverbAfterShapeParameterCount)))))-spectralforge::metroCleanTT800ParameterCount()-spectralforge::oversamplingAutoParameterCount-spectralforge::truePeakLimiterParameterCount-spectralforge::multibandSixBandParameterCount+sixBandCount && id->paramID.startsWith("mb") && parameter->isAutomatable(),"Six-band multiband bank must precede the true-peak limiter bank, at version 31");++sixBandCount;}
        else if(parameter->getVersionHint()==spectralforge::filterModulationExtensionVersion){require(parameter->getParameterIndex()==throughV53-(spectralforge::postSecondSlotParameterCount()+spectralforge::creativePageTotalParameterCount+spectralforge::postExtraSlotParameterCount()+(spectralforge::synthOscCount*spectralforge::synthWavetableParametersPerOsc+spectralforge::synthFiltersParameterCount+spectralforge::synthSequencerParameterCount+(spectralforge::synthEffectsParameterCount+(spectralforge::synthTableImportParameterCount+spectralforge::postReverbControlsParameterCount+(spectralforge::postReverbShapeParameterCount+spectralforge::postReverbAfterShapeParameterCount)))))-spectralforge::metroCleanTT800ParameterCount()-spectralforge::oversamplingAutoParameterCount-spectralforge::truePeakLimiterParameterCount-spectralforge::multibandSixBandParameterCount-spectralforge::filterModulationExtensionParameterCount+modulationCount && id->paramID.startsWith("flt") && parameter->isAutomatable(),"1.9 modulation bank must follow the signal-order bank, at version 30");++modulationCount;}
        else if(parameter->getVersionHint()==spectralforge::signalOrderParameterVersion){require(parameter->getParameterIndex()==throughV53-(spectralforge::postSecondSlotParameterCount()+spectralforge::creativePageTotalParameterCount+spectralforge::postExtraSlotParameterCount()+(spectralforge::synthOscCount*spectralforge::synthWavetableParametersPerOsc+spectralforge::synthFiltersParameterCount+spectralforge::synthSequencerParameterCount+(spectralforge::synthEffectsParameterCount+(spectralforge::synthTableImportParameterCount+spectralforge::postReverbControlsParameterCount+(spectralforge::postReverbShapeParameterCount+spectralforge::postReverbAfterShapeParameterCount)))))-spectralforge::metroCleanTT800ParameterCount()-spectralforge::oversamplingAutoParameterCount-spectralforge::truePeakLimiterParameterCount-spectralforge::multibandSixBandParameterCount-spectralforge::filterModulationExtensionParameterCount-spectralforge::signalOrderParameterCount+orderCount && id->paramID.startsWith("order") && !parameter->isAutomatable(),"Signal-order bank must follow the sidechain bank, at version 29, and not automatable");++orderCount;}
        else if(parameter->getVersionHint()==spectralforge::sidechainParameterVersion){require(parameter->getParameterIndex()==throughV53-(spectralforge::postSecondSlotParameterCount()+spectralforge::creativePageTotalParameterCount+spectralforge::postExtraSlotParameterCount()+(spectralforge::synthOscCount*spectralforge::synthWavetableParametersPerOsc+spectralforge::synthFiltersParameterCount+spectralforge::synthSequencerParameterCount+(spectralforge::synthEffectsParameterCount+(spectralforge::synthTableImportParameterCount+spectralforge::postReverbControlsParameterCount+(spectralforge::postReverbShapeParameterCount+spectralforge::postReverbAfterShapeParameterCount)))))-spectralforge::metroCleanTT800ParameterCount()-spectralforge::oversamplingAutoParameterCount-spectralforge::truePeakLimiterParameterCount-spectralforge::multibandSixBandParameterCount-spectralforge::filterModulationExtensionParameterCount-spectralforge::signalOrderParameterCount-spectralforge::sidechainParameterCount+sidechainCount && parameter->isAutomatable(),"Sidechain / SYNTH output bank must follow SYNTH, at version 28");++sidechainCount;}
        else if(parameter->getVersionHint()==spectralforge::synthParameterVersion){require(parameter->getParameterIndex()==5026+multibandParameterCount+deEsserParameterCount+extraGateParameterCount+6+spectralforge::roomParameterCount+pedalExpansionParameterCount+spectralforge::multibandStereoParameterCount+spectralforge::saturationParameterCount+spectralforge::referenceAmpParameterCount()+spectralforge::filterModulationParameterCount+spectralforge::postExpansionParameterCount()+spectralforge::effectExtensionParameterCount+spectralforge::roomAdvancedParameterCount+spectralforge::roomSpaceParameterCount+spectralforge::creativeParameterCount+synthCount && id->paramID.startsWith("synth") && parameter->isAutomatable(),"SYNTH parameters must append after CREATIVE at version 27");++synthCount;}
        else if(parameter->getVersionHint()==spectralforge::creativeParameterVersion){require(parameter->getParameterIndex()==5026+multibandParameterCount+deEsserParameterCount+extraGateParameterCount+6+spectralforge::roomParameterCount+pedalExpansionParameterCount+spectralforge::multibandStereoParameterCount+spectralforge::saturationParameterCount+spectralforge::referenceAmpParameterCount()+spectralforge::filterModulationParameterCount+spectralforge::postExpansionParameterCount()+spectralforge::effectExtensionParameterCount+spectralforge::roomAdvancedParameterCount+spectralforge::roomSpaceParameterCount+creativeCount && id->paramID.startsWith("creative") && parameter->isAutomatable(),"CREATIVE parameters must append after the effect model extensions at version 26");++creativeCount;}
        else if(parameter->getVersionHint()==spectralforge::effectExtensionParameterVersion){require(parameter->getParameterIndex()==5026+multibandParameterCount+deEsserParameterCount+extraGateParameterCount+6+spectralforge::roomParameterCount+pedalExpansionParameterCount+spectralforge::multibandStereoParameterCount+spectralforge::saturationParameterCount+spectralforge::referenceAmpParameterCount()+spectralforge::filterModulationParameterCount+spectralforge::postExpansionParameterCount()+effectExtensionCount && id->paramID.endsWith("modelExt"),"Effect model extensions must append after the POST expansion at version 23");++effectExtensionCount;}
        else if(parameter->getVersionHint()==spectralforge::postExpansionParameterVersion){require(parameter->getParameterIndex()==5026+multibandParameterCount+deEsserParameterCount+extraGateParameterCount+6+spectralforge::roomParameterCount+pedalExpansionParameterCount+spectralforge::multibandStereoParameterCount+spectralforge::saturationParameterCount+spectralforge::referenceAmpParameterCount()+spectralforge::filterModulationParameterCount+postExpansionCount && id->paramID.startsWith("pn_"),"POST expansion must append after the filter bank at version 22");++postExpansionCount;}
        else if(parameter->getVersionHint()==spectralforge::filterModulationParameterVersion){require(parameter->getParameterIndex()==5026+multibandParameterCount+deEsserParameterCount+extraGateParameterCount+6+spectralforge::roomParameterCount+pedalExpansionParameterCount+spectralforge::multibandStereoParameterCount+spectralforge::saturationParameterCount+spectralforge::referenceAmpParameterCount()+fltCount && id->paramID.startsWith("flt") && parameter->isAutomatable(),"Filter modulation must append after the reference heads at version 21");++fltCount;}
        else if(parameter->getVersionHint()==spectralforge::referenceAmpParameterVersion){require(parameter->getParameterIndex()==5026+multibandParameterCount+deEsserParameterCount+extraGateParameterCount+6+spectralforge::roomParameterCount+pedalExpansionParameterCount+spectralforge::multibandStereoParameterCount+spectralforge::saturationParameterCount+referenceAmpCount && id->paramID.startsWith("nativeAmp_"),"Reference heads must append after the saturation bank at version 20");++referenceAmpCount;}
        else if(parameter->getVersionHint()==spectralforge::saturationParameterVersion){require(parameter->getParameterIndex()==5026+multibandParameterCount+deEsserParameterCount+extraGateParameterCount+6+spectralforge::roomParameterCount+pedalExpansionParameterCount+spectralforge::multibandStereoParameterCount+saturationCount && parameter->isAutomatable(),"Saturation parameters must append after the multiband stereo bank at version 19");++saturationCount;}
        else if(parameter->getVersionHint()==spectralforge::multibandStereoParameterVersion){require(parameter->getParameterIndex()==5026+multibandParameterCount+deEsserParameterCount+extraGateParameterCount+6+spectralforge::roomParameterCount+pedalExpansionParameterCount+stereoCount && parameter->isAutomatable(),"Multiband stereo parameters must append after Gate 2 / Expander at version 18");++stereoCount;}
        else if(parameter->getVersionHint()==spectralforge::roomSpaceParameterVersion){require(parameter->getParameterIndex()==5026+multibandParameterCount+deEsserParameterCount+extraGateParameterCount+6+spectralforge::roomParameterCount+pedalExpansionParameterCount+spectralforge::multibandStereoParameterCount+spectralforge::saturationParameterCount+spectralforge::referenceAmpParameterCount()+spectralforge::filterModulationParameterCount+spectralforge::postExpansionParameterCount()+spectralforge::effectExtensionParameterCount+spectralforge::roomAdvancedParameterCount+roomSpaceCount && id->paramID.startsWith("room") && parameter->isAutomatable(),"Room spatial parameters must append after Room Advanced at version 25");++roomSpaceCount;}
        else if(parameter->getVersionHint()==spectralforge::roomAdvancedParameterVersion){require(parameter->getParameterIndex()==5026+multibandParameterCount+deEsserParameterCount+extraGateParameterCount+6+spectralforge::roomParameterCount+pedalExpansionParameterCount+spectralforge::multibandStereoParameterCount+spectralforge::saturationParameterCount+spectralforge::referenceAmpParameterCount()+spectralforge::filterModulationParameterCount+spectralforge::postExpansionParameterCount()+spectralforge::effectExtensionParameterCount+roomAdvancedCount && id->paramID.startsWith("room") && parameter->isAutomatable(),"Room Advanced parameters must append after the effect model extensions at version 24");++roomAdvancedCount;}
        else if(parameter->getVersionHint()==spectralforge::roomParameterVersion && id->paramID.startsWith("room")){require(parameter->getParameterIndex()==5026+multibandParameterCount+deEsserParameterCount+extraGateParameterCount+6+roomCount && parameter->isAutomatable(),"Room Core parameters must append after the cut bypass at version 15");++roomCount;}
        else if(parameter->getVersionHint()==15 && id->paramID.contains("cutsOff")){require(id->paramID=="cab"+juce::String(cutBypassCount%2?"B":"A")+"cutsOff"+juce::String(cutBypassCount/2+1) && parameter->getParameterIndex()==5026+multibandParameterCount+deEsserParameterCount+extraGateParameterCount+cutBypassCount,"Cab cut bypass append-only order");++cutBypassCount;}
        else if(parameter->getVersionHint()==16 || parameter->getVersionHint()==17){require(parameter->getParameterIndex()==5026+55+extraGateParameterCount+6+spectralforge::roomParameterCount+pedalExpansionCount && id->paramID.startsWith("board") && id->paramID.contains("_m"),"PRE Expansion A banks must append after Gate 2 / Expander at version 16");++pedalExpansionCount;}
        else if(parameter->getVersionHint()==extraGateParameterVersion){require(parameter->getParameterIndex()==5026+multibandParameterCount+deEsserParameterCount+extraGateCount && parameter->isAutomatable(),"Gate 2 / Expander must append after the independent dynamics at version 14");++extraGateCount;}
        else if(parameter->getVersionHint()==13){require(independentDynamicsCount<independentDynamicsIDs.size() && id->paramID==independentDynamicsIDs[independentDynamicsCount] && parameter->getParameterIndex()==5026+independentDynamicsCount && parameter->isAutomatable(),"Independent dynamics must append at 5026 with stable IDs and version 13");++independentDynamicsCount;}
        else if(parameter->getVersionHint()==12){require(parameter->getParameterIndex()==4986+dynamicsCount,"Common dynamics must append after tuner parameters");++dynamicsCount;}
        else if(tunerIndex>=0){require(tunerIndex==tunerCount && parameter->getParameterIndex()==4845+graphicalEQParameterCount+tunerIndex && parameter->getVersionHint()==11,"Precision tuner must append after every released host parameter");++tunerCount;}
        else if(id->paramID.startsWith("toneEQ_") || id->paramID.startsWith("finalEQ_")){require(parameter->getParameterIndex()==4845+eqCount && parameter->getVersionHint()==10,"Graphical EQ append-only ordinal");++eqCount;}
        else if(id->paramID.startsWith("lcab")){require(parameter->getParameterIndex()==4836+layoutCabCount && parameter->getVersionHint()==9,"Layout CAB append-only ordinal");++layoutCabCount;}
        else if(id->paramID.startsWith("xcab")){require(parameter->getParameterIndex()==4824+expandedCabCount && parameter->getVersionHint()==8,"Expanded CAB append-only ordinal");++expandedCabCount;}
        else if(id->paramID.startsWith("ocab")){require(parameter->getParameterIndex()==4785+originalCabCount && parameter->getVersionHint()==7,"Original CAB append-only ordinal");++originalCabCount;}
        else if(isCab){require(parameter->getParameterIndex()==4323+6*(2+5*14)+cabCount && parameter->getVersionHint()==6,"CAB controls must append after Niflheimr");++cabCount;}
        else if(isNiflheimr){require(parameter->getParameterIndex()==4323+niflheimrCount && parameter->getVersionHint()==5,"Niflheimr must append after all released channel parameters");++niflheimrCount;}
        else if(isNew){require(parameter->getParameterIndex()==3686+appended,"E670FE appended ordinal moved");sawAppended=true;++appended;}
        else if(id->paramID=="gateRangeDb")require(appended==204 && parameter->getParameterIndex()==3890,"Gate Range must follow the complete E670FE bank");
        else if(id->paramID.startsWith("originalAmp_") && id->paramID.contains("_ch")){require(parameter->getParameterIndex()==3981+channelCount && parameter->getVersionHint()==4,"Original channel bank moved released ordinals");++channelCount;}
        else if(id->paramID.startsWith("originalAmp_") || (id->paramID.startsWith("nativeAmp_") && id->paramID.contains("_m24_"))){require(parameter->getParameterIndex()==3891+originalCount && parameter->getVersionHint()==3,"Original parameter moved ahead of released parameters");++originalCount;}
        else require(!sawAppended,"E670FE inserted ahead of a released host parameter");
    }
    require(eqCount==graphicalEQParameterCount,"Graphical EQ bank incomplete");
    require(tunerCount==19,"Precision tuner parameter bank incomplete");
    require(dynamicsCount==commonDynamicsParameterCount,"Common dynamics parameter bank incomplete");
    require(independentDynamicsCount==multibandParameterCount+deEsserParameterCount && independentDynamicsCount==55,"Independent dynamics parameter bank incomplete");
    require(extraGateCount==extraGateParameterCount,"Gate 2 / Expander parameter bank incomplete");
    require(pedalExpansionCount==pedalExpansionParameterCount,"PRE Expansion A parameter bank incomplete");
    require(stereoCount==spectralforge::multibandStereoParameterCount,"Multiband stereo parameter bank incomplete");
    require(saturationCount==spectralforge::saturationParameterCount,"Saturation parameter bank incomplete");
    require(referenceAmpCount==spectralforge::referenceAmpParameterCount() && referenceAmpCount==318,"Reference head parameter bank incomplete");
    require(expansionAmpCount==spectralforge::expansionAmpParameterCount() && expansionAmpCount==444,"Appended six-head parameter bank incomplete");
    require(extraPedalCount==extraPedalParameterCount && extraPedalParameterVersion==55,"Extra PRE parameter bank incomplete");
    require(preDI==analogPedalParameterCount && routingDI==analogRoutingParameterCount,"Missing analog controls");
    require(chainCount==postChainParameterCount,"Missing POST chain or pinned rack masks");
    require(cab810==cabEightTenParameterCount && mixFaders==mixerParameterCount,"Missing cabinet or mixer extension");
    require(routingCount==postParallelParameterCount && throughV53+expansionAmpCount+extraPedalCount==throughV55,
            "POST parallel routing must append three parameters directly after the version 55 bank");
    require(fltCount==spectralforge::filterModulationParameterCount && fltCount==25,"Filter modulation parameter bank incomplete");
    require(postExpansionCount==spectralforge::postExpansionParameterCount(),"POST expansion parameter bank incomplete");
    require(effectExtensionCount==spectralforge::effectExtensionParameterCount,"Effect model extension bank incomplete");
    require(creativeCount==spectralforge::creativeParameterCount,"CREATIVE parameter bank incomplete");
    require(synthCount==spectralforge::synthParameterCount,"SYNTH parameter bank incomplete");
    require(sidechainCount==spectralforge::sidechainParameterCount,"Sidechain parameter bank incomplete");
    require(orderCount==spectralforge::signalOrderParameterCount,"Signal-order parameter bank incomplete");
    require(modulationCount==spectralforge::filterModulationExtensionParameterCount,"1.9 modulation parameter bank incomplete");
    require(sixBandCount==spectralforge::multibandSixBandParameterCount,"Six-band multiband parameter bank incomplete");
    require(truePeakCount==spectralforge::truePeakLimiterParameterCount,"True-peak limiter parameter bank incomplete");
    require(autoOversamplingCount==spectralforge::oversamplingAutoParameterCount,"OVERSAMPLING Auto bank incomplete");
    require(creativePageCount==spectralforge::creativePageTotalParameterCount,"CREATIVE page parameter count changed");
    require(extraSlotCount==spectralforge::postExtraSlotParameterCount(),"POST slot 3 / 4 bank incomplete");
    require(wavetableCount==spectralforge::synthOscCount*spectralforge::synthWavetableParametersPerOsc,"SYNTH wavetable bank incomplete");
    require(synthFiltersCount==spectralforge::synthFiltersParameterCount,"SYNTH filter 2 / distortion bank incomplete");
    require(synthSequencerCount==spectralforge::synthSequencerParameterCount,"SYNTH sequencer bank incomplete");
    require(synthEffectsCount==spectralforge::synthEffectsParameterCount,"SYNTH effect bank incomplete");
    require(reverbKeyAutoCount==spectralforge::postReverbKeyAutoParameterCount && spectralforge::postReverbKeyAutoParameterCount==4,"POST reverb key auto bank incomplete");
    require(reverbKeyMidiCount==spectralforge::postReverbKeyMidiParameterCount && spectralforge::postReverbKeyMidiParameterCount==4,"POST reverb key from MIDI bank incomplete");
    require(reverbDrawCount==spectralforge::postReverbDrawParameterCount && spectralforge::postReverbDrawParameterCount==68,"POST reverb drawn shape bank incomplete");
    require(synthFxOrderCount==spectralforge::synthFxOrderParameterCount,"SYNTH effect order missing");
    require(reverbKeyCount==spectralforge::postReverbKeyParameterCount && spectralforge::postReverbKeyParameterCount==20,"POST reverb key bank incomplete");
    require(reverbShimmerCount==spectralforge::postReverbShimmerParameterCount && spectralforge::postReverbShimmerParameterCount==8,"POST reverb shimmer bank incomplete");
    require(reverbCharacterCount==spectralforge::postReverbCharacterParameterCount && spectralforge::postReverbCharacterParameterCount==12,"POST reverb character bank incomplete");
    require(reverbShapeMoreCount==spectralforge::postReverbShapeMoreParameterCount && spectralforge::postReverbShapeMoreParameterCount==16,"More of the POST reverb shape: bank incomplete");
    require(reverbDecayCount==spectralforge::postReverbDecayParameterCount && spectralforge::postReverbDecayParameterCount==4,"POST reverb decay bank incomplete");
    require(reverbShapeCount==spectralforge::postReverbShapeParameterCount && spectralforge::postReverbShapeParameterCount==12,"POST reverb shape bank incomplete");
    require(reverbControlsCount==spectralforge::postReverbControlsParameterCount && spectralforge::postReverbControlsParameterCount==20,"POST reverb controls bank incomplete");
    require(synthTableImportCount==spectralforge::synthTableImportParameterCount,"SYNTH imported-table switches incomplete");
    require(secondSlotCount==spectralforge::postSecondSlotParameterCount(),"POST second-slot bank incomplete");
    require(metroCleanCount==spectralforge::metroCleanTT800ParameterCount() && metroCleanCount==6*8,"Metro Clean TT-800 bank incomplete");
    require(roomCount==spectralforge::roomParameterCount,"Room parameter bank incomplete");
    require(roomAdvancedCount==spectralforge::roomAdvancedParameterCount,"Room Advanced parameter bank incomplete");
    require(roomSpaceCount==spectralforge::roomSpaceParameterCount,"Room spatial parameter bank incomplete");
    require(throughV53==5026+independentDynamicsCount+extraGateCount+cutBypassCount+pedalExpansionCount+stereoCount+saturationCount+referenceAmpCount+fltCount+postExpansionCount+effectExtensionCount+creativeCount+synthCount+sidechainCount+orderCount+modulationCount+sixBandCount+truePeakCount+autoOversamplingCount+metroCleanCount+secondSlotCount+creativePageCount+extraSlotCount+wavetableCount+synthFiltersCount+synthSequencerCount+synthEffectsCount+synthTableImportCount+reverbControlsCount+reverbShapeCount+reverbDecayCount+reverbShapeMoreCount+reverbCharacterCount+reverbShimmerCount+reverbKeyCount+synthFxOrderCount+reverbDrawCount+reverbKeyMidiCount+reverbKeyAutoCount+roomCount+roomAdvancedCount+roomSpaceCount && cutBypassCount==6,"Independent dynamics changed the released parameter prefix");
    require(channelCount==342,"Original channel bank incomplete");
    require(niflheimrCount==6*(2+5*14),"Niflheimr six-context five-channel bank incomplete");
    require(originalCabCount==spectralforge::originalCabParameterCount,"Original CAB bank incomplete");
    require(expandedCabCount==spectralforge::cabExpansionParameterCount,"Expanded CAB bank incomplete");
    require(layoutCabCount==spectralforge::cabLayoutParameterCount,"Layout CAB bank incomplete");
    require(cabCount==3*10,"CAB three-lane Mic A/B parameter bank incomplete");
    require(originalCount==90,"Original six-context bank incomplete");
    require(appended==6*(32+2),"E670FE six-context parameter bank incomplete");
    std::set<std::string> hostIDs;
    for(auto* parameter:p.getParameters()) {
        const auto* identified=dynamic_cast<juce::AudioProcessorParameterWithID*>(parameter);
        require(identified!=nullptr,"Host parameter has no stable ID");
        if(!hostIDs.insert(identified->paramID.toStdString()).second)
            throw std::runtime_error("Duplicate actual APVTS parameter ID: "+identified->paramID.toStdString());
    }
    checked.add("Every actual host parameter ID is unique across released, pedal, native amp and POST parameters");
    for(int mode=0;mode<3;++mode) {
        set(p,"mode",float(mode));
        for(int lane=0;lane<mode+1;++lane) {
            const int context=ampNativeContext(mode,lane),model=context+15;
            p.setAmpModel(lane,model);
            const auto& panel=ampNativePanel(model);const int channel=(int)panel.channels.size()-1;
            p.setAmpChannel(lane,channel);
            p.setAmpNativeRoute(lane,(int)panel.routes.size()-1);
            const auto& knob=panel.controls[0];
            set(p,ampNativeControlID(context,model,0),knob.minimum+(knob.maximum-knob.minimum)*(.1f+.13f*context));
            set(p,ampNativeInputTrimID(context),float(context-3));
            set(p,ampNativeOutputLevelID(context),float(3-context));
        }
    }
    for(int mode=0;mode<3;++mode) {
        set(p,"mode",float(mode));
        for(int lane=0;lane<mode+1;++lane) {
            const int context=ampNativeContext(mode,lane),model=context+15;
            require(p.selectedAmpModel(lane)==model,"Mode switch lost one of six independent amp choices");
            require(p.selectedAmpChannel(lane)==(int)ampNativePanel(model).channels.size()-1,"Mode switch lost channel bank");
            require(p.selectedAmpNativeRoute(lane)==(int)ampNativePanel(model).routes.size()-1,"Mode switch lost input route");
            p.setAmpModel(lane,0);p.setAmpModel(lane,model);
            require(p.selectedAmpChannel(lane)==(int)ampNativePanel(model).channels.size()-1,"Model change reset an inactive native bank");
        }
    }
    checked.add("Six Classic/Dual/Matrix amp contexts preserve model, channel, input route and controls independently");
    for(int section=0;section<3;++section) {
        p.activateNativePost(section);
        for(int model=0;model<3;++model) {
            set(p,postNativeModelID(section),float(model));
            set(p,postNativeBypassID(section,model),float((section+model)%2));
            set(p,postNativeTrimID(section,model),float(section*3+model-4));
            set(p,postNativeLevelID(section,model),float(4-section*3-model));
            for(int c=0;c<postNativeModel(section,model).controlCount;++c) {
                const auto& control=postNativeModel(section,model).controls[c];
                if(control.connected)set(p,postNativeControlID(section,model,c),control.maximum);
                else require(!p.parameters().getParameter(postNativeControlID(section,model,c))->isAutomatable(),"Unavailable hardware-only POST function is host-automatable");
            }
        }
    }
    const auto softwareTrim=postNativeTrimID(1,2),hardwareTrim=postNativeControlID(1,2,3);
    require(softwareTrim!=hardwareTrim,"ISA panel TRIM collides with software input trim");
    require(p.parameters().getRawParameterValue(softwareTrim)!=p.parameters().getRawParameterValue(hardwareTrim),"ISA and software trims share one APVTS storage cell");
    set(p,softwareTrim,-7.f);set(p,hardwareTrim,12.2f);
    PostNativeParameterCache postCache;postCache.bind(p.parameters());
    const auto isa=postCache.read().sections[1].banks[2];
    require(std::abs(isa.trimDb+7.f)<1.e-4f && std::abs(isa.values[3]-12.2f)<1.e-4f,"ISA and software trims are not independent through the actual DSP parameter cache");
    checked.add("ISA hardware TRIM 12.2 and software input trim -7 retain independent APVTS values and DSP cache entries");
    juce::MemoryBlock bytes;p.getStateInformation(bytes);recalled.setStateInformation(bytes.getData(),int(bytes.getSize()));
    for(auto child:p.parameters().copyState()) {
        const auto id=child.getProperty("id").toString();
        if(id.startsWith("nativeAmp_") || id.startsWith("pn_"))
            require(std::abs(get(p,id)-get(recalled,id))<1.e-4f,"Binary project recall changed an active or inactive native amp/POST bank");
    }
    PostNativeParameterCache recalledPost;recalledPost.bind(recalled.parameters());
    const auto recalledISA=recalledPost.read().sections[1].banks[2];
    require(std::abs(recalledISA.trimDb+7.f)<1.e-4f && std::abs(recalledISA.values[3]-12.2f)<1.e-4f,"Binary recall merged the separate ISA and software trims");
    checked.add("Binary project recall preserves every native amp and POST bank, including inactive models");
    set(p,"mode",0);p.copyComparison();p.selectComparison(1);
    p.setAmpModel(0,22);set(p,postNativeModelID(2),0);set(p,postNativeControlID(2,0,0),7.f);
    const auto bPostID=postNativeControlID(2,0,0);
    const auto* bPostParameter=p.parameters().getParameter(bPostID);
    const float expectedBPost=bPostParameter->convertFrom0to1(bPostParameter->convertTo0to1(7.f));
    const float storedBPost=get(p,bPostID);
    // Decimal interval snapping may use fused multiply-add on ARM. Test the
    // parameter's canonical value, then require exact preservation on recall.
    require(storedBPost==expectedBPost,"Native B did not accept its canonical parameter value");
    std::cout<<"Native B canonical POST value="<<juce::String(storedBPost,9)<<" (requested 7)\n";
    p.selectComparison(0);require(p.selectedAmpModel(0)==15 && get(p,postNativeModelID(2))==2,"A/B native A was overwritten by B");
    p.selectComparison(1);require(p.selectedAmpModel(0)==22 && get(p,bPostID)==storedBPost,"A/B failed to restore native B controls exactly");
    checked.add("A/B retains distinct native amp and POST selections and parameter values");
    p.setPedalModel(0,26);set(p,pedalControlID(0,26,0),.237f);p.setPedalModel(0,27);p.setPedalModel(0,26);
    require(std::abs(get(p,pedalControlID(0,26,0))-.237f)<1.e-4f,"Immediate pedal selection discarded the remembered model bank");
    checked.add("Immediate pedal loading retains its model bank without an approval dialog");
    auto older=p.parameters().copyState();
    for(int i=older.getNumChildren()-1;i>=0;--i)if(older.getChild(i).getProperty("id").toString().startsWith("nativeAmp_"))older.removeChild(i,nullptr);
    const auto oldValue=[&](const juce::String& id,float value){older.getChildWithProperty("id",id).setProperty("value",value,nullptr);};
    oldValue("mode",2);oldValue(ampExtensionID(0),5);oldValue(ampChannelID(0,19),2);
    oldValue(ampExtensionID(1),7);oldValue(ampChannelID(1,21),0);
    const auto xml=older.createXml();juce::AudioProcessor::copyXmlToBinary(*xml,bytes);recalled.setStateInformation(bytes.getData(),int(bytes.getSize()));
    require(recalled.selectedAmpModel(0)==19 && recalled.selectedAmpChannel(0)==0 && recalled.selectedAmpNativeRoute(0)==2,"Old Model T input route was incorrectly treated as a native channel");
    require(recalled.selectedAmpModel(1)==21 && recalled.selectedAmpChannel(1)==1,"Old SLO overdrive circuit migrated to Normal");
    require(get(recalled,bPostID)==storedBPost,"Amp-only migration changed an existing POST bank");
    recalled.activateNativeAmp(0);recalled.activateNativeAmp(1);
    require(recalled.selectedAmpChannel(0)==0 && recalled.selectedAmpNativeRoute(0)==2 && recalled.selectedAmpChannel(1)==1,"First native edit lost the old circuit/input meaning");
    recalled.setAmpNativeRoute(0,1);recalled.setAmpChannel(0,0);
    require(get(recalled,ampChannelID(0,19))==1.f,"Single-channel selection overwrote the Model T compatibility input route");
    checked.add("Old Model T input routes and SLO overdrive project to the correct native channel/input without changing POST banks");
    // Exercise every E670FE channel in all six contexts through binary recall.
    for(int channel=0;channel<5;++channel) {
        for(int mode=0;mode<3;++mode) {
            set(p,"mode",float(mode));
            for(int lane=0;lane<=mode;++lane) {
                const int context=ampNativeContext(mode,lane);
                p.setAmpModel(lane,23);p.setAmpChannel(lane,channel);
                for(int control=0;control<32;++control) {
                    const auto& k=ampNativePanel(23).controls[(size_t)control];
                    set(p,ampNativeControlID(context,23,control),k.kind==AmpNativeControlKind::knob ? .12f+.1f*context : float((channel+context)%2));
                }
            }
        }
        p.getStateInformation(bytes);recalled.setStateInformation(bytes.getData(),int(bytes.getSize()));
        for(int mode=0;mode<3;++mode) {
            set(recalled,"mode",float(mode));
            for(int lane=0;lane<=mode;++lane) {
                const int context=ampNativeContext(mode,lane);
                require(recalled.selectedAmpModel(lane)==23 && recalled.selectedAmpChannel(lane)==channel,"E670FE binary recall lost model/channel");
                for(int control=0;control<32;++control) {
                    const auto id=ampNativeControlID(context,23,control);
                    require(std::abs(get(p,id)-get(recalled,id))<1.e-5f,"E670FE recall lost a control bank");
                }
                recalled.setAmpModel(lane,16);recalled.setAmpModel(lane,23);
                require(recalled.selectedAmpChannel(lane)==channel,"Ironball return overwrote E670FE bank");
                set(recalled,ampNativeEnabledID(context),0);
                require(recalled.selectedAmpModel(lane)==23,"Native-only model fell through to legacy engine");
            }
        }
    }
    set(p,"mode",0);p.setAmpModel(0,16);p.setAmpChannel(0,1);
    set(p,ampNativeControlID(0,16,0),.219f);
    p.getStateInformation(bytes);recalled.setStateInformation(bytes.getData(),int(bytes.getSize()));
    require(recalled.selectedAmpModel(0)==16 && recalled.selectedAmpChannel(0)==1,"Retired Ironball session changed model/channel");
    require(std::abs(get(recalled,ampNativeControlID(0,16,0))-.219f)<1.e-5f,"Ironball bank changed on recall");
    p.selectComparison(0);p.setAmpModel(0,16);p.copyComparison();
    p.selectComparison(1);p.setAmpModel(0,23);p.setAmpChannel(0,4);
    p.selectComparison(0);require(p.selectedAmpModel(0)==16,"A/B lost legacy Ironball");
    p.selectComparison(1);require(p.selectedAmpModel(0)==23 && p.selectedAmpChannel(0)==4,"A/B lost E670FE Tube Driver");
    checked.add("E670FE append-only host ordering, 6 contexts x 5 channels binary recall, control banks, Ironball return/recall and A/B");
    // Every Niflheimr channel owns fourteen memories in all routing contexts.
    // Use distinct values to expose accidentally shared or aliased storage.
    AmpNativeParameterCache niflheimrCache;niflheimrCache.bind(p.parameters());
    for(int mode=0;mode<3;++mode) {
        set(p,"mode",float(mode));
        for(int lane=0;lane<=mode;++lane) {
            const int context=ampNativeContext(mode,lane);p.setAmpModel(lane,niflheimrAmpModel);
            for(int channel=0;channel<niflheimr::channelCount;++channel) {
                p.setAmpChannel(lane,channel);
                for(size_t control=0;control<niflheimr::controlCount;++control) {
                    const auto& k=niflheimr::controls[control];
                    const float fraction=.1f+.09f*context+.05f*channel+.003f*float(control);
                    set(p,ampNativeControlID(context,niflheimrAmpModel,int(control),channel),k.minimum+(k.maximum-k.minimum)*fraction);
                }
            }
            for(int channel=0;channel<niflheimr::channelCount;++channel) {
                p.setAmpChannel(lane,channel);const auto current=niflheimrCache.read(context);
                require(current.model==niflheimrAmpModel && current.channel==channel,"Niflheimr selection did not reach DSP cache");
                for(size_t control=0;control<niflheimr::controlCount;++control)
                    require(std::abs(current.values[control]-get(p,ampNativeControlID(context,niflheimrAmpModel,int(control),channel)))<1.e-4f,"Niflheimr DSP cache reads another channel's memory");
            }
            p.setAmpModel(lane,firstOriginalAmpModel);p.setAmpModel(lane,niflheimrAmpModel);
            require(p.selectedAmpChannel(lane)==4,"Niflheimr inactive model lost its selected channel");
        }
    }
    p.getStateInformation(bytes);recalled.setStateInformation(bytes.getData(),int(bytes.getSize()));
    for(int context=0;context<ampNativeContextCount;++context)for(int channel=0;channel<niflheimr::channelCount;++channel)
        for(size_t control=0;control<niflheimr::controlCount;++control) {
            const auto id=ampNativeControlID(context,niflheimrAmpModel,int(control),channel);
            require(std::abs(get(p,id)-get(recalled,id))<1.e-4f,"Niflheimr binary project recall changed a channel memory");
        }
    set(p,"mode",0);p.selectComparison(0);p.setAmpModel(0,niflheimrAmpModel);p.setAmpChannel(0,2);
    const auto blendID=ampNativeControlID(0,niflheimrAmpModel,int(niflheimr::Control::blend),2);
    set(p,blendID,.31f);p.copyComparison();p.selectComparison(1);set(p,blendID,.87f);p.setAmpChannel(0,4);
    p.selectComparison(0);require(p.selectedAmpModel(0)==niflheimrAmpModel && p.selectedAmpChannel(0)==2 && std::abs(get(p,blendID)-.31f)<1.e-4f,"Niflheimr A/B lost channel A or its blend");
    p.selectComparison(1);require(p.selectedAmpChannel(0)==4 && std::abs(get(p,blendID)-.87f)<1.e-4f,"Niflheimr A/B lost inactive channel B memory");
    auto preNiflheimr=p.parameters().copyState();
    for(int i=preNiflheimr.getNumChildren()-1;i>=0;--i) {
        const auto id=preNiflheimr.getChild(i).getProperty("id").toString();
        if((id.startsWith("originalAmp_") && id.contains("_niflheimr_ch"))
            || (id.startsWith("nativeAmp_") && id.contains("_m25_")))preNiflheimr.removeChild(i,nullptr);
    }
    const auto preNiflheimrXml=preNiflheimr.createXml();juce::AudioProcessor::copyXmlToBinary(*preNiflheimrXml,bytes);
    recalled.setStateInformation(bytes.getData(),int(bytes.getSize()));
    for(int context=0;context<ampNativeContextCount;++context)for(int channel=0;channel<niflheimr::channelCount;++channel)
        for(size_t control=0;control<niflheimr::controlCount;++control)
            require(std::abs(get(recalled,ampNativeControlID(context,niflheimrAmpModel,int(control),channel))-niflheimr::controls[control].initial)<.0011f,"Pre-Niflheimr state inherited stale channel values");
    checked.add("Niflheimr appended 432 parameters preserve all prior host ordinals; 6 contexts x 5 channels x 14 independent controls survive DSP-cache selection, binary/A-B recall and missing-bank migration");
    juce::DynamicObject::Ptr report=new juce::DynamicObject();report->setProperty("checks",checked);report->setProperty("ampContexts",6);report->setProperty("ampModels",ampModelCount);report->setProperty("postModels",9);
    require(directory.getChildFile("Native-State-Verification.json").replaceWithText(juce::JSON::toString(juce::var(report.get()),true)),"Could not write native state evidence");
    std::cout<<"PASS: six native amp contexts, all native banks, POST nine models, binary/A-B recall and immediate pedal bank recall\n";
}
} // namespace nativeStateTests
