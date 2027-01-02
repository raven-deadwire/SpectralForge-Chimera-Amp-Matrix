#pragma once
#include "PedalBoardDSP.h"
#include <iostream>
#include <stdexcept>
#include <vector>

namespace pedalBoardTests {
inline void require(bool value,const char* text) {if(!value)throw std::runtime_error(text);}
inline float difference(const std::vector<float>& a,const std::vector<float>& b) {
    require(a.size()==b.size(),"PRE render size mismatch");float peak=0;for(size_t i=0;i<a.size();++i)peak=juce::jmax(peak,std::abs(a[i]-b[i]));return peak;
}
inline std::vector<float> render(spectralforge::PedalBoardDSP& board,spectralforge::PedalBoardState state,double rate,int block=256,int blocks=70,bool transient=false) {
    juce::AudioBuffer<float> b(2,block);std::vector<float> result;
    for(int k=0;k<blocks;++k) {
        for(int n=0;n<block;++n) {
            const double t=(k*block+n)/rate;
            const float envelope=transient?float(.025+.975*std::exp(-std::fmod(t,.08)*100)):1.f;
            const float x=envelope*float(.1*std::sin(juce::MathConstants<double>::twoPi*311*t)+.07*std::sin(juce::MathConstants<double>::twoPi*2177*t));
            b.setSample(0,n,x);b.setSample(1,n,x*.7f);
        }
        board.process(b,state);
        for(int c=0;c<2;++c)for(int n=0;n<block;++n)require(std::isfinite(b.getSample(c,n)) && std::abs(b.getSample(c,n))<100,"PRE board non-finite/unstable output");
        if(k>=blocks-10)result.insert(result.end(),b.getReadPointer(0),b.getReadPointer(0)+block);
    }
    return result;
}
inline void tenInSeries() {
    using namespace spectralforge;
    PedalBoardDSP board;board.prepare({48000,256,2});
    PedalBoardState state;state.enabled=true;
    // Compare directly with the original five processors, including their
    // initial ramp and delay. Interleaved empty owners must be sample-neutral.
    auto old=std::make_unique<PedalEffectInstance[]>(releasedPedalBoardCapacity);
    constexpr int models[]{26,31,0,6,27};
    for(int i=0;i<releasedPedalBoardCapacity;++i) {
        old[i].prepare({48000,256,2});
        state.instances[size_t(i)]=defaultPedalInstance(models[i]);
    }
    state.order={5,0,6,1,7,2,8,3,9,4};state.lowTap=10;
    const int oldLatency=5*old[0].latency();
    require(board.latency()==oldLatency && board.latency(state)==oldLatency,"Empty extra slots changed the released transport delay");
    juce::AudioBuffer<float> signal(2,256),reference(2,256);
    for(int block=0;block<16;++block) {
        for(int c=0;c<2;++c)for(int n=0;n<256;++n)
            signal.setSample(c,n,.05f*std::sin(float(block*256+n)*(.053f+.01f*c)));
        reference.makeCopyOf(signal);
        for(int i=0;i<releasedPedalBoardCapacity;++i)old[i].process(reference,state.instances[size_t(i)]);
        board.process(signal,state);
        for(int c=0;c<2;++c)for(int n=0;n<256;++n)
            require(std::abs(signal.getSample(c,n)-reference.getSample(c,n))<1.e-6f,"Empty extra slots changed a released five-slot render");
    }
    // Distinct flat EQ boosts make every prefix of the serial chain measurable.
    board.reset();
    for(int owner=0;owner<pedalBoardCapacity;++owner) {
        auto& instance=state.instances[size_t(owner)];instance=defaultPedalInstance(40);
        instance.controls[9]=.2f*(owner+1);instance.controls[10]=1;
    }
    require(board.latency(state)==10*old[0].latency(),"Ten active pedal delays did not add in series");
    float prefixDb=0;
    for(int tap=0;tap<=pedalBoardCapacity;++tap) {
        state.lowTap=tap;
        if(tap>0)prefixDb+=.2f*(1+state.order[size_t(tap-1)]);
        for(int block=0;block<8;++block) {
            for(int c=0;c<2;++c)for(int n=0;n<256;++n)signal.setSample(c,n,.1f);
            board.process(signal,state);
        }
        require(std::abs(signal.getSample(0,255)-.1f*juce::Decibels::decibelsToGain(11.f))<1.e-5f,
                "The ten active boosts did not add in series");
        require(std::abs(board.cleanOutput().getSample(0,255)-.1f*juce::Decibels::decibelsToGain(prefixDb))<1.e-5f,
                "LOW signal does not contain exactly the processors before the selected tap");
    }
    std::cout<<"PASS ten serial PRE boosts, every LOW tap, five-owner audio and latency with interleaved empty slots\n";
}
// Changing a model or the order in PARALLEL clears every delay line. The old
// board must reach silence first and the new one return without a step.
inline void parallelEdits() {
    using namespace spectralforge;
    for(double rate:{44100.,48000.,96000.})for(int frames:{64,256,1024})for(int kind=0;kind<5;++kind) {
        PedalBoardDSP board;board.prepare({rate,juce::uint32(frames),2});
        PedalBoardState state;state.enabled=true;state.parallel=kind!=3;state.lowTap=3;
        if(kind==4)state.instances[0]=defaultPedalInstance(39);   // the longest delay
        const int settle=int(rate*.4)/frames,after=int(rate*.4)/frames;
        double phase=0;float last=0,lastLow=0,normal=0,normalLow=0,step=0,stepLow=0,tail=0,level=0;
        for(int k=0;k<settle+after;++k) {
            if(k==settle) {
                if(kind==0 || kind==4)state.instances[7]=defaultPedalInstance(21);
                if(kind==1)state.instances[1]=defaultPedalInstance(21);
                if(kind==2)std::swap(state.order[0],state.order[1]);
                if(kind==3)state.parallel=true;   // a host write, without the processor's own fade
            }
            juce::AudioBuffer<float> b(2,frames);
            for(int n=0;n<frames;++n) {
                const float v=.25f*float(std::sin(phase));phase+=juce::MathConstants<double>::twoPi*220./rate;
                b.setSample(0,n,v);b.setSample(1,n,v);
            }
            board.process(b,state);
            require(board.cleanOutput().getNumSamples()==frames,"PRE edit left a short LOW tap");
            for(int n=0;n<frames;++n) {
                const float v=b.getSample(0,n),low=board.cleanOutput().getSample(0,n);
                const float d=std::abs(v-last),dLow=std::abs(low-lastLow);last=v;lastLow=low;
                // A new pedal may be louder: both settled ends set the normal slope.
                const bool ended=k>=settle+after*3/4;
                if((k>=settle/2 && k<settle) || ended){normal=juce::jmax(normal,d);normalLow=juce::jmax(normalLow,dLow);}
                if(k>=settle/2 && k<settle)level=juce::jmax(level,std::abs(v));
                if(k>=settle && !ended){step=juce::jmax(step,d);stepLow=juce::jmax(stepLow,dLow);}
                if(ended)tail=juce::jmax(tail,std::abs(v));
            }
        }
        if(step>1.5f*normal || stepLow>1.5f*normalLow)
            throw std::runtime_error("A parallel PRE edit clicked: kind "+std::to_string(kind)+", rate "+std::to_string(int(rate))+", block "+std::to_string(frames)
                                     +", step "+std::to_string(step)+"/"+std::to_string(normal)+", LOW "+std::to_string(stepLow)+"/"+std::to_string(normalLow));
        require(tail>.3f*level,"PRE did not return after a parallel edit");
    }
    std::cout<<"PASS PRE parallel edits: model, order and routing changes fade through silence, LOW tap included\n";
}
inline void parallelPaths() {
    using namespace spectralforge;
    PedalBoardDSP board;board.prepare({48000,256,2});
    PedalBoardState state;state.enabled=true;state.parallel=true;
    // Mix independently measurable A (+5 dB) and B (+12 dB) branches.
    // Permuting owners across lanes catches routing by owner instead of position.
    state.order={9,1,7,3,5,0,2,4,6,8};
    for(int position=0;position<10;++position) {
        auto& eq=state.instances[size_t(state.order[size_t(position)])];
        eq=defaultPedalInstance(40);eq.controls[9]=position<5?1.f:2.4f;eq.controls[10]=1;
    }
    const auto gain=[](float db){return juce::Decibels::decibelsToGain(db);};
    juce::AudioBuffer<float> audio(2,256);
    const auto process=[&] {
        for(int n=0;n<256;++n){audio.setSample(0,n,.1f);audio.setSample(1,n,-.05f);}
        board.process(audio,state);
    };
    const auto check=[&](float wet,float low) {
        for(int block=0;block<8;++block)process();
        for(int c=0;c<2;++c) {
            const float input=c==0?.1f:-.05f;
            require(std::abs(audio.getSample(c,255)-input*wet)<1.e-5f,"Parallel branches did not independently process and linearly mix the same input");
            require(std::abs(board.cleanOutput().getSample(c,255)-input*low)<1.e-5f,"LOW tap used the wrong parallel branch, prefix or mix");
        }
    };
    state.lowTap=10;state.blend=0;check(gain(5),gain(5));
    state.blend=1;process();
    require(audio.getSample(0,0)<.1f*gain(6) && audio.getSample(0,255)>.1f*gain(5),"Live PRE blend stepped instead of ramping between branches");
    check(gain(12),gain(12));
    state.blend=.25f;
    const float mix=.75f*gain(5)+.25f*gain(12);
    for(int tap=0;tap<=10;++tap) {
        state.lowTap=tap;
        check(mix,tap==10?mix:gain(tap<=5?float(tap):2.4f*(tap-5)));
    }
    state.instances[8].bypass=true;state.blend=1;check(gain(9.6f),gain(9.6f));
    std::cout<<"PASS PRE parallel A/B isolation, stereo blend, bypass, live smoothing and every LOW tap\n";
}
inline void run() {
    using namespace spectralforge;
    tenInSeries();parallelPaths();parallelEdits();
    // Exercise every connected control, not just one representative per family.
    // Conditional controls are tested in the route where they actually operate.
    int audited=0,unavailable=0,unresponsive=0;
    for(int model=1;model<pedalModelCount;++model) {
        const auto& spec=pedalModel(model);
        for(int control=0;control<spec.controlCount;++control) {
            if(!spec.controls[(size_t)control].connected){++unavailable;continue;}
            PedalBoardDSP a,b;for(auto* dsp:{&a,&b})dsp->prepare({48000,256,2});
            PedalBoardState low;low.instances[0]=defaultPedalInstance(model);auto& instance=low.instances[0];
            if(model==4){instance.controls[3]=.8f;instance.controls[4]=.8f;}
            if(model==8)instance.controls[1]=.8f;
            if(model==29)instance.controls[6]=control==7?2.f:control<3?1.f:0.f;
            // Para EQ: a band's frequency and Q act once it has gain; the boost level once boost is on.
            if(model==40){instance.controls[1]=instance.controls[4]=instance.controls[7]=9.f;instance.controls[10]=1.f;}
            // Multi Comp: COMP and the modes act on a signal above SENS (set
            // to its lowest for the quiet audit signal); BALANCE only in Multiband.
            if(model==41 && control!=2)instance.controls[2]=-25.f;
            if(model==41 && control==4)instance.controls[3]=1.f;
            // Power Wah: the BOOST level acts once BOOST ON is set.
            if(model==43 && control==1)instance.controls[3]=1.f;
            // Dreadful Peril: the GATE switch matters once the threshold reaches the signal.
            if(model==45 && control==9)instance.controls[6]=-20.f;
            if(model==45 && control==7)instance.controls[4]=9.f;   // MID FREQ moves a MID with gain
            if(model==47 && control==3)instance.controls[4]=1.f;   // Multi Wah: BOOST level needs BOOST ON
            if(model==48 && (control==4 || control==7 || control==8))instance.controls[6]=1.f;   // Octave Fuzz: the octave-up voice needs OCTAVE UP ON
            if(model==52 && control==2)instance.controls[5]=1.f; // JACK VOL acts only on the unbalanced output.
            if(model==52 && control==5)instance.controls[2]=-12.f;
            auto high=low;instance.controls[(size_t)control]=spec.controls[(size_t)control].minimum;
            high.instances[0].controls[(size_t)control]=spec.controls[(size_t)control].maximum;
            const float delta=difference(render(a,low,48000,256,70,true),render(b,high,48000,256,70,true));
            std::cout<<"AUDIT PRE model="<<model<<" control="<<spec.controls[(size_t)control].id<<" delta="<<delta<<'\n';
            if(delta<=1e-6f)++unresponsive;++audited;
        }
    }
    require(unresponsive==0,"Connected PRE control has no response in its active route");
    std::cout<<"PASS PRE controls="<<audited<<" explicitly_unavailable="<<unavailable<<'\n';
    {
        PedalBoardDSP a,b;for(auto* dsp:{&a,&b})dsp->prepare({48000,256,2});
        PedalBoardState xlr;xlr.enabled=true;xlr.instances[0]=defaultPedalInstance(52);
        auto changed=xlr;changed.instances[0].controls[2]=-24.f;
        require(difference(render(a,xlr,48000),render(b,changed,48000))==0.f,"Gilded DI XLR level follows JACK VOL");
    }
    {
        PedalBoardDSP a,b;for(auto* dsp:{&a,&b})dsp->prepare({48000,256,2});
        PedalBoardState flat;flat.instances[0]=defaultPedalInstance(4);flat.instances[0].controls[1]=0;
        auto eq=flat;eq.instances[0].controls[3]=1;
        require(difference(render(a,flat,48000),render(b,eq,48000))>.01f,"BDDI Blend=0 incorrectly bypasses active EQ");
    }
    {
        PedalBoardDSP a,b;for(auto* dsp:{&a,&b})dsp->prepare({48000,256,2});
        PedalBoardState state;state.instances[0]=defaultPedalInstance(9);state.instances[0].controls[1]=0;state.instances[0].controls[2]=1;
        auto dry=state;dry.instances[0].bypass=true;
        const auto output=render(a,state,48000),reference=render(b,dry,48000);
        const float boost=juce::Decibels::decibelsToGain(9.f);
        for(size_t i=0;i<output.size();++i)require(std::abs(output[i]-boost*reference[i])<1e-4f,"Cali76 OUT=0 removed or attenuated independent DRY path");
    }
    for(const double rate:{44100.,48000.,96000.}) {
        PedalBoardDSP board;board.prepare({rate,256,2});PedalBoardState state;state.enabled=true;
        // Empty slots execute only the fixed transport delay. LOW and full range
        // have identical impulse positions for every legal tap location.
        const int legacyDelay=board.latency();
        for(bool parallel:{false,true})for(int tap=0;tap<=pedalBoardCapacity;++tap) {
            board.reset();state.parallel=parallel;state.lowTap=tap;juce::AudioBuffer<float> b(2,256);b.clear();b.setSample(0,0,1);b.setSample(1,0,1);board.process(b,state);
            require(board.latency()==legacyDelay,"Empty PRE extension changed latency");
            require(board.latency()<256,"PRE delay exceeds impulse test block");
            for(int n=0;n<256;++n) {
                require(std::abs(b.getSample(0,n)-(n==board.latency()?1.f:0.f))<1e-6f,"Empty PRE board delay is not sample-exact");
                require(std::abs(b.getSample(0,n)-board.cleanOutput().getSample(0,n))<1e-6f,"PRE LOW tap is not latency aligned");
            }
        }
        for(int model=1;model<pedalModelCount;++model) {
            state={};state.enabled=true;state.instances[0]=defaultPedalInstance(model);board.reset();const auto processed=render(board,state,rate);
            state.instances[0].bypass=true;board.reset();const auto dry=render(board,state,rate);
            // Flat graphic EQ and Para EQ (gains 0, boost off) are intentionally
            // transparent at their defaults (ChimeraPedalExpansionTests checks it).
            if(model!=31 && model!=40 && model!=46)require(difference(processed,dry)>1e-5f,"Available PRE model produces no audio response");
        }
        // A selected spectral octave owner adds its real frame delay, including
        // bypass; other slots retain only their small base transport delay.
        PedalBoardDSP aligned;aligned.prepare({rate,256,2});
        for(bool parallel:{false,true})for(int position:{0,2,4,5,9})for(int tap=0;tap<=pedalBoardCapacity;++tap)for(bool bypass:{false,true}) {
            aligned.reset();state={};state.enabled=true;state.parallel=parallel;state.lowTap=tap;
            state.instances[(size_t)position]=defaultPedalInstance(39);auto& octave=state.instances[(size_t)position];octave.controls[0]=1;octave.controls[1]=octave.controls[2]=0;octave.bypass=bypass;
            const int spectral=rate>64000?4096:2048;
            const int delayA=position<5?4*(legacyDelay/5)+spectral:legacyDelay;
            const int delayB=position<5?0:spectral;
            const int total=aligned.latency(state);
            require(total==(parallel?std::max(delayA,delayB):delayA+delayB),"PRE latency did not follow the longer parallel path or summed series");
            juce::AudioBuffer<float> b(2,256);
            for(int block=0;block<(total+1024+255)/256;++block) {
                b.clear();if(block==0){b.setSample(0,0,1);b.setSample(1,0,1);}aligned.process(b,state);
                require(aligned.latency()==total,"Board state latency and processing latency disagree");
                for(int n=0;n<256;++n) {
                    const float expected=block*256+n==total?1.f:0.f;
                    require(std::abs(b.getSample(0,n)-expected)<1e-6f,"Poly dry/bypass latency is not sample-exact in the board");
                    require(std::abs(b.getSample(0,n)-aligned.cleanOutput().getSample(0,n))<1e-6f,"Poly before/after LOW tap is misaligned");
                }
            }
        }
        std::cout<<"PASS PRE board "<<rate<<" Hz: "<<pedalModelCount-1<<" available DSPs, Empty/LOW latency, selected poly latency and bypass alignment\n";
    }
    PedalBoardDSP first,second;first.prepare({48000,256,2});second.prepare({48000,256,2});
    PedalBoardState s;s.enabled=true;s.lowTap=0;
    s.instances[0]=defaultPedalInstance(26);s.instances[0].controls[0]=.15f;
    s.instances[1]=defaultPedalInstance(26);s.instances[1].controls[0]=.85f;
    auto copy=s;copy.instances[1].bypass=true;
    require(difference(render(first,s,48000),render(second,copy,48000))>.001f,"Duplicate SD-1 owner does not process independently");
    require(s.instances[0].controls[0]==.15f && s.instances[1].controls[0]==.85f,"Duplicate SD-1 control state aliased");
    s.instances[1]=defaultPedalInstance(31);s.instances[1].controls[5]=12;
    copy=s;std::swap(copy.order[0],copy.order[1]);first.reset();second.reset();
    require(difference(render(first,s,48000),render(second,copy,48000))>.001f,"PRE reorder does not change audible chain order");
    require(copy.instances[0].model==26 && copy.instances[1].model==31,"Reorder moved owner parameter identity");
    s={};s.lowTap=0;s.instances[0]=defaultPedalInstance(26);
    first.reset();juce::AudioBuffer<float> signal(2,256);for(int n=0;n<256;++n)for(int c=0;c<2;++c)signal.setSample(c,n,.2f);
    for(int k=0;k<12;++k){for(int n=0;n<256;++n)for(int c=0;c<2;++c)signal.setSample(c,n,.2f);first.process(signal,s);}
    require(std::abs(first.cleanOutput().getSample(0,200)-.2f)<1e-6f,"Post-tap drive contaminated LOW source");
    s.lowTap=1;first.process(signal,s);
    require(std::abs(first.cleanOutput().getSample(0,200)-.2f)>.001f,"Pre-tap drive was silently omitted from LOW source");
    for(const int model:{26,27,28,29,30,31,34,6,9}) {
        s={};s.instances[0]=defaultPedalInstance(model);copy=s;
        const int control=model==31?5:model==9?3:model==6?3:model==29?6:0;
        copy.instances[0].controls[(size_t)control]=pedalModel(model).controls[(size_t)control].maximum;
        first.reset();second.reset();require(difference(render(first,s,48000),render(second,copy,48000))>1e-5f,"PRE dedicated control is not connected to DSP");
    }
    // Every JB-2 route stays one owner and changes the actual circuit topology.
    s={};s.instances[0]=defaultPedalInstance(29);s.instances[0].controls[0]=.2f;s.instances[0].controls[3]=.85f;
    for(int mode=1;mode<=5;++mode) {copy=s;copy.instances[0].controls[6]=float(mode);if(mode==2)copy.instances[0].controls[7]=1;first.reset();second.reset();require(difference(render(first,s,48000),render(second,copy,48000))>1e-5f,"JB-2 route is only a label");}
    // The new Cali DRY=0 path must not inherit the old FET's hidden 12% dry.
    // The old default argument must retain exactly the previous mix equation.
    {
        DynamicsModule legacy,explicitLegacy,wetOnly;for(auto* module:{&legacy,&explicitLegacy,&wetOnly})module->prepare({48000,256,2});
        juce::AudioBuffer<float> a(2,256),b(2,256),c(2,256);
        for(int k=0;k<80;++k) {
            for(int ch=0;ch<2;++ch)for(int n=0;n<256;++n)a.setSample(ch,n,.5f);
            b.makeCopyOf(a);c.makeCopyOf(a);
            legacy.process(a,true,-30,20,1,100,0,3);
            explicitLegacy.process(b,true,-30,20,1,100,0,3,true);
            wetOnly.process(c,true,-30,20,1,100,0,3,false);
        }
        require(std::abs(a.getSample(0,255)-b.getSample(0,255))<1e-7f,"Legacy FET default mix changed");
        require(std::abs(a.getSample(0,255)-(.12f*.5f+.88f*c.getSample(0,255)))<1e-5f,"FET parallel blend compatibility equation changed");
        require(wetOnly.reduction()>legacy.reduction(),"Cali wet-only GR still contains hidden dry blend");
    }
    // Corrupt host order cannot double-process one owner.
    s.order={4,4,-1,100,0,9,9,5,8,6};sanitisePedalBoard(s);std::array<bool,pedalBoardCapacity> used{};
    for(int owner:s.order){require(owner>=0 && owner<pedalBoardCapacity && !used[(size_t)owner],"PRE invalid order was not made a permutation");used[(size_t)owner]=true;}
    // Every source/destination pair in an already interleaved sequence.
    for(int source=0;source<pedalBoardCapacity;++source)for(int destination=0;destination<pedalBoardCapacity;++destination) {
        PedalOrder moved{9,0,7,1,5,3,8,4,6,2};
        const int step=source<destination?1:-1;
        for(int i=source;i!=destination;i+=step)std::swap(moved[size_t(i)],moved[size_t(i+step)]);
        require(decodePedalOrder(encodePedalOrder(moved))==moved,"PRE insertion ranks lost a moved position");
    }
    std::cout<<"PASS PRE board: duplicate owners, reorder identity, LOW membership, dedicated controls, JB-2 routes, capacity invariant\n";
}
} // namespace pedalBoardTests
