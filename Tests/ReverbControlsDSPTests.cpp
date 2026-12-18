// POST reverb controls (docs/POST_REVERB_CONTROLS.md): pre-delay, low cut, tone, width and freeze,
// measured on the reverb module itself. Synthetic input; this is not a listening test.
#include <juce_dsp/juce_dsp.h>
#include "SpatialModules.h"
#include <cmath>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
using namespace spectralforge;
namespace {
constexpr double rate=48000,pi=3.14159265358979323846;constexpr int block=256;constexpr float mix=.5f;
constexpr int modelCount=6;
const char* const modelNames[modelCount]{"room","hall","spring","Hall Prime","Void Space","Gated Room"};
void require(bool ok,const std::string& why){if(!ok)throw std::runtime_error(why);}
std::string num(double v,int digits=2){std::ostringstream o;o<<std::fixed<<std::setprecision(digits)<<v;return o.str();}
double db(double power){return 10*std::log10(std::max(power,1e-30));}
// The wet signal of both channels: the module mixes dry*(1-mix)+wet*mix, so the dry is taken back out.
struct Wet {std::vector<float> left,right;
    double power(double fromSeconds,double toSeconds,int channel=0) const {const auto& x=channel?right:left;double e=0;const size_t a=size_t(fromSeconds*rate),b=std::min(x.size(),size_t(toSeconds*rate));
        for(size_t n=a;n<b;++n)e+=double(x[n])*x[n];return e/double(std::max<size_t>(1,b-a));}};
// controls(seconds): the controls at that time. Half a second of silence first, so the mix has settled.
template<class Controls> Wet render(int model,const std::vector<float>& left,const std::vector<float>& right,Controls&& controls,float size=.5f,float damping=.55f,int channels=2) {
    SpaceModule space;space.prepare({rate,juce::uint32(block),juce::uint32(channels)});
    juce::AudioBuffer<float> b(channels,block);
    for(int k=0;k<int(rate*.5)/block;++k){b.clear();space.process(b,true,model,size,damping,mix,controls(0.));}
    Wet wet;
    for(size_t offset=0;offset+block<=left.size();offset+=block) {
        b.copyFrom(0,0,left.data()+offset,block);if(channels>1)b.copyFrom(1,0,right.data()+offset,block);
        space.process(b,true,model,size,damping,mix,controls(double(offset)/rate));
        for(int n=0;n<block;++n) {
            const float l=(b.getSample(0,n)-left[offset+size_t(n)]*(1-mix))/mix,r=channels>1?(b.getSample(1,n)-right[offset+size_t(n)]*(1-mix))/mix:l;
            require(std::isfinite(l) && std::isfinite(r),std::string(modelNames[model])+": the reverb produced a value that is not finite");
            wet.left.push_back(l);wet.right.push_back(r);
        }
    }
    return wet;
}
const auto fixed=[](ReverbControls k){return [k](double){return k;};};
std::vector<float> noise(double seconds,double burstSeconds,unsigned seed,float level=.1f) {
    std::mt19937 rng{seed};std::normal_distribution<float> g(0,level);std::vector<float> x(size_t(seconds*rate),0.f);
    for(size_t n=0;n<std::min(x.size(),size_t(burstSeconds*rate));++n)x[n]=g(rng);return x;
}
std::vector<float> sine(double seconds,double hz,float level=.1f){std::vector<float> x(size_t(seconds*rate));for(size_t n=0;n<x.size();++n)x[n]=float(level*std::sin(2*pi*hz*double(n)/rate));return x;}

// PRE-DELAY moves the whole reverb later by its time and changes nothing else.
void preDelay() {
    std::vector<float> click(size_t(rate*1.5),0.f);click[100]=.5f;
    std::string measured;
    for(int model=0;model<modelCount;++model) {
        const auto base=render(model,click,click,fixed({}));
        ReverbControls k;k.preDelayMs=100;const auto late=render(model,click,click,fixed(k));
        constexpr size_t shift=4800;
        double worst=0,reference=0;
        for(size_t n=0;n+shift<base.left.size();++n){worst=std::max(worst,double(std::abs(late.left[n+shift]-base.left[n])));reference=std::max(reference,double(std::abs(base.left[n])));}
        double early=0;for(size_t n=0;n<shift;++n)early=std::max(early,double(std::abs(late.left[n])));
        require(reference>1e-4,std::string(modelNames[model])+": the click made no reverb");
        require(early<reference*1e-4,std::string(modelNames[model])+": reverb was heard before the pre-delay had passed");
        // Room, spring and Gated Room do not move in time: the late reverb is the same samples. Hall, Hall Prime and
        // Void Space are slowly modulated, so theirs is compared by its level in 50 ms steps.
        const bool still=model==0 || model==2 || model==5;
        double envelope=0;
        for(double t=0;t+.05<=1.2;t+=.05){const double a=base.power(t,t+.05),b=late.power(t+.1,t+.15);if(a>reference*reference*1e-6)envelope=std::max(envelope,std::abs(db(b)-db(a)));}
        if(still)require(worst<reference*1e-3,std::string(modelNames[model])+": with 100 ms of pre-delay the reverb is not the same reverb 100 ms later (difference "+num(worst/reference*100,3)+"% of its peak)");
        require(envelope<1.5,std::string(modelNames[model])+": with 100 ms of pre-delay the reverb's level 100 ms later differs by "+num(envelope)+" dB");
        measured+=std::string(model?", ":"")+modelNames[model]+" "+(still?num(worst/reference*100,4)+"%":num(envelope)+" dB");
    }
    std::cout<<"MEASURE reverb controls pre-delay (100 ms; against the same reverb 4800 samples later: sample difference of its peak, or level difference for the modulated models): "<<measured<<'\n';
    std::cout<<"PASS reverb controls pre-delay: every model plays its reverb later by the pre-delay, silent until then\n";
}
// LOW CUT takes the lows out of the reverb and leaves the rest; TONE tilts it around 1.5 kHz.
void lowCutAndTone() {
    std::string measured;
    for(int model=0;model<modelCount;++model) {
        // The tone in bursts of 0.2 s every half second, so the Gated Room opens on each.
        const auto level=[&](double hz,ReverbControls k){auto x=sine(3,hz);for(size_t n=0;n<x.size();++n)if(n%size_t(rate*.5)>=size_t(rate*.2))x[n]=0;return db(render(model,x,x,fixed(k)).power(1,3));};
        ReverbControls cut;cut.lowCutHz=500;ReverbControls bright;bright.tone=1;ReverbControls dark;dark.tone=-1;
        const double low=level(60,cut)-level(60,{}),high=level(4000,cut)-level(4000,{});
        require(low<-20,std::string(modelNames[model])+": LOW CUT at 500 Hz took only "+num(low)+" dB off 60 Hz in the reverb");
        require(std::abs(high)<1,std::string(modelNames[model])+": LOW CUT at 500 Hz changed 4 kHz in the reverb by "+num(high)+" dB");
        const double brightTop=level(8000,bright)-level(8000,{}),brightLow=level(150,bright)-level(150,{}),darkTop=level(8000,dark)-level(8000,{}),darkLow=level(150,dark)-level(150,{});
        require(brightTop>4.5 && brightTop<6.5 && brightLow<-4.5 && brightLow>-6.5,std::string(modelNames[model])+": TONE at +1 gave "+num(brightTop)+" dB at 8 kHz and "+num(brightLow)+" dB at 150 Hz");
        require(darkTop<-4.5 && darkTop>-6.5 && darkLow>4.5 && darkLow<6.5,std::string(modelNames[model])+": TONE at -1 gave "+num(darkTop)+" dB at 8 kHz and "+num(darkLow)+" dB at 150 Hz");
        measured+=std::string(model?" | ":"")+modelNames[model]+": cut "+num(low,1)+"/"+num(high,1)+" dB, tone +1 "+num(brightLow,1)+"/"+num(brightTop,1)+" dB";
    }
    std::cout<<"MEASURE reverb controls low cut at 500 Hz (60 Hz / 4 kHz) and tone +1 (150 Hz / 8 kHz): "<<measured<<'\n';
    std::cout<<"PASS reverb controls low cut and tone: the lows leave the reverb with the rest kept; tone tilts it by up to 6 dB each way\n";
}
// WIDTH scales the difference between the two wet channels: 0 is mono, 2 doubles it.
void width() {
    std::string measured;
    // Bursts of 0.2 s every half second, different in each channel: the Gated Room opens on each.
    auto left=noise(3,3,7),right=noise(3,3,8);for(size_t n=0;n<left.size();++n)if(n%size_t(rate*.5)>=size_t(rate*.2))left[n]=right[n]=0;
    for(int model=0;model<modelCount;++model) {
        const auto measure=[&](float w){ReverbControls k;k.width=w;const auto wet=render(model,left,right,fixed(k));double mid=0,side=0;
            for(size_t n=size_t(rate);n<wet.left.size();++n){const double m=.5*(wet.left[n]+wet.right[n]),s=.5*(wet.left[n]-wet.right[n]);mid+=m*m;side+=s*s;}
            return std::pair<double,double>{mid,side};};
        const auto made=measure(1),mono=measure(0),wide=measure(2);
        require(made.second>made.first*1e-4,std::string(modelNames[model])+": the reverb has no difference between its channels to scale");
        require(mono.second<made.second*1e-8,std::string(modelNames[model])+": WIDTH at 0 left a difference between the wet channels");
        const double sideDb=db(wide.second)-db(made.second),midDb=db(wide.first)-db(made.first),monoMidDb=db(mono.first)-db(made.first);
        require(std::abs(sideDb-6.02)<.1 && std::abs(midDb)<.01 && std::abs(monoMidDb)<.01,std::string(modelNames[model])+": WIDTH at 2 changed the difference by "+num(sideDb)+" dB and the sum by "+num(midDb,3)+" dB");
        measured+=std::string(model?", ":"")+modelNames[model]+" "+num(sideDb)+" dB";
    }
    std::cout<<"MEASURE reverb controls width (difference of the wet channels at 2, against 1): "<<measured<<'\n';
    std::cout<<"PASS reverb controls width: 0 is mono, 2 doubles the difference between the channels, the sum is kept\n";
}
// FREEZE holds the tail and takes no new input; released, the reverb decays again.
void freeze() {
    std::string measured;
    for(int model=0;model<modelCount;++model) {
        // Noise for one second; frozen from 0.9 s to 9 s; released after.
        const auto burst=noise(14,1,11);
        const auto frozenAt=[](double from,double to){return [=](double t){ReverbControls k;k.freeze=t>=from && t<to;return k;};};
        const auto open=render(model,burst,burst,fixed({}));
        const auto held=render(model,burst,burst,frozenAt(.9,9));
        const double start=db(held.power(1.5,2.5)),end=db(held.power(8,9)),openEnd=db(open.power(8,9)),released=db(held.power(13,14));
        // Hall Prime at SIZE 0.5 decays over 3.6 s and the others faster, Void Space over 33 s.
        require(end-start>-6,std::string(modelNames[model])+": the frozen tail fell by "+num(start-end)+" dB in 6.5 s");
        require(end-start<3,std::string(modelNames[model])+": the frozen tail grew by "+num(end-start)+" dB in 6.5 s");
        if(model!=4)require(end-openEnd>20,std::string(modelNames[model])+": frozen, the tail at 8 s is only "+num(end-openEnd)+" dB over the unfrozen one");
        if(model!=4)require(released<end-20,std::string(modelNames[model])+": released, the tail fell by only "+num(end-released)+" dB in 5 s");
        // New playing while frozen is not taken in.
        auto more=burst;const auto extra=noise(14,14,12,.2f);for(size_t n=size_t(rate*3);n<size_t(rate*8);++n)more[n]=extra[n];
        const auto heldMore=render(model,more,more,frozenAt(.9,9));
        double difference=0,reference=0;for(size_t n=size_t(rate*3);n<size_t(rate*9);++n){difference=std::max(difference,double(std::abs(heldMore.left[n]-held.left[n])));reference=std::max(reference,double(std::abs(held.left[n])));}
        require(difference<reference*1e-3,std::string(modelNames[model])+": playing while frozen changed the held tail by "+num(difference/reference*100,3)+"% of its peak");
        measured+=std::string(model?" | ":"")+modelNames[model]+": held "+num(end-start,1)+" dB over 6.5 s (unfrozen "+num(openEnd-start,1)+" dB), released "+num(released-end,1)+" dB in 5 s";
    }
    std::cout<<"MEASURE reverb controls freeze: "<<measured<<'\n';
    std::cout<<"PASS reverb controls freeze: the tail is held within 6 dB over 6.5 s in every model, new playing is not taken in, and it decays again when released\n";
}
// Moving every control while playing, at their extremes, in mono and stereo: finite and bounded.
void extremes() {
    for(int channels=1;channels<=2;++channels)for(int model=0;model<modelCount;++model) {
        const auto x=noise(4,4,20+unsigned(model),.25f);
        const auto wet=render(model,x,x,[](double t){ReverbControls k;const double p=std::fmod(t*3,1.);
            k.preDelayMs=float(200*p);k.lowCutHz=float(20+480*std::fmod(t*5,1.));k.tone=float(std::sin(t*40));k.width=float(1+std::sin(t*23));k.freeze=std::fmod(t,1.)>.6;return k;},1.f,0.f,channels);
        double peak=0;for(const float v:wet.left)peak=std::max(peak,double(std::abs(v)));
        require(peak<20,std::string(modelNames[model])+": the reverb reached "+num(peak)+" with every control moving");
    }
    std::cout<<"PASS reverb controls extremes: every model stays finite and bounded in mono and stereo with every control moving and freeze switching\n";
}
// Back at the defaults the reverb is the plain one again: after the controls return, a later click gives the same reverb as one that never moved them.
void backToDefaults() {
    for(int model=0;model<modelCount;++model) {
        std::vector<float> x(size_t(rate*8),0.f);x[size_t(rate*.1)]=.5f;x[size_t(rate*6)]=.5f;
        const auto plain=render(model,x,x,fixed({}),.2f);
        const auto moved=render(model,x,x,[](double t){ReverbControls k;if(t<1){k.preDelayMs=80;k.lowCutHz=300;k.tone=.7f;k.width=1.6f;}return k;},.2f);
        double difference=0,reference=0;
        for(size_t n=size_t(rate*6);n<plain.left.size();++n){difference=std::max(difference,double(std::abs(moved.left[n]-plain.left[n])));reference=std::max(reference,double(std::abs(plain.left[n])));}
        // Void Space still carries the first click's tail, which the moved controls changed.
        require(difference<reference*(model==4?.05:1e-3),std::string(modelNames[model])+": after the controls returned to their defaults a new note's reverb differs by "+num(difference/reference*100,3)+"% of its peak");
    }
    std::cout<<"PASS reverb controls back to defaults: once the controls are back, a new note gets the plain reverb\n";
}
// The tempo shape (docs/POST_REVERB_SHAPE.md): the reverb's level follows a shape that repeats with the tempo.
void shapeLevels() {
    const auto at=[](int shape,double p){return double(reverbShapeLevel(shape,p));};
    for(int shape=0;shape<reverbShapeCount;++shape)for(double p=0;p<3;p+=.001){const double v=at(shape,p);require(v>=0 && v<=1,"A shape leaves 0 to 1");require(std::abs(v-at(shape,p-std::floor(p)))<1e-6,"A shape does not repeat");}
    for(double p=0;p<1;p+=.01)require(at(reverbShapeOff,p)==1,"Off is not level");
    require(at(reverbShapeRise,0)==0 && std::abs(at(reverbShapeRise,.5)-.5)<1e-6 && at(reverbShapeRise,.999)>.99,"Rise does not rise from nothing to full");
    require(at(reverbShapeRewind,0)==0 && at(reverbShapeRewind,.5)<.15 && at(reverbShapeRewind,.999)>.99,"Rewind does not rise late, as a decay played backwards");
    require(at(reverbShapeChop,.1)==1 && at(reverbShapeChop,.49)==1 && at(reverbShapeChop,.51)==0 && at(reverbShapeChop,.99)==0,"Chop is not open for the first half");
    require(at(reverbShapeTide,0)==0 && std::abs(at(reverbShapeTide,.5)-1)<1e-6 && std::abs(at(reverbShapeTide,.25)-.5)<1e-6,"Tide is not one rise and fall");
    require(at(reverbShapeDuck,0)==0 && at(reverbShapeDuck,.2)>.6 && at(reverbShapeDuck,.999)>.99,"Duck does not duck at the start and recover");
    for(const int shape:{reverbShapeRise,reverbShapeRewind,reverbShapeDuck})for(double p=.001;p<1;p+=.001)require(at(shape,p)>=at(shape,p-.001),"A rising shape falls");
    std::cout<<"PASS reverb shape levels: Off is level; Rise, Rewind, Chop, Tide and Duck stay within 0 to 1, repeat, and have their form\n";
}
void shapeOnTheReverb() {
    // Steady noise at 120 BPM with a length of one bar: the shape repeats every two seconds.
    const auto steady=noise(8,8,31);
    std::string measured;
    for(int model=0;model<modelCount;++model) {
        if(model==5)continue;   // the Gated Room closes on steady noise: it is covered with bursts below
        const auto with=[&](int shape,float depth=1.f,int length=2){ReverbControls k;k.shape=shape;k.shapeDepth=depth;k.shapeLength=length;return render(model,steady,steady,fixed(k));};
        const auto plain=with(reverbShapeOff);
        // Levels through one bar, against the plain reverb at the same time. render() runs half a second before the
        // playing starts, a quarter of a bar, so a bar starts at 5.5 s.
        const auto part=[&](const Wet& wet,double from,double to){return db(wet.power(5.5+2*from,5.5+2*to))-db(plain.power(5.5+2*from,5.5+2*to));};
        const auto gate=with(reverbShapeChop);
        require(std::abs(part(gate,.05,.45))<1 && part(gate,.55,.95)<-40,std::string(modelNames[model])+": Chop gave "+num(part(gate,.05,.45))+" dB in its open half and "+num(part(gate,.55,.95))+" dB in its closed half");
        const auto swell=with(reverbShapeRise);
        // A shape that ends full and starts empty falls over the 3 ms follower: the first tenth of the bar still holds a little of it.
        require(part(swell,0,.1)<-12 && std::abs(part(swell,.45,.55)-(-6.02))<1.5 && part(swell,.9,1)>-1,std::string(modelNames[model])+": Rise gave "+num(part(swell,0,.1))+", "+num(part(swell,.45,.55))+" and "+num(part(swell,.9,1))+" dB at its start, middle and end");
        const auto reverse=with(reverbShapeRewind);
        require(part(reverse,0,.1)<-12 && part(reverse,.45,.55)<-15 && part(reverse,.9,1)>-4,std::string(modelNames[model])+": Rewind gave "+num(part(reverse,0,.1))+", "+num(part(reverse,.45,.55))+" and "+num(part(reverse,.9,1))+" dB");
        const auto wave=with(reverbShapeTide);
        require(part(wave,0,.05)<-20 && part(wave,.45,.55)>-.5 && part(wave,.95,1)<-20,std::string(modelNames[model])+": Tide gave "+num(part(wave,0,.05))+", "+num(part(wave,.45,.55))+" and "+num(part(wave,.95,1))+" dB");
        const auto pump=with(reverbShapeDuck);
        require(part(pump,.004,.02)<-12 && part(pump,.5,1)>-1.5,std::string(modelNames[model])+": Duck gave "+num(part(pump,.004,.02))+" dB at its start and "+num(part(pump,.5,1))+" dB after");
        // DEPTH: at half, the Chop's closed half is 6 dB down; at none, the reverb is the plain one.
        const auto half=with(reverbShapeChop,.5f),none=with(reverbShapeChop,0.f);
        require(std::abs(part(half,.55,.95)-(-6.02))<.5,std::string(modelNames[model])+": Chop at half depth gave "+num(part(half,.55,.95))+" dB in its closed half");
        double difference=0,reference=0;for(size_t n=size_t(rate);n<plain.left.size();++n){difference=std::max(difference,double(std::abs(none.left[n]-plain.left[n])));reference=std::max(reference,double(std::abs(plain.left[n])));}
        require(difference<reference*1e-4,std::string(modelNames[model])+": a shape at no depth changed the reverb by "+num(difference/reference*100,4)+"% of its peak");
        // LENGTH: at 1/4 the Chop repeats every half second.
        const auto quarter=with(reverbShapeChop,1.f,0);
        require(std::abs(db(quarter.power(6.025,6.225))-db(plain.power(6.025,6.225)))<1 && db(quarter.power(6.275,6.475))-db(plain.power(6.275,6.475))<-40 && std::abs(db(quarter.power(6.525,6.725))-db(plain.power(6.525,6.725)))<1,
                std::string(modelNames[model])+": Chop at a length of 1/4 does not open and close every half second");
        measured+=std::string(measured.empty()?"":" | ")+modelNames[model]+": Chop "+num(part(gate,.05,.45),1)+"/"+num(part(gate,.55,.95),0)+" dB, Rise "+num(part(swell,0,.1),0)+"/"+num(part(swell,.45,.55),1)+"/"+num(part(swell,.9,1),1)+" dB";
    }
    std::cout<<"MEASURE reverb shape at 120 BPM, one bar (Chop: open / closed half; Rise: start / middle / end, against the plain reverb): "<<measured<<'\n';
    // The Gated Room, with bursts: its own gate and the shape's both apply.
    {auto bursts=noise(8,8,32);for(size_t n=0;n<bursts.size();++n)if(n%size_t(rate*.25)>=size_t(rate*.1))bursts[n]=0;
     ReverbControls k;k.shape=reverbShapeChop;const auto plain=render(5,bursts,bursts,fixed({})),gated=render(5,bursts,bursts,fixed(k));
     require(std::abs(db(gated.power(5.6,6.4))-db(plain.power(5.6,6.4)))<1 && db(gated.power(6.6,7.4))-db(plain.power(6.6,7.4))<-40,"Gated Room: the shape's gate does not apply");}
    // Locked to the host: with the host half a bar in when the playing starts, the Chop's closed half comes first.
    {const int model=0;ReverbControls k;k.shape=reverbShapeChop;
     const auto locked=render(model,steady,steady,[k](double t)mutable{k.ppq=2.+t*2.;return k;}),plain=render(model,steady,steady,fixed({}));
     require(db(locked.power(6.1,6.9))-db(plain.power(6.1,6.9))<-40 && std::abs(db(locked.power(7.1,7.9))-db(plain.power(7.1,7.9)))<1,"The shape does not follow the host's position");
     // Before the start of the song the position is negative (a count-in): the shape is locked there too, on the same bars.
     const auto before=render(model,steady,steady,[k](double t)mutable{k.ppq=2.+t*2.-32.;return k;});
     require(db(before.power(6.1,6.9))-db(plain.power(6.1,6.9))<-40 && std::abs(db(before.power(7.1,7.9))-db(plain.power(7.1,7.9)))<1,"The shape does not follow the host's position before the start of the song");}
    // Switched off again, a later note gets the plain reverb.
    for(int model=0;model<modelCount;++model) {
        std::vector<float> x(size_t(rate*8),0.f);x[size_t(rate*.1)]=.5f;x[size_t(rate*6)]=.5f;
        const auto plain=render(model,x,x,fixed({}),.2f);
        const auto moved=render(model,x,x,[](double t){ReverbControls k;if(t<1)k.shape=reverbShapeTide;return k;},.2f);
        double difference=0,reference=0;for(size_t n=size_t(rate*6);n<plain.left.size();++n){difference=std::max(difference,double(std::abs(moved.left[n]-plain.left[n])));reference=std::max(reference,double(std::abs(plain.left[n])));}
        require(difference<reference*(model==4?.05:1e-3),std::string(modelNames[model])+": after the shape was switched off a new note's reverb differs by "+num(difference/reference*100,3)+"% of its peak");
    }
    std::cout<<"PASS reverb shape on the reverb: each shape gives its level through the bar in every model; depth scales it, length sets its period, the host's position locks it, and Off returns the plain reverb\n";
}
}
// More of the tempo shape (docs/POST_REVERB_SHAPE_MORE.md): seconds instead of bars, the curve, the tone morph.
void shapeMore() {
    // CURVE: nothing at 0, the ends kept, rising with the level; hard pushes away from the middle, soft towards it.
    for(float v=0;v<=1.f;v+=.001f)require(reverbShapeCurved(v,0.f)==v,"CURVE at 0 changes a level");
    for(const float curve:{-1.f,-.4f,.4f,1.f}) {
        require(reverbShapeCurved(0.f,curve)==0.f && reverbShapeCurved(1.f,curve)==1.f && std::abs(reverbShapeCurved(.5f,curve)-.5f)<1e-6f,"CURVE moves the ends or the middle of a shape");
        for(float v=.001f;v<=1.f;v+=.001f)require(reverbShapeCurved(v,curve)>=reverbShapeCurved(v-.001f,curve),"CURVE makes a rising level fall");
        require(curve>0?reverbShapeCurved(.25f,curve)<.25f && reverbShapeCurved(.75f,curve)>.75f:reverbShapeCurved(.25f,curve)>.25f && reverbShapeCurved(.75f,curve)<.75f,"CURVE bends the wrong way");
    }
    const auto steady=noise(9,9,21);std::string measured;
    for(int model=0;model<5;++model) {
        const auto plain=render(model,steady,steady,fixed({}));
        const auto against=[&](const Wet& w,double from,double to){return db(w.power(from,to))-db(plain.power(from,to));};
        // SECONDS: a Chop one second long, whatever the tempo and the host's position. The half second render() runs first is half a pass.
        ReverbControls k;k.shape=reverbShapeChop;k.shapeInSeconds=true;k.shapeSeconds=1.f;
        const auto slow=render(model,steady,steady,[k](double){auto c=k;c.tempo=60;return c;}),fast=render(model,steady,steady,[k](double t){auto c=k;c.tempo=180;c.ppq=t*3;return c;});
        require(slow.left==fast.left && slow.right==fast.right,std::string(modelNames[model])+": a shape in seconds follows the tempo or the host's position");
        require(std::abs(against(slow,5.6,5.9))<1 && against(slow,5.1,5.4)<-40 && std::abs(against(slow,6.6,6.9))<1 && against(slow,6.1,6.4)<-40,std::string(modelNames[model])+": a Chop one second long does not open and close each second");
        // CURVE on the reverb: a hard Rise is lower than the Rise early in the bar and no lower late in it; a soft one the other way.
        ReverbControls swell;swell.shape=reverbShapeRise;auto hard=swell;hard.shapeCurve=1;auto soft=swell;soft.shapeCurve=-1;
        const auto drawn=render(model,steady,steady,fixed(swell)),harder=render(model,steady,steady,fixed(hard)),softer=render(model,steady,steady,fixed(soft));
        const double early=db(harder.power(5.8,6.0))-db(drawn.power(5.8,6.0)),earlySoft=db(softer.power(5.8,6.0))-db(drawn.power(5.8,6.0)),late=db(harder.power(7.0,7.2))-db(drawn.power(7.0,7.2));
        require(early<-6 && earlySoft>3 && late>-.5,std::string(modelNames[model])+": CURVE does not bend the Rise (hard "+num(early,1)+" dB and soft "+num(earlySoft,1)+" dB early in the bar, hard "+num(late,1)+" dB late)");
        measured+=std::string(model?" | ":"")+modelNames[model]+": hard "+num(early,1)+" dB, soft +"+num(earlySoft,1)+" dB early";
    }
    std::cout<<"MEASURE reverb shape curve (Rise, 120 BPM, one bar, against the Rise as drawn): "<<measured<<'\n';
    // MORPH: with a Chop at no depth the level stays and only the tone follows: bright in the open half, dark in the closed one.
    measured.clear();
    for(int model=0;model<5;++model) {
        // Noise in, and the reverb's level above 4 kHz and below 300 Hz: a steady tone would beat in the models that are modulated.
        ReverbControls k;k.shape=reverbShapeChop;k.shapeDepth=0;k.shapeMorph=1;auto other=k;other.shapeMorph=-1;
        const auto band=[](const Wet& w,bool top,double from,double to){const double pole=1-std::exp(-2*pi*(top?4000.:300.)/rate);double z=0,e=0;
            for(size_t n=size_t((from-.2)*rate);n<size_t(to*rate);++n){z+=pole*(w.left[n]-z);const double v=top?w.left[n]-z:z;if(n>=size_t(from*rate))e+=v*v;}return db(e);};
        const auto step=[&](bool top,const ReverbControls& c){const auto w=render(model,steady,steady,fixed(c));return band(w,top,5.8,6.3)-band(w,top,6.8,7.3);};
        const double top=step(true,k),bottom=step(false,k),topOther=step(true,other);
        require(top>4 && bottom<-4 && topOther<-4,std::string(modelNames[model])+": MORPH does not move the tone with the shape (open half against closed: above 4 kHz "+num(top,1)+" dB, below 300 Hz "+num(bottom,1)+" dB, above 4 kHz the other way "+num(topOther,1)+" dB)");
        measured+=std::string(model?" | ":"")+modelNames[model]+": above 4 kHz "+num(top,1)+" dB, below 300 Hz "+num(bottom,1)+" dB";
        // With the shape Off, MORPH, CURVE and the seconds are not there.
        ReverbControls off;off.shapeMorph=1;off.shapeCurve=1;off.shapeInSeconds=true;off.shapeSeconds=.3f;
        const auto burst=noise(3,.05,22);const auto plain=render(model,burst,burst,fixed({})),same=render(model,burst,burst,fixed(off));
        require(plain.left==same.left && plain.right==same.right,std::string(modelNames[model])+": with the shape Off its other controls changed the reverb");
    }
    std::cout<<"MEASURE reverb shape morph (Chop at no depth; open half against closed half): "<<measured<<'\n';
    std::cout<<"PASS more of the reverb shape: a length in seconds ignores the tempo and the host; CURVE bends the level and keeps its ends; MORPH moves the tone with the shape; none of them is there with the shape Off\n";
}
// Character (docs/POST_REVERB_CHARACTER.md): an older converter, fewer bits and a slow drift of pitch, on the reverb only.
void character() {
    const auto steady=noise(6,6,31);std::string measured;
    for(int model=0;model<5;++model) {
        const auto plain=render(model,steady,steady,fixed({}));
        const auto band=[](const Wet& w,double fromHz,double from,double to){const double pole=1-std::exp(-2*pi*fromHz/rate);double z=0,e=0;
            for(size_t n=size_t((from-.2)*rate);n<size_t(to*rate);++n){z+=pole*(w.left[n]-z);const double v=w.left[n]-z;if(n>=size_t(from*rate))e+=v*v;}return db(e);};
        // CONVERTER: each one takes the top off the reverb, the earliest the most, and leaves the low end.
        measured+=std::string(model?" | ":"")+modelNames[model]+":";double previous=-1e9;
        for(int converter=reverbConverterEarly;converter<reverbConverterCount;++converter) {
            ReverbControls k;k.converter=converter;const auto w=render(model,steady,steady,fixed(k));
            const double top=band(w,10000,3,5)-band(plain,10000,3,5),whole=db(w.power(3,5))-db(plain.power(3,5));
            require(top<-1 && top>previous && whole>-6,std::string(modelNames[model])+": converter "+std::to_string(converter)+" does not take the top off in order (above 10 kHz "+num(top,1)+" dB, whole band "+num(whole,1)+" dB)");
            previous=top;measured+=" "+num(top,1);
        }
        measured+=" dB above 10 kHz";
        // DIRT: the reverb moves in steps of its word length and no finer; at full it is 7 bits.
        {ReverbControls k;k.dirt=1;const auto w=render(model,steady,steady,fixed(k),.5f,.55f,1);const double step=std::pow(2.,1.-reverbDirtBits(1));
         double worst=0;for(size_t n=size_t(rate);n<w.left.size();++n){const double steps=double(w.left[n])/step;worst=std::max(worst,std::abs(steps-std::round(steps)));}
         require(worst<1e-3,std::string(modelNames[model])+": at full DIRT the reverb is not in steps of 7 bits (off a step by "+num(worst,4)+")");}
        // DRIFT: the level stays, the waveform no longer lines up, and the delay it adds stays within its range.
        {ReverbControls k;k.drift=1;const auto w=render(model,steady,steady,fixed(k));
         require(std::abs(db(w.power(3,5))-db(plain.power(3,5)))<1.5,std::string(modelNames[model])+": DRIFT changes the reverb's level by "+num(db(w.power(3,5))-db(plain.power(3,5)),1)+" dB");
         require(w.left!=plain.left,std::string(modelNames[model])+": DRIFT does nothing");}
        // All three at the defaults are not there, and a new note after they return is the plain reverb.
        {const auto burst=noise(3,.05,32);ReverbControls none;none.converter=reverbConverterOff;none.dirt=0;none.drift=0;
         const auto a=render(model,burst,burst,fixed({})),b=render(model,burst,burst,fixed(none));require(a.left==b.left && a.right==b.right,std::string(modelNames[model])+": the character at its defaults changed the reverb");
         std::vector<float> x(size_t(rate*5),0.f);{const auto first=noise(.3,.3,33),second=noise(.3,.3,34);std::copy(first.begin(),first.end(),x.begin());std::copy(second.begin(),second.end(),x.begin()+ptrdiff_t(rate*3));}
         const auto moved=render(model,x,x,[](double t){ReverbControls k;if(t<1){k.converter=reverbConverterEarly;k.dirt=1;k.drift=1;}return k;},.2f),still=render(model,x,x,fixed({}),.2f);
         double difference=0,reference=0;for(size_t n=size_t(rate*3);n<still.left.size();++n){difference=std::max(difference,double(std::abs(moved.left[n]-still.left[n])));reference=std::max(reference,double(std::abs(still.left[n])));}
         require(difference<reference*(model==4?.05:1e-3),std::string(modelNames[model])+": after the character was switched off a new note's reverb differs by "+num(difference/reference*100,3)+"% of its peak");}
    }
    std::cout<<"MEASURE reverb converter (Early, Middle, Late against the plain reverb): "<<measured<<'\n';
    // DRIFT on a tone through the plainest path: the pitch swings by the amount the delay's swing gives, and no more.
    {const auto tone=sine(8,1000);ReverbControls k;k.drift=1;const auto w=render(0,tone,tone,fixed(k));
     double lowest=1e9,highest=0;
     // periods from successive upward crossings, measured with their fractions
     std::vector<double> times;for(size_t n=size_t(rate*3)+1;n<w.left.size();++n)if(w.left[n-1]<0 && w.left[n]>=0)times.push_back(double(n-1)+double(-w.left[n-1])/double(w.left[n]-w.left[n-1]));
     for(size_t i=20;i<times.size();i+=20){const double hz=20.*rate/(times[i]-times[i-20]);lowest=std::min(lowest,hz);highest=std::max(highest,hz);}
     const double expected=2*pi*reverbDriftHz*reverbDriftSwingMs*.001*1000;   // Hz either way at 1 kHz
     require(highest-1000>expected*.5 && highest-1000<expected*1.5 && 1000-lowest>expected*.5 && 1000-lowest<expected*1.5,"DRIFT does not swing a 1 kHz tone by about "+num(expected,1)+" Hz each way (measured "+num(lowest,1)+" to "+num(highest,1)+" Hz)");
     std::cout<<"MEASURE reverb drift at full on a 1 kHz tone: "<<num(lowest,1)<<" to "<<num(highest,1)<<" Hz (expected about "<<num(expected,1)<<" Hz each way)\n";}
    // Everything moving at once, every model, mono and stereo: finite (render checks) and bounded.
    for(int model=0;model<modelCount;++model)for(const int channels:{1,2}) {
        const auto x=noise(4,2,35);const auto moved=render(model,x,x,[](double t){ReverbControls k;k.converter=int(t*3)%reverbConverterCount;k.dirt=float(.5+.5*std::sin(2*pi*1.7*t));k.drift=float(.5+.5*std::sin(2*pi*.9*t));return k;},.5f,.55f,channels);
        double peak=0;for(const float v:moved.left)peak=std::max(peak,double(std::abs(v)));require(peak<20,std::string(modelNames[model])+": moving the character made the reverb run away");
    }
    std::cout<<"PASS reverb character: each converter takes the top off in order; DIRT puts the reverb in steps of its word length; DRIFT swings the pitch and keeps the level; at the defaults none is there; moving them stays bounded\n";
}
// Shimmer (docs/POST_REVERB_SHIMMER.md): the reverb hears a copy of the note moved by an interval, and part of that again.
// The level of the reverb within 30 Hz of one frequency, summed over the bins of the window. A granular shifter does
// not put a steady tone on one frequency: it spreads it over lines one grain's rate apart, around where it belongs.
double partial(const Wet& w,double hz,double from,double to,double either=30) {
    const size_t a=size_t(from*rate),b=size_t(to*rate);const double length=double(b-a),bin=rate/length;double power=0;
    for(double f=hz-either;f<=hz+either;f+=bin) {
        double re=0,im=0;const double step=2*pi*f/rate,cs=std::cos(step),sn=std::sin(step);double c=1,d=0;
        for(size_t n=a;n<b;++n){re+=w.left[n]*c;im+=w.left[n]*d;const double next=c*cs-d*sn;d=c*sn+d*cs;c=next;}
        power+=4*(re*re+im*im)/(length*length);
    }
    return db(power);
}
void shimmer() {
    const auto note=sine(6,440);std::string measured;
    for(int model=0;model<5;++model) {
        const auto plain=render(model,note,note,fixed({}));
        measured+=std::string(model?" | ":"")+modelNames[model]+":";
        const double targets[reverbShimmerIntervalCount]{880,660,220};
        for(int interval=0;interval<reverbShimmerIntervalCount;++interval) {
            ReverbControls k;k.shimmer=1;k.shimmerInterval=interval;const auto w=render(model,note,note,fixed(k));
            const double moved=partial(w,targets[interval],3,5),without=partial(plain,targets[interval],3,5),root=partial(plain,440,3,5);
            require(moved>without+30 && moved>root-20,std::string(modelNames[model])+": SHIMMER does not put the note at "+num(targets[interval],0)+" Hz into the reverb ("+num(moved,1)+" dB, "+num(without,1)+" dB without it, the note itself "+num(root,1)+" dB)");
            measured+=" "+num(moved-root,1);
            // Part of the shifted sound is shifted again: an octave up puts two octaves up in as well, lower.
            if(interval==0){const double twice=partial(w,1760,3,5);require(twice>partial(plain,1760,3,5)+20 && twice<moved,std::string(modelNames[model])+": the shimmer does not stack a second octave under the first");}
        }
        measured+=" dB against the note";
        // With noise, where one frequency's place in the reverb does not decide the level: the shimmer adds to the reverb, within bounds.
        {const auto hiss=noise(6,6,45);ReverbControls k;k.shimmer=1;const double rise=db(render(model,hiss,hiss,fixed(k)).power(3,5))-db(render(model,hiss,hiss,fixed({})).power(3,5));
         require(rise>.5 && rise<9,std::string(modelNames[model])+": SHIMMER at full changes the level of a noise reverb by "+num(rise,1)+" dB");measured+=", noise +"+num(rise,1)+" dB";}
        // Half the amount is less of it.
        {ReverbControls k;k.shimmer=1;auto half=k;half.shimmer=.5f;require(partial(render(model,note,note,fixed(half)),880,3,5)<partial(render(model,note,note,fixed(k)),880,3,5)-3,std::string(modelNames[model])+": half the SHIMMER is not less of it");}
        // At no amount it is not there, whatever the interval, and a new note after it returns is the plain reverb.
        {const auto burst=noise(3,.05,41);ReverbControls none;none.shimmerInterval=2;
         const auto a=render(model,burst,burst,fixed({})),b=render(model,burst,burst,fixed(none));require(a.left==b.left && a.right==b.right,std::string(modelNames[model])+": the shimmer at no amount changed the reverb");
         std::vector<float> x(size_t(rate*6),0.f);{const auto first=noise(.3,.3,42),second=noise(.3,.3,43);std::copy(first.begin(),first.end(),x.begin());std::copy(second.begin(),second.end(),x.begin()+ptrdiff_t(rate*4));}
         // DECAY at one second in both, so the first note's tail, which the shimmer did change, is gone before the second note.
         ReverbControls brief;brief.decaySeconds=1;const auto moved=render(model,x,x,[](double t){ReverbControls k;k.decaySeconds=1;if(t<1)k.shimmer=1;return k;},.2f),still=render(model,x,x,fixed(brief),.2f);
         double difference=0,reference=0;for(size_t n=size_t(rate*4);n<still.left.size();++n){difference=std::max(difference,double(std::abs(moved.left[n]-still.left[n])));reference=std::max(reference,double(std::abs(still.left[n])));}
         require(difference<reference*(model==4?.05:1e-3),std::string(modelNames[model])+": after the shimmer was switched off a new note's reverb differs by "+num(difference/reference*100,3)+"% of its peak");}
    }
    std::cout<<"MEASURE reverb shimmer at full (octave up, fifth up, octave down; the moved note against the note itself in the plain reverb): "<<measured<<'\n';
    // Moving the amount and the interval under loud noise, every model, mono and stereo, frozen as well: finite (render checks) and bounded.
    for(int model=0;model<modelCount;++model)for(const int channels:{1,2}) {
        const auto x=noise(5,3,44,.5f);const auto moved=render(model,x,x,[](double t){ReverbControls k;k.shimmer=float(.5+.5*std::sin(2*pi*1.3*t));k.shimmerInterval=int(t*2)%reverbShimmerIntervalCount;k.freeze=t>3.5;return k;},.9f,.1f,channels);
        double peak=0;for(const float v:moved.left)peak=std::max(peak,double(std::abs(v)));require(peak<50,std::string(modelNames[model])+": the shimmer made the reverb run away (peak "+num(peak,1)+")");
    }
    std::cout<<"PASS reverb shimmer: the note appears at the interval in every model, and again an octave on; the amount scales it; at no amount it is not there; moving it under loud noise stays bounded\n";
}
// Key (docs/POST_REVERB_KEY.md): the reverb rings on the notes of a key and is quiet between them.
void key() {
    // The scales: seven notes or five to the octave, the root always among them, the same in every octave.
    for(int scale=0;scale<reverbKeyScaleCount;++scale)for(int root=0;root<12;++root) {
        int held=0;for(int note=60;note<72;++note)held+=reverbKeyHolds(scale,root,note);
        require(held==(scale<3?7:5) && reverbKeyHolds(scale,root,root+60) && reverbKeyHolds(scale,root,root+48),"A scale does not hold its notes");
        for(int note=reverbKeyLowestNote;note+12<=reverbKeyHighestNote;++note)require(reverbKeyHolds(scale,root,note)==reverbKeyHolds(scale,root,note+12),"A scale differs between octaves");
    }
    require(std::abs(reverbKeyHz(69,0)-440)<1e-9 && std::abs(reverbKeyHz(69,50)-440*std::pow(2.,50./1200.))<1e-9 && reverbKeyQ(1)>reverbKeyQ(0)*50,"The key's pitch or ring is not as documented");
    const auto hiss=noise(8,8,51);std::string measured;
    const double a4=440,asharp4=440*std::pow(2.,1./12.),csharp5=440*std::pow(2.,4./12.),c5=440*std::pow(2.,3./12.);
    for(int model=0;model<5;++model) {
        const auto plain=render(model,hiss,hiss,fixed({}));
        const auto at=[](const Wet& w,double hz){return partial(w,hz,4,7,4);};
        // A major at full: A and C sharp ring, A sharp and C between them do not.
        ReverbControls k;k.keyAmount=1;k.keyRoot=9;k.keyScale=0;k.keyRing=.8f;const auto major=render(model,hiss,hiss,fixed(k));   // RING at 0.8: a note is well clear of the semitone beside it
        const double in=.5*((at(major,a4)-at(plain,a4))+(at(major,csharp5)-at(plain,csharp5))),out=.5*((at(major,asharp4)-at(plain,asharp4))+(at(major,c5)-at(plain,c5)));
        require(in-out>12,std::string(modelNames[model])+": the key does not ring on its notes and stay quiet between them (on the notes "+num(in,1)+" dB, between them "+num(out,1)+" dB, against the plain reverb)");
        // From here each level is taken against the plain reverb at the same frequency: a reverb has peaks of its own.
        const auto over=[&](const Wet& w,double hz){return at(w,hz)-at(plain,hz);};
        // A minor instead: C rings now, C sharp does not. A sharp as the root: A sharp rings, B does not.
        auto minor=k;minor.keyScale=1;const auto m=render(model,hiss,hiss,fixed(minor));require(over(m,c5)-over(m,csharp5)>12,std::string(modelNames[model])+": the scale does not choose the notes");
        auto moved=k;moved.keyRoot=10;const auto r=render(model,hiss,hiss,fixed(moved));const double b4=440*std::pow(2.,2./12.);   // in A major B rings and A sharp does not; in A sharp major it is the other way round
        require(over(r,asharp4)-over(r,b4)>12 && over(major,b4)-over(major,asharp4)>12,std::string(modelNames[model])+": the root does not move the key");
        // TUNE +50 cents: the A is a quarter tone up.
        auto sharp=k;sharp.keyTuneCents=50;const auto t=render(model,hiss,hiss,fixed(sharp));const double quarter=440*std::pow(2.,50./1200.);
        require(over(t,quarter)-over(t,a4)>6 && over(major,a4)-over(major,quarter)>6,std::string(modelNames[model])+": TUNE does not move the notes");
        // RING: narrow leaves less between the notes than broad.
        auto broad=k;broad.keyRing=0;auto narrow=k;narrow.keyRing=1;const auto b=render(model,hiss,hiss,fixed(broad)),n=render(model,hiss,hiss,fixed(narrow));
        require((over(n,a4)-over(n,asharp4))>(over(b,a4)-over(b,asharp4))+6,std::string(modelNames[model])+": RING does not narrow the notes");
        // Half the amount is between the plain reverb and the keyed one; the level stays within bounds.
        auto half=k;half.keyAmount=.5f;const auto h=render(model,hiss,hiss,fixed(half));
        require(over(h,asharp4)>over(major,asharp4)+1 && over(h,asharp4)<-1,std::string(modelNames[model])+": half the key is not between none and all of it (between the notes, against the plain reverb: half "+num(over(h,asharp4),1)+" dB, all "+num(over(major,asharp4),1)+" dB)");
        const double level=db(major.power(4,7))-db(plain.power(4,7));require(std::abs(level)<6,std::string(modelNames[model])+": the key at full changes the reverb's level by "+num(level,1)+" dB");
        measured+=std::string(model?" | ":"")+modelNames[model]+": on the notes "+num(in,1)+", between "+num(out,1)+", level "+num(level,1)+" dB";
        // At no amount it is not there, whatever the rest says, and a new note after it returns is the plain reverb.
        {const auto burst=noise(3,.05,52);ReverbControls none;none.keyRoot=7;none.keyScale=3;none.keyTuneCents=-40;none.keyRing=1;
         const auto x=render(model,burst,burst,fixed({})),y=render(model,burst,burst,fixed(none));require(x.left==y.left && x.right==y.right,std::string(modelNames[model])+": the key at no amount changed the reverb");
         std::vector<float> in2(size_t(rate*6),0.f);{const auto first=noise(.3,.3,53),second=noise(.3,.3,54);std::copy(first.begin(),first.end(),in2.begin());std::copy(second.begin(),second.end(),in2.begin()+ptrdiff_t(rate*4));}
         ReverbControls brief;brief.decaySeconds=1;const auto was=render(model,in2,in2,[](double time){ReverbControls c;c.decaySeconds=1;if(time<1){c.keyAmount=1;c.keyRing=1;}return c;},.2f),still=render(model,in2,in2,fixed(brief),.2f);
         double difference=0,reference=0;for(size_t i=size_t(rate*4);i<still.left.size();++i){difference=std::max(difference,double(std::abs(was.left[i]-still.left[i])));reference=std::max(reference,double(std::abs(still.left[i])));}
         require(difference<reference*(model==4?.05:1e-3),std::string(modelNames[model])+": after the key was switched off a new note's reverb differs by "+num(difference/reference*100,3)+"% of its peak");}
    }
    std::cout<<"MEASURE reverb key (A major at full, RING 0.8, against the plain reverb): "<<measured<<'\n';
    // Every control moving under loud noise, every model, mono and stereo: finite (render checks) and bounded.
    for(int model=0;model<modelCount;++model)for(const int channels:{1,2}) {
        const auto x=noise(5,3,55,.5f);const auto moved=render(model,x,x,[](double t){ReverbControls k;k.keyAmount=float(.5+.5*std::sin(2*pi*1.1*t));k.keyRoot=int(t*5)%12;k.keyScale=int(t*3)%reverbKeyScaleCount;k.keyTuneCents=float(50*std::sin(2*pi*.7*t));k.keyRing=float(.5+.5*std::sin(2*pi*.4*t));return k;},.9f,.1f,channels);
        double peak=0;for(const float v:moved.left)peak=std::max(peak,double(std::abs(v)));require(peak<100,std::string(modelNames[model])+": moving the key made the reverb run away (peak "+num(peak,1)+")");
    }
    std::cout<<"PASS reverb key: the reverb rings on the notes of the key and not between them; the root, the scale and TUNE move them; RING narrows them; the amount crosses to it; at no amount it is not there; moving it stays bounded\n";
}
// A drawn shape (docs/POST_REVERB_DRAW.md): sixteen levels through the pass, in place of the chosen shape.
void drawn() {
    std::array<float,16> steps{};for(int i=0;i<16;++i)steps[size_t(i)]=float(i)/15.f;
    for(int i=0;i<16;++i)for(const double within:{.001,.5,.999})require(reverbShapeDrawnLevel(steps,(double(i)+within)/16.)==steps[size_t(i)] && reverbShapeDrawnLevel(steps,3.+(double(i)+within)/16.)==steps[size_t(i)],"A drawn step is not held through its sixteenth, or does not repeat");
    {std::array<float,16> wild{};wild[0]=-1;wild[1]=2;require(reverbShapeDrawnLevel(wild,0.01)==0 && reverbShapeDrawnLevel(wild,1.5/16.)==1,"A drawn step leaves 0 to 1");}
    const auto steady=noise(9,9,61);std::string measured;
    for(int model=0;model<5;++model) {
        const auto plain=render(model,steady,steady,fixed({}));
        // Eight full steps and eight empty ones are the Chop, sample for sample, whatever TYPE says.
        ReverbControls chop;chop.shape=reverbShapeChop;ReverbControls draw;draw.shapeDrawn=true;draw.shape=reverbShapeTide;for(int i=8;i<16;++i)draw.shapeSteps[size_t(i)]=0;
        const auto a=render(model,steady,steady,fixed(chop)),b=render(model,steady,steady,fixed(draw));
        require(a.left==b.left && a.right==b.right,std::string(modelNames[model])+": eight steps on and eight off are not the Chop");
        // A staircase: each quarter of the bar at its level. The bar starts at 5.5 s (render() runs half a second first, a quarter of the bar).
        ReverbControls stairs;stairs.shapeDrawn=true;const float levels[4]{1.f,.5f,.25f,.125f};for(int i=0;i<16;++i)stairs.shapeSteps[size_t(i)]=levels[i/4];
        const auto w=render(model,steady,steady,fixed(stairs));std::string row;
        for(int quarter=0;quarter<4;++quarter){const double from=5.5+.5*quarter+.1,to=5.5+.5*quarter+.4,got=db(w.power(from,to))-db(plain.power(from,to)),want=20*std::log10(double(levels[quarter]));
            require(std::abs(got-want)<1,std::string(modelNames[model])+": a drawn level of "+num(levels[quarter],3)+" gives "+num(got,1)+" dB, not "+num(want,1)+" dB");row+=(quarter?" / ":"")+num(got,1);}
        measured+=std::string(model?" | ":"")+modelNames[model]+": "+row+" dB";
        // DEPTH scales it; with the switch off the steps are not there; drawn at full on every step leaves the reverb as it is.
        auto shallow=stairs;shallow.shapeDepth=.5f;const auto s=render(model,steady,steady,fixed(shallow));const double half=db(s.power(7.1,7.4))-db(plain.power(7.1,7.4));
        require(std::abs(half-20*std::log10(1-.5*(1-.125)))<1,std::string(modelNames[model])+": DEPTH does not scale a drawn shape");
        const auto burst=noise(3,.05,62);ReverbControls off=stairs;off.shapeDrawn=false;const auto x=render(model,burst,burst,fixed({})),y=render(model,burst,burst,fixed(off));
        require(x.left==y.left && x.right==y.right,std::string(modelNames[model])+": the steps changed the reverb with the drawn shape off");
        ReverbControls all;all.shapeDrawn=true;const auto f=render(model,burst,burst,fixed(all));double d=0,e=0;for(size_t n=0;n<x.left.size();++n){d=std::max(d,double(std::abs(f.left[n]-x.left[n])));e=std::max(e,double(std::abs(x.left[n])));}
        require(d<e*1e-4,std::string(modelNames[model])+": a drawn shape at full on every step changed the reverb");
    }
    std::cout<<"MEASURE reverb drawn shape (steps at 1, 0.5, 0.25 and 0.125 by quarters of the bar, against the plain reverb; expected 0.0 / -6.0 / -12.0 / -18.1 dB): "<<measured<<'\n';
    std::cout<<"PASS reverb drawn shape: each step is held through its sixteenth; eight on and eight off are the Chop; a drawn level is the reverb's level; DEPTH scales it; off, the steps are not there\n";
}
// The key from MIDI (docs/POST_REVERB_KEY_MIDI.md): the notes played ring, in place of the root and scale.
void keyFromMidi() {
    // The notes played, as the processor keeps them.
    {ReverbKeyNotes notes;require(notes.mask==0,"Notes before any was played");notes.noteOn(57);notes.noteOn(61);require(notes.mask==((1<<9)|(1<<1)),"The notes played are not kept");
     notes.noteOff(57);notes.noteOff(61);require(notes.mask==((1<<9)|(1<<1)) && notes.holding==0,"The notes are forgotten when let go");
     notes.noteOn(60);require(notes.mask==1,"A note with none held does not start the set again");notes.noteOn(72);require(notes.mask==1 && notes.holding==2,"An octave of a held note changes the set");
     notes.noteOff(60);notes.noteOn(67);require(notes.mask==(1|(1<<7)),"A note added while one is held does not join the set");notes.noteOn(67);notes.noteOff(67);notes.noteOff(72);require(notes.holding==0,"A note counted twice is still held");
     notes.noteOn(200);notes.noteOff(-1);notes.allOff();require(notes.holding==0 && notes.mask==(1|(1<<7)),"Notes out of range or all-notes-off change the set");}
    // Each MIDI channel holds its own notes.
    {ReverbKeyNotes notes;notes.noteOn(60,1);notes.noteOn(60,2);require(notes.holding==2 && notes.mask==1,"The same note on two channels is not held twice");
     notes.noteOff(60,1);require(notes.holding==1,"A note let go on one channel is let go on the other");
     notes.noteOn(64,1);require(notes.mask==(1|(1<<4)),"A note played while another channel still holds one starts the set again");
     notes.noteOff(60,3);notes.noteOff(64,2);require(notes.holding==2,"A note-off on a channel that does not hold the note lets it go");
     notes.noteOn(67,5);notes.allOff(1);require(notes.holding==2 && notes.mask==(1|(1<<4)|(1<<7)),"All-notes-off on one channel lets go another channel's notes, or changes the set");
     notes.noteOn(62,1);require(notes.mask==(1|(1<<4)|(1<<7)|(1<<2)),"A note played after one channel's all-notes-off starts the set again while others are held");
     notes.allOff(2);notes.allOff(5);notes.noteOff(62,1);require(notes.holding==0,"The channels' notes are not all let go");
     notes.noteOn(69,16);require(notes.mask==(1<<9) && notes.holding==1,"A note with none held on any channel does not start the set again");
     notes.noteOn(70,0);notes.noteOn(70,17);notes.noteOff(69,0);notes.allOff(0);notes.allOff(17);require(notes.holding==1 && notes.mask==(1<<9),"A channel out of range changes the notes");
     notes.clear();require(notes.holding==0 && notes.mask==0,"Clear does not forget the notes");}
    // The level's allowance for overlap is what it was for scales of seven and five, falls with RING, and grows with the notes to the octave.
    {const double seven[6]{6.5,5.1,3.67,2.3,1.15,.4},five[6]{5.07,3.73,2.35,1.16,.35,0.};
     for(int i=0;i<6;++i)require(std::abs(reverbKeyOverlap(7,float(i)/10)-seven[i])<1e-6 && std::abs(reverbKeyOverlap(5,float(i)/10)-five[i])<1e-6,"The overlap allowance for a scale changed");
     for(int n=1;n<12;++n)for(float ring=0;ring<=1.f;ring+=.05f)require(reverbKeyOverlap(n+1,ring)>=reverbKeyOverlap(n,ring)-.05 && reverbKeyOverlap(n,ring)>=reverbKeyOverlap(n,ring+.05f)-1e-9 && reverbKeyOverlap(n,ring)>=0,"The overlap allowance does not grow with the notes (to a twentieth of a decibel, the table's rounding) or fall with RING");}
    const auto hiss=noise(8,8,71);std::string measured;
    const double a4=440,asharp4=440*std::pow(2.,1./12.),b4=440*std::pow(2.,2./12.),csharp5=440*std::pow(2.,4./12.),e5=440*std::pow(2.,7./12.);
    for(int model=0;model<5;++model) {
        const auto plain=render(model,hiss,hiss,fixed({}));const auto over=[&](const Wet& w,double hz){return partial(w,hz,4,7,4)-partial(plain,hz,4,7,4);};
        // A, C sharp and E played: they ring; B, in the scale set (A major) but not played, does not, and neither does A sharp.
        ReverbControls k;k.keyAmount=1;k.keyRoot=9;k.keyScale=0;k.keyRing=.8f;k.keyFromMidi=true;k.keyNotes=(1<<9)|(1<<1)|(1<<4);
        const auto triad=render(model,hiss,hiss,fixed(k));const double in=(over(triad,a4)+over(triad,csharp5)+over(triad,e5))/3,out=.5*(over(triad,b4)+over(triad,asharp4));
        require(in-out>12,std::string(modelNames[model])+": the notes played do not ring in place of the scale (played "+num(in,1)+" dB, not played "+num(out,1)+" dB, against the plain reverb)");
        // The root and scale are not read then; with no note played yet they are, sample for sample; with the switch off the notes are not read.
        auto other=k;other.keyRoot=3;other.keyScale=2;const auto same=render(model,hiss,hiss,fixed(other));require(same.left==triad.left && same.right==triad.right,std::string(modelNames[model])+": the root and scale act while the key comes from MIDI");
        auto none=k;none.keyNotes=0;auto scale=k;scale.keyFromMidi=false;auto off=k;off.keyFromMidi=false;off.keyNotes=0xfff;
        const auto a=render(model,hiss,hiss,fixed(none)),b=render(model,hiss,hiss,fixed(scale)),c=render(model,hiss,hiss,fixed(off));
        require(a.left==b.left && a.right==b.right && c.left==b.left,std::string(modelNames[model])+": the key from MIDI is not the root and scale before a note, or reads notes while off");
        // One note, and all twelve: the level stays within bounds.
        std::string levels;for(const int notes:{1<<9,(1<<9)|(1<<1)|(1<<4),0xfff}){auto set=k;set.keyNotes=notes;const double level=db(render(model,hiss,hiss,fixed(set)).power(4,7))-db(plain.power(4,7));
            require(std::abs(level)<7,std::string(modelNames[model])+": the key from MIDI changes the reverb's level by "+num(level,1)+" dB");levels+=(levels.empty()?"":" / ")+num(level,1);}
        measured+=std::string(model?" | ":"")+modelNames[model]+": played "+num(in,1)+", not played "+num(out,1)+", level "+levels+" dB";
    }
    std::cout<<"MEASURE reverb key from MIDI (A, C sharp, E; RING 0.8; against the plain reverb; level for one note / the triad / all twelve): "<<measured<<'\n';
    // The notes changing under loud noise, every model, mono and stereo: finite (render checks) and bounded.
    for(int model=0;model<modelCount;++model)for(const int channels:{1,2}) {
        const auto x=noise(4,3,72,.5f);const auto moved=render(model,x,x,[](double t){ReverbControls k;k.keyAmount=1;k.keyFromMidi=true;k.keyNotes=(int(t*9)*37)&0xfff;k.keyRing=1;return k;},.9f,.1f,channels);
        double peak=0;for(const float v:moved.left)peak=std::max(peak,double(std::abs(v)));require(peak<100,std::string(modelNames[model])+": changing the notes made the reverb run away (peak "+num(peak,1)+")");
    }
    std::cout<<"PASS reverb key from MIDI: the notes played ring and the scale's other notes do not; the root and scale are not read then; before a note, and off, the key is its root and scale; the level holds for one note to twelve\n";
}
// Finding the key (docs/POST_REVERB_KEY_AUTO.md): from chords in a key, the finder names it.
// Chords of three notes, each a fundamental with four overtones falling away, half a second apiece.
std::vector<float> chords(std::initializer_list<std::array<int,3>> progression,int repeats,float level=.1f) {
    std::vector<float> x;const size_t each=size_t(rate*.5);
    for(int r=0;r<repeats;++r)for(const auto& chord:progression) {
        const size_t start=x.size();x.resize(start+each,0.f);
        for(const int note:chord){const double hz=440.*std::pow(2.,(note-69)/12.);for(int h=1;h<=5;++h)for(size_t n=0;n<each;++n){const double t=double(n)/rate;x[start+n]+=float(level/h*std::sin(2*pi*hz*h*t)*std::exp(-3.*t)*std::min(1.,t/.005));}}
    }
    return x;
}
int findKey(const std::vector<float>& x){ReverbKeyFinder finder;finder.prepare(rate);for(const float v:x)finder.push(v);return finder.key();}
void keyAuto() {
    const char* const names[12]{"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
    // The profiles: a set of energies that is a key's own profile is matched to that key.
    for(int key=0;key<24;++key){double energy[12];const double* profile=key<12?ReverbKeyFinder::major:ReverbKeyFinder::minor;for(int i=0;i<12;++i)energy[i]=profile[(i-key%12+12)%12];double margin=0;
        require(ReverbKeyFinder::match(energy,margin)==key && margin>.05,"A key's own profile is not matched to it");}
    {double flat[12];for(double& v:flat)v=1;double margin=1;require(ReverbKeyFinder::match(flat,margin)<0,"Equal energy on every note is matched to a key");}
    // I, IV, V, I in every major key and i, iv, V, i in every minor one, eight seconds of each: the finder names the key.
    int right=0;std::string wrong;
    for(int root=0;root<12;++root)for(int minor=0;minor<2;++minor) {
        const int tonic=48+root,third=minor?3:4;
        const auto x=chords({{{tonic,tonic+third,tonic+7}},{{tonic+5,tonic+5+third,tonic+12}},{{tonic+7,tonic+11,tonic+14}},{{tonic,tonic+third,tonic+7}}},4);
        const int found=findKey(x);if(found==root+12*minor)++right;else wrong+=std::string(wrong.empty()?"":", ")+names[root]+(minor?" minor":" major")+" as "+(found<0?std::string("none"):std::string(names[found%12])+(found>=12?" minor":" major"));
    }
    require(right==24,"The key was found in "+std::to_string(right)+" of 24 progressions ("+wrong+")");
    // The lowest octave of a bass, A0 to G sharp 1, by its fundamentals alone (sines, no overtones): the tonic, the fourth and
    // the fifth of every key, eight seconds; the finder hears them and names a key with those three notes in it.
    {int heard=0;std::string missed;
     for(int root=0;root<12;++root){
        std::vector<float> x(size_t(rate*8),0.f);const size_t each=size_t(rate*.5);const int degrees[4]{0,5,7,0};
        for(size_t step=0;step*each<x.size();++step){const int note=21+(root+degrees[step%4]+3)%12;   // 21 is A: pitch class 9
            const double hz=440.*std::pow(2.,(note-69)/12.);for(size_t n=0;n<each;++n){const double t=double(n)/rate;x[step*each+n]=float(.2*std::sin(2*pi*hz*t)*std::min(1.,t/.01)*std::min(1.,(double(each-n)/rate)/.01));}}
        const int found=findKey(x);
        // The key found holds the three notes played: its tonic is the root, the fourth or the fifth.
        const bool ok=found>=0 && (found%12==root || found%12==(root+5)%12 || found%12==(root+7)%12);
        if(ok)++heard;else missed+=std::string(missed.empty()?"":", ")+names[root]+" as "+(found<0?std::string("none"):std::string(names[found%12])+(found>=12?" minor":" major"));
     }
     require(heard==12,"Low bass fundamentals gave a key in "+std::to_string(heard)+" of 12 roots ("+missed+")");
     std::cout<<"MEASURE reverb key found from fundamentals between A0 and G sharp 1 alone: "<<heard<<" of 12 roots\n";}
    // Nothing is found from silence, from under a second of playing, or from noise that favours no note; and silence after playing keeps the key.
    require(findKey(std::vector<float>(size_t(rate*6),0.f))<0,"A key was found in silence");
    {const auto brief=chords({{{57,61,64}}},1);require(findKey(brief)<0,"A key was found from half a second of playing");}
    {auto x=chords({{{57,61,64}},{{62,66,69}},{{64,68,71}},{{57,61,64}}},4);const int before=findKey(x);x.resize(x.size()+size_t(rate*10),0.f);require(before==9 && findKey(x)==9,"The key is lost in the silence after playing");}
    // A change of key is followed: eight seconds of A major, then twelve of C minor.
    {auto x=chords({{{57,61,64}},{{62,66,69}},{{64,68,71}},{{57,61,64}}},4);const auto then=chords({{{48,51,55}},{{53,56,60}},{{55,59,62}},{{48,51,55}}},6);x.insert(x.end(),then.begin(),then.end());
     require(findKey(x)==12,"A change of key from A major to C minor is not followed in twelve seconds");}
    // At other sample rates the finder is tuned the same.
    for(const double other:{44100.,96000.}){ReverbKeyFinder finder;finder.prepare(other);const size_t each=size_t(other*.5);
        for(int r=0;r<4;++r)for(const auto& chord:std::initializer_list<std::array<int,3>>{{{57,61,64}},{{62,66,69}},{{64,68,71}},{{57,61,64}}})for(size_t n=0;n<each;++n){const double t=double(n)/other;double v=0;for(const int note:chord)v+=.1*std::sin(2*pi*440.*std::pow(2.,(note-69)/12.)*t)*std::exp(-3.*t);finder.push(float(v));}
        require(finder.key()==9,"A major is not found at "+num(other,0)+" Hz");}
    // On the reverb: with AUTO the resonators ring in the key found, not in the root and scale set; before a key is found they ring in those; off, AUTO is not there.
    const auto progression=chords({{{57,61,64}},{{62,66,69}},{{64,68,71}},{{57,61,64}}},5);   // ten seconds in A major
    for(int model=0;model<5;++model) {
        ReverbControls set;set.keyAmount=1;set.keyRing=.8f;set.keyRoot=3;set.keyScale=1;   // D sharp minor is set
        auto found=set;found.keyAuto=true;ReverbControls a;a.keyAmount=1;a.keyRing=.8f;a.keyRoot=9;a.keyScale=0;   // A major, set by hand
        const auto w=render(model,progression,progression,fixed(found)),hand=render(model,progression,progression,fixed(a)),other=render(model,progression,progression,fixed(set));
        // After the key is found (within four seconds here) the reverb is the one of A major set by hand, and not the one of D sharp minor.
        double same=0,different=0,reference=0;for(size_t n=size_t(rate*7);n<w.left.size();++n){same=std::max(same,double(std::abs(w.left[n]-hand.left[n])));different=std::max(different,double(std::abs(w.left[n]-other.left[n])));reference=std::max(reference,double(std::abs(hand.left[n])));}
        require(same<reference*.02 && different>reference*.1,std::string(modelNames[model])+": with AUTO the reverb is not that of the key found (from A major set by hand "+num(same/reference*100,2)+"% of its peak, from the key set "+num(different/reference*100,1)+"%)");
        // In the first half second no key is found yet: the reverb is the one of the root and scale set, sample for sample.
        bool early=true;for(size_t n=0;n<size_t(rate*.4);++n)early=early && w.left[n]==other.left[n];require(early,std::string(modelNames[model])+": before a key is found AUTO does not use the root and scale set");
        // With no key amount AUTO changes nothing.
        ReverbControls idle;idle.keyAuto=true;const auto burst=noise(3,.05,81);const auto x=render(model,burst,burst,fixed({})),y=render(model,burst,burst,fixed(idle));
        require(x.left==y.left && x.right==y.right,std::string(modelNames[model])+": AUTO changed the reverb with no key amount");
    }
    std::cout<<"PASS reverb key found from the playing: all 24 major and minor progressions named; nothing found in silence, in half a second or in equal energy; the key kept through silence and a change of key followed; on the reverb the key found is the one that rings\n";
}
// DECAY (docs/POST_REVERB_DECAY.md): the time the reverb takes to fall 60 dB, whatever SIZE is.
// Measured below 300 Hz, where DAMPING does not shorten the tail, from the backward-integrated decay after a
// 50 ms burst of noise, fitted from -5 to -25 dB.
double decayTime(const Wet& wet) {
    const double pole=1-std::exp(-2*pi*300/rate);double low=0;std::vector<double> back(wet.left.size());
    for(size_t n=0;n<wet.left.size();++n){low+=pole*(wet.left[n]-low);back[n]=low*low;}
    const size_t start=size_t(.1*rate);double sum=0;for(size_t n=back.size();n-->start;){sum+=back[n];back[n]=sum;}
    double at5=-1;for(size_t n=start;n<back.size();++n){const double level=db(back[n]/back[start]);if(at5<0 && level<=-5)at5=double(n)/rate;if(level<=-25)return (double(n)/rate-at5)*3;}
    return -1;
}
void decay() {
    std::string measured;
    for(int model=0;model<5;++model) {
        measured+=std::string(model?" | ":"")+modelNames[model]+":";
        for(const float seconds:{.5f,2.f,6.f}) {
            const auto burst=noise(double(seconds)*2.5+2,.05,11);ReverbControls k;k.decaySeconds=seconds;
            const double small=decayTime(render(model,burst,burst,fixed(k),.2f)),large=decayTime(render(model,burst,burst,fixed(k),.8f));
            require(small>0 && large>0,std::string(modelNames[model])+": the reverb did not fall 25 dB in the time rendered at DECAY "+num(seconds,1)+" s");
            require(std::abs(small/seconds-1)<.2 && std::abs(large/seconds-1)<.2,std::string(modelNames[model])+": DECAY "+num(seconds,1)+" s measured "+num(small)+" s at a small SIZE and "+num(large)+" s at a large one");
            measured+=" "+num(seconds,1)+" s -> "+num(small)+" / "+num(large)+" s";
        }
        // Below its minimum DECAY is not there: the render is the one SIZE alone gives, sample for sample.
        const auto burst=noise(3,.05,12);ReverbControls under;under.decaySeconds=reverbDecayMinSeconds*.99f;
        const auto plain=render(model,burst,burst,fixed({})),same=render(model,burst,burst,fixed(under));
        require(plain.left==same.left && plain.right==same.right,std::string(modelNames[model])+": DECAY below its minimum changed the reverb");
        // And SIZE alone still sets the decay then.
        const double shortTail=decayTime(render(model,noise(30,.05,13),noise(30,.05,13),fixed({}),.1f)),longTail=decayTime(render(model,noise(30,.05,13),noise(30,.05,13),fixed({}),.9f));
        require(shortTail>0 && longTail>shortTail*1.2,std::string(modelNames[model])+": without DECAY, SIZE no longer sets the decay");
    }
    std::cout<<"MEASURE reverb decay (set -> measured below 300 Hz at SIZE 0.2 / 0.8): "<<measured<<'\n';
    // The Gated Room: its gate stays open for the decay time. Bursts a second long, three seconds apart.
    {std::vector<float> bursts(size_t(rate*9),0.f);std::mt19937 rng{14};std::normal_distribution<float> g(0,.1f);for(int burst=0;burst<3;++burst)for(size_t n=0;n<size_t(rate*.05);++n)bursts[size_t(rate*3*burst)+n]=g(rng);
     ReverbControls k;k.decaySeconds=1.5f;const auto timed=render(5,bursts,bursts,fixed(k));
     const double open=db(timed.power(3.9,4.4)),closed=db(timed.power(4.7,5.2));
     require(open>-90 && closed<open-40,"Gated Room: the gate does not stay open for the DECAY time (level "+num(open,1)+" dB before it ends, "+num(closed,1)+" dB after)");}
    // Moving DECAY while a tail rings, every model, mono and stereo: finite (render checks) and bounded.
    for(int model=0;model<modelCount;++model)for(const int channels:{1,2}) {
        const auto x=noise(6,3,15);const auto moved=render(model,x,x,[](double t){ReverbControls k;k.decaySeconds=float(10+10*std::sin(2*pi*1.3*t));return k;},.5f,.55f,channels);
        double peak=0;for(const float v:moved.left)peak=std::max(peak,double(std::abs(v)));
        require(peak<20,std::string(modelNames[model])+": moving DECAY made the reverb run away (peak "+num(peak,1)+")");
    }
    std::cout<<"PASS reverb decay: the set time is the measured one in the five decaying models whatever SIZE is; the Gated Room's gate follows it; below its minimum the render is unchanged; moving it stays bounded\n";
}
int main(int argc,char** argv) {
    try {
        const std::string only=argc>1?argv[1]:"";
        if(only.empty() || only=="--pre-delay")preDelay();
        if(only.empty() || only=="--tone")lowCutAndTone();
        if(only.empty() || only=="--width")width();
        if(only.empty() || only=="--freeze")freeze();
        if(only.empty() || only=="--extremes")extremes();
        if(only.empty() || only=="--defaults")backToDefaults();
        if(only.empty() || only=="--shape"){shapeLevels();shapeOnTheReverb();}
        if(only.empty() || only=="--decay")decay();
        if(only.empty() || only=="--shape-more")shapeMore();
        if(only.empty() || only=="--character")character();
        if(only.empty() || only=="--shimmer")shimmer();
        if(only.empty() || only=="--key")key();
        if(only.empty() || only=="--drawn")drawn();
        if(only.empty() || only=="--key-midi")keyFromMidi();
        if(only.empty() || only=="--key-auto")keyAuto();
        return 0;
    } catch(const std::exception& e) {std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
