#pragma once
#include "PostInsert.h"
#include "GlobalDSP.h"
#include "StudioModules.h"
#include "PostNativeDSP.h"
#include "SignalOrder.h"

namespace spectralforge {
struct FXState {
    double tempo{120};   // host / internal tempo for tempo-synced POST processors
    int keyNotes{0};   // the pitch classes last played on the MIDI input, for the reverb's key (docs/POST_REVERB_KEY_MIDI.md)
    double ppq{std::numeric_limits<double>::quiet_NaN()};   // the host's quarter-note position at the block's first frame while it plays (the reverb's tempo shape)
    PostNativeState postNative=defaultPostNativeState(false);
    bool envelopeFirst{true};
    bool boostAfterDrive{false};
    std::array<int,11> models{}; // drive, delay, reverb, comp, filter, fuzz, boost, bus, preamp, EQ, modulation
    bool driveOn{},delayOn{},reverbOn{},preCompOn{},filterOn{},boostOn{},fuzzOn{},busCompOn{},preampOn{},eqOn{},chorusOn{},delaySync{};
    float preComp{.35f},preAttack{15},preLevel{},filterSense{.4f},filterQ{1.2f},filterMix{1},boostGain{6},boostBass{},boostTreble{},fuzzDrive{18},fuzzTone{.45f},fuzzLevel{-12};
    float busThreshold{-18},busRatio{4},busAttack{30},busRelease{100},busMakeup{},preampDrive{6},preampColour{.65f},preampLevel{-6};
    float eqLow{},eqMidHz{1000},eqMid{},eqQ{.707f},eqHigh{},chorusRate{.7f},chorusDepth{.3f},chorusMix{.25f};
    float drive{.3f},tone{4000},driveLevel{},delayMs{250},feedback{.25f},delayMix{.2f},room{.35f},damping{.55f},reverbMix{.15f};
    ReverbControls reverbControls;   // pre-delay, low cut, tone, width, freeze (docs/POST_REVERB_CONTROLS.md)
};
// Original 4x-oversampled voicings, informed by the named references rather
// than circuit or capture replicas. Control filters are smoothed on a fixed
// sample clock so model changes do not jump at host-block boundaries.
class DriveModule {
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;
    juce::dsp::DelayLine<float,juce::dsp::DelayLineInterpolationTypes::None> alignment{64};
    using Filter=juce::dsp::IIR::Filter<float>;
    using C=juce::dsp::IIR::ArrayCoefficients<float>;
    std::array<Filter,2> highPass,lowPass,contour;
    std::array<float,2> bassMemory{},dcMemory{};
    ModelMorph<5> voices;
    juce::AudioBuffer<float> dry;
    juce::SmoothedValue<float> amount,mix,level,contourDb;
    juce::SmoothedValue<float,juce::ValueSmoothingTypes::Multiplicative> inputCutoff,toneCutoff,contourHz;
    double rate{48000};int controlClock{};
public:
    void prepare(const juce::dsp::ProcessSpec& spec) {
        rate=spec.sampleRate;
        oversampling=std::make_unique<juce::dsp::Oversampling<float>>(spec.numChannels,2,juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR,true,true);oversampling->initProcessing(spec.maximumBlockSize);
        alignment.prepare(spec);alignment.setDelay(float(latency()));
        dry.setSize((int)spec.numChannels,(int)spec.maximumBlockSize);
        auto mono=spec;mono.numChannels=1;
        for(size_t c=0;c<2;++c) {
            *highPass[c].coefficients=C::makeHighPass(rate,180);
            *lowPass[c].coefficients=C::makeLowPass(rate,juce::jmin(4000.0,rate*.45));
            *contour[c].coefficients=C::makePeakFilter(rate,1800,.65f,1.f);
            highPass[c].prepare(mono);lowPass[c].prepare(mono);contour[c].prepare(mono);
        }
        voices.prepare(rate*4);bassMemory={};dcMemory={};controlClock=0;
        amount.reset(rate*4,.02);amount.setCurrentAndTargetValue(.3f);
        mix.reset(rate,.015);mix.setCurrentAndTargetValue(0);level.reset(rate,.020);level.setCurrentAndTargetValue(1);
        inputCutoff.reset(rate,.035);inputCutoff.setCurrentAndTargetValue(180);
        toneCutoff.reset(rate,.02);toneCutoff.setCurrentAndTargetValue(juce::jmin(4000.0,rate*.45));
        contourHz.reset(rate,.035);contourHz.setCurrentAndTargetValue(1800);
        contourDb.reset(rate,.035);contourDb.setCurrentAndTargetValue(0);
    }
    void reset() {
        if(oversampling)oversampling->reset();alignment.reset();
        for(size_t c=0;c<2;++c){highPass[c].reset();lowPass[c].reset();contour[c].reset();}
        bassMemory={};dcMemory={};controlClock=0;mix.setCurrentAndTargetValue(0);
    }
    int latency() const {return juce::roundToInt(oversampling ? oversampling->getLatencyInSamples() : 0.f);}
    const juce::AudioBuffer<float>& cleanOutput() const {return dry;}
    void process(juce::AudioBuffer<float>& buffer,const FXState& state) {
        dry.makeCopyOf(buffer,true);juce::dsp::AudioBlock<float> dryBlock(dry);juce::dsp::ProcessContextReplacing<float> dryContext(dryBlock);alignment.process(dryContext);
        const int model=juce::jlimit(0,4,state.models[0]);voices.select(model);
        inputCutoff.setTargetValue(model==3 ? 18.f : model==4 ? 28.f : model==0 ? 180.f : model==1 ? 55.f : 90.f);
        contourHz.setTargetValue(model==3 ? 700.f : 1800.f);contourDb.setTargetValue(model==3 ? -4.5f : model==4 ? 2.f : 0.f);
        toneCutoff.setTargetValue(juce::jlimit(20.f,float(rate*.45),state.tone));
        for(int n=0;n<buffer.getNumSamples();++n) {
            const float hz=inputCutoff.getNextValue();
            if((controlClock+n)%16==0) {const auto coefficients=C::makeHighPass(rate,hz);for(auto& f:highPass)*f.coefficients=coefficients;}
            for(int c=0;c<buffer.getNumChannels();++c)buffer.setSample(c,n,highPass[(size_t)c].processSample(buffer.getSample(c,n)));
            if((controlClock+n)%16==15)for(auto& f:highPass)f.snapToZero();
        }
        juce::dsp::AudioBlock<float> block(buffer);auto up=oversampling->processSamplesUp(block);amount.setTargetValue(state.drive);
        const float bassPole=float(1-std::exp(-juce::MathConstants<double>::twoPi*220/(rate*4)));
        const float dcPole=float(1-std::exp(-juce::MathConstants<double>::twoPi*8/(rate*4)));
        for(size_t n=0;n<up.getNumSamples();++n) {
            const float gain=1.f+amount.getNextValue()*15.f;const auto weights=voices.next();
            for(size_t c=0;c<up.getNumChannels();++c) {
                const float x=up.getSample((int)c,(int)n);bassMemory[c]+=bassPole*(x-bassMemory[c]);const float low=bassMemory[c],high=x-low;
                float y=0;
                for(size_t k=0;k<weights.size();++k)if(weights[k]>0) {
                    float voice=0;
                    switch(k) {
                        case 0:voice=std::tanh(x*gain)*.7f;break;
                        case 1:voice=.45f*x+.55f*(std::tanh(x*gain+.12f)-std::tanh(.12f));break;
                        case 2:voice=juce::jlimit(-.62f,.62f,x*gain*1.5f);break;
                        case 3:voice=.4f*x+.65f*(std::tanh((x-.35f*low)*gain*.8f+.08f)-std::tanh(.08f));break;
                        case 4:voice=.8f*low+.2f*x+.65f*(std::tanh(high*gain*1.6f+.04f)-std::tanh(.04f));break;
                    }
                    y+=weights[k]*voice;
                }
                // Asymmetric clipping creates signal-dependent DC even when f(0)=0.
                dcMemory[c]+=dcPole*(y-dcMemory[c]);up.setSample((int)c,(int)n,y-dcMemory[c]);
            }
        }
        oversampling->processSamplesDown(block);
        mix.setTargetValue(state.driveOn ? 1.f : 0.f);level.setTargetValue(juce::Decibels::decibelsToGain(state.driveLevel));
        for(int n=0;n<buffer.getNumSamples();++n) {
            const float hz=contourHz.getNextValue(),db=contourDb.getNextValue(),tone=toneCutoff.getNextValue();
            if((controlClock+n)%16==0) {
                const auto peak=C::makePeakFilter(rate,hz,.65f,juce::Decibels::decibelsToGain(db)),low=C::makeLowPass(rate,tone);
                for(size_t c=0;c<2;++c){*contour[c].coefficients=peak;*lowPass[c].coefficients=low;}
            }
            const float wet=mix.getNextValue(),gain=level.getNextValue();
            for(int c=0;c<buffer.getNumChannels();++c) {
                const float shaped=lowPass[(size_t)c].processSample(contour[(size_t)c].processSample(buffer.getSample(c,n)));
                buffer.setSample(c,n,dry.getSample(c,n)*(1-wet)+shaped*wet*gain);
            }
            if((controlClock+n)%16==15)for(size_t c=0;c<2;++c){lowPass[c].snapToZero();contour[c].snapToZero();}
        }
        controlClock=(controlClock+buffer.getNumSamples())%16;
    }
};
// Gate and pitch are shared. The drive exposes its latency-aligned clean tap
// for Matrix LOW DI; other active rigs receive its wet/bypassed output.
class PreFXChain {
public:
    NoiseGate gate;
    Transposer transpose;
    DriveModule drive;
    DynamicsModule compressor;
    EnvelopeModule envelope;
    ColourModule fuzz;
    BoostModule boost;
    DynamicsAnalysis* analysis{};
    void setAnalysis(DynamicsAnalysis* value) noexcept {analysis=value;}
    juce::AudioBuffer<float> clean;
    juce::dsp::DelayLine<float,juce::dsp::DelayLineInterpolationTypes::None> cleanAlignment{128};
    void prepare(const juce::dsp::ProcessSpec& spec) {gate.prepare(spec.sampleRate);transpose.prepare(spec);compressor.prepare(spec);envelope.prepare(spec);fuzz.prepare(spec);boost.prepare(spec);drive.prepare(spec);clean.setSize((int)spec.numChannels,(int)spec.maximumBlockSize);cleanAlignment.prepare(spec);cleanAlignment.setDelay(float(fuzz.latency()+drive.latency()));}
    void reset() {gate.reset();transpose.reset();compressor.reset();envelope.reset();fuzz.reset();boost.reset();drive.reset();cleanAlignment.reset();}
    const juce::AudioBuffer<float>& cleanOutput() const {return clean;}
    int latency(bool pitchEnabled) const {return fuzz.latency()+drive.latency()+(pitchEnabled ? transpose.latency() : 0);}
    void process(juce::AudioBuffer<float>& buffer,bool gateOn,float threshold,float release,float hold,bool pitchOn,int semitones,const FXState& state,float gateRangeDb=NoiseGate::fullRangeDb) {
        gate.process(buffer,gateOn,threshold,release,hold,gateRangeDb);transpose.process(buffer,pitchOn,semitones);
        const auto compress=[&]{DynamicsAnalysis::Scope capture(analysis && analysis->preOwner.load(std::memory_order_relaxed)==-1?analysis:nullptr,DynamicsStage::preCompressor,buffer);compressor.process(buffer,state.preCompOn,-12-30*state.preComp,1+5*state.preComp,state.preAttack,140,state.preLevel,state.models[3]);};
        const auto filter=[&]{envelope.process(buffer,state.filterOn,state.filterSense,state.filterQ,state.filterMix,state.models[4]);};
        if(state.envelopeFirst) {filter();compress();} else {compress();filter();}
        clean.makeCopyOf(buffer,true);juce::dsp::AudioBlock<float> block(clean);juce::dsp::ProcessContextReplacing<float> context(block);cleanAlignment.process(context);
        fuzz.process(buffer,state.fuzzOn,state.fuzzDrive,state.fuzzTone,state.fuzzLevel,true,state.models[5]);
        const auto applyBoost=[&]{boost.process(buffer,state.boostOn,state.boostGain,state.boostBass,state.boostTreble,state.models[6]);};
        if(state.boostAfterDrive) {drive.process(buffer,state);applyBoost();}
        else {applyBoost();drive.process(buffer,state);}
    }
};
// Global post modules receive the merged signal exactly once in every mode.
// Echo/reverb are intentional effect delays, not hidden lane latency.
class PostFXChain {
    DynamicsModule compressor;ColourModule preamp;ConsoleEQ eq;
    PostNativeDSP native;juce::AudioBuffer<float> transition;
    std::array<juce::SmoothedValue<float>,3> nativeMix;std::array<bool,3> nativeReady{},nativeRuns{};
    float busReduction{};
    DynamicsAnalysis* analysis{};
    template<class Legacy> void processRack(juce::AudioBuffer<float>& buffer,int section,const FXState& state,Legacy&& legacy) {
        // Expansion models (3-5) exist only on the native engine.
        const bool useNative=state.postNative.sections[section].nativeEnabled || state.postNative.sections[section].selected>=postNativeReleasedModelsPerSection;
        const int requestedSource=analysis?analysis->postNativeSource.load(std::memory_order_relaxed):-1;
        DynamicsAnalysis::Scope capture(section==0 && (requestedSource<0 || requestedSource==int(useNative))?analysis:nullptr,DynamicsStage::postCompressor,buffer);
        nativeRuns[size_t(section)]=useNative;
        auto& mix=nativeMix[section];
        if(!nativeReady[section]) {mix.setCurrentAndTargetValue(useNative?1.f:0.f);nativeReady[section]=true;}else mix.setTargetValue(useNative?1.f:0.f);
        if(!mix.isSmoothing()) {if(useNative)native.processSection(buffer,section,state.postNative.sections[section]);else legacy(buffer);}
        else {transition.makeCopyOf(buffer,true);legacy(buffer);native.processSection(transition,section,state.postNative.sections[section]);for(int n=0;n<buffer.getNumSamples();++n){const float wet=mix.getNextValue();for(int c=0;c<buffer.getNumChannels();++c)buffer.setSample(c,n,buffer.getSample(c,n)*(1-wet)+transition.getSample(c,n)*wet);}}
        if(section==0)busReduction=useNative?native.reduction():compressor.reduction();
    }
    ModulationModule modulation;EchoModule echo;SpaceModule space;
    PostInsert* creative{};
    // Second slots (docs/POST_SECOND_SLOTS.md) skip a section that is off:
    // it keeps running for `holdSamples` after it turns off (so every off
    // ramp finishes), then costs nothing; it is reset when it wakes up again.
    bool skipsIdle{};int holdSamples{4800};std::array<int,postModuleCount> hold{};
    void resetModule(int module) {
        switch(module) {
            case postDynamicsModule:compressor.reset();native.resetSection(0);nativeReady[0]=false;break;
            case postPreampModule:preamp.reset();native.resetSection(1);nativeReady[1]=false;break;
            case postEQModule:eq.reset();native.resetSection(2);nativeReady[2]=false;break;
            case postModulationModule:modulation.reset();break;
            case postDelayModule:echo.reset();break;
            case postReverbModule:space.reset();break;
            default:break;
        }
    }
public:
    // 1.9 CREATIVE slot (docs/CREATIVE_1_9.md), owned by the processor: after DELAY, before REVERB.
    void setCreative(PostInsert* slot) noexcept {creative=slot;}
    void setAnalysis(DynamicsAnalysis* value) noexcept {analysis=value;}
    // A second-slot rack: off sections are skipped (see hold above).
    void setSkipsIdle(bool value) noexcept {skipsIdle=value;}
    std::array<float,6> stagePeaks{};
    float compressorReduction() const {return busReduction;}
    float nativeMeter(int section) const {return native.meter(section);}
    // False while the released module plays or the section is idle: its meter would be stale.
    bool nativeMeterRuns(int section) const noexcept {return nativeRuns[size_t(juce::jlimit(0,2,section))];}
    float reverbShapePosition() const noexcept {return space.shapePosition();}
    int reverbKeyFound() const noexcept {return space.keyFound();}
    // `delayed`: the key delayed by the preamp's latency, for POST dynamics
    // placed after the preamp (docs/SIGNAL_ORDER_1_4.md).
    void setKey(const juce::AudioBuffer<float>* key,const juce::AudioBuffer<float>* delayed=nullptr) noexcept {keys={key,delayed!=nullptr?delayed:key};native.setKey(key);}
    void prepare(const juce::dsp::ProcessSpec& spec) {compressor.prepare(spec);preamp.prepare(spec);eq.prepare(spec);modulation.prepare(spec);echo.prepare(spec);space.prepare(spec);native.prepare(spec,preamp.latency());transition.setSize((int)spec.numChannels,(int)spec.maximumBlockSize);for(auto& mix:nativeMix){mix.reset(spec.sampleRate,.02);mix.setCurrentAndTargetValue(0);}nativeReady={};busReduction=0;stagePeaks={};holdSamples=juce::jmax(1,int(spec.sampleRate*.1));hold={};}
    int latency() const {return preamp.latency();}
    std::array<const juce::AudioBuffer<float>*,2> keys{};
    void reset() {compressor.reset();preamp.reset();eq.reset();modulation.reset();echo.reset();space.reset();native.reset();nativeReady={};nativeRuns={};busReduction=0;stagePeaks={};hold={};}
    // Whether a section is switched on: the native engine's selected bank
    // when it plays, else the released module's switch. CREATIVE manages
    // itself (off and settled costs nothing).
    static bool engaged(const FXState& state,int module) noexcept {
        const auto native=[&](int section,bool legacyOn){const auto& s=state.postNative.sections[(size_t)section];
            const bool useNative=s.nativeEnabled || s.selected>=postNativeReleasedModelsPerSection;
            return useNative?!s.banks[(size_t)juce::jlimit(0,postNativeModelsPerSection-1,s.selected)].bypass:legacyOn;};
        switch(module) {
            case postDynamicsModule:return native(0,state.busCompOn);
            case postPreampModule:return native(1,state.preampOn);
            case postEQModule:return native(2,state.eqOn);
            case postModulationModule:return state.chorusOn;
            case postDelayModule:return state.delayOn;
            case postReverbModule:return state.reverbOn;
            default:return true;
        }
    }
    // Marks a section idle now (the processor stops the second preamp only at
    // an order-switch silence); it is reset when it runs again.
    // Its meter reads the passing signal, like any other idle section.
    void sleep(int module,const juce::AudioBuffer<float>& passing) noexcept {
        if(module<0 || module>=postModuleCount)return;
        hold[(size_t)module]=0;
        if(module<3){nativeRuns[(size_t)module]=false;stagePeaks[(size_t)module]=passing.getMagnitude(0,passing.getNumSamples());}
    }
    // Whether `module` processes this block (always, except an idle second slot).
    bool runs(const FXState& state,int module) const noexcept {return !skipsIdle || module==postCreativeModule || engaged(state,module) || hold[(size_t)module]>0;}
    // Runs one module. `key`: the sidechain key for POST dynamics (already
    // delayed by any preamp ahead of it). `delayMeter`: CREATIVE directly
    // follows this rack's DELAY, so DELAY's meter includes it, as before.
    void processModule(juce::AudioBuffer<float>& buffer,const FXState& state,int module,const juce::AudioBuffer<float>* key,bool delayMeter=false) {
        const auto peak=[&](int i){stagePeaks[(size_t)i]=buffer.getMagnitude(0,buffer.getNumSamples());};
        if(skipsIdle && module!=postCreativeModule) {
            auto& left=hold[(size_t)module];
            if(engaged(state,module)){if(left==0)resetModule(module);left=holdSamples;}
            else if(left>0)left=juce::jmax(0,left-buffer.getNumSamples());
            else {   // idle: untouched, no cost; the meter reads the passing signal
                if(module<3)nativeRuns[size_t(module)]=false;
                const int stage=module<postCreativeModule?module:5;if(module!=postCreativeModule)peak(stage);return;
            }
        }
        switch(module) {
            case postDynamicsModule:native.setKey(key);processRack(buffer,0,state,[&](juce::AudioBuffer<float>& b){compressor.process(b,state.busCompOn,state.busThreshold,state.busRatio,state.busAttack,state.busRelease,state.busMakeup,state.models[7]);});peak(0);break;
            case postPreampModule:processRack(buffer,1,state,[&](juce::AudioBuffer<float>& b){preamp.process(b,state.preampOn,state.preampDrive,state.preampColour,state.preampLevel,false,state.models[8]);});peak(1);break;
            case postEQModule:processRack(buffer,2,state,[&](juce::AudioBuffer<float>& b){eq.process(b,state.eqOn,state.eqLow,state.eqMidHz,state.eqMid,state.eqQ,state.eqHigh,state.models[9]);});peak(2);break;
            case postModulationModule:modulation.process(buffer,state.chorusOn,state.models[10],state.chorusRate,state.chorusDepth,state.chorusMix);peak(3);break;
            case postDelayModule:echo.process(buffer,state.delayOn,state.models[1],state.delayMs,state.feedback,state.delayMix);peak(4);break;
            case postCreativeModule:if(creative)creative->process(buffer,state.tempo);if(delayMeter)peak(4);break;
            case postReverbModule:{auto controls=state.reverbControls;controls.tempo=state.tempo;controls.ppq=state.ppq;controls.keyNotes=state.keyNotes;space.process(buffer,state.reverbOn,state.models[2],state.room,state.damping,state.reverbMix,controls);}peak(5);break;
            default:break;
        }
    }
    // Runs this rack's blocks (slot 1: blocks 0-6) in `order`
    // (docs/SIGNAL_ORDER_1_4.md); the default is the released order. Each
    // meter reads its module's output; DELAY's meter includes CREATIVE when
    // CREATIVE directly follows it, as before. The processor itself runs both
    // racks interleaved (ChimeraProcessor::processPostRack).
    void process(juce::AudioBuffer<float>& buffer,const FXState& state,const PostOrder& order=PostOrder::initial()) {
        bool preampBefore=false;int previous=-1;
        for(int slot=0;slot<postBlockCount;++slot) {
            const int block=order.slots[(size_t)slot];
            if(postBlockSlot(block)!=0)continue;
            processModule(buffer,state,block,preampBefore?keys[1]:keys[0],block==postCreativeModule && previous==postDelayModule);
            if(block==postPreampModule)preampBefore=true;
            previous=block;
        }
    }
};
}
