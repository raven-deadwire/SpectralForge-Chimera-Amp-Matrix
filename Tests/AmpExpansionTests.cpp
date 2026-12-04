// Measurements for the six appended heads (models 31-36) on the native engine:
// Twinstone, Sovereign 20, Railspike, Skybolt, Atelier 100 and Weald 50.
// These check that each documented panel function does what the panel says.
// They are not a match to any hardware: every coefficient is authored.
#include "AmpNativeDSP.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using namespace spectralforge;
constexpr double pi=3.14159265358979323846;
constexpr double rate=48000;
void require(bool yes,const std::string& message){if(!yes)throw std::runtime_error(message);}
void set(AmpNativeState& s,std::string_view key,float value){const int i=ampNativeControlIndex(s.model,key);require(i>=0,"Unknown control "+std::string(key));s.values[(size_t)i]=value;}
AmpNativeState with(AmpNativeState s,std::string_view key,float value){set(s,key,value);return s;}
template<class Input> std::vector<float> render(const AmpNativeState& state,int count,Input input) {
    AmpNativeDSP dsp;dsp.prepare(rate);dsp.set(state);dsp.reset();std::vector<float> out((size_t)count);
    for(int n=0;n<count;++n){const float x=input(n);out[(size_t)n]=dsp.tick(x,0);const float other=dsp.tick(x,1);
        require(std::isfinite(out[(size_t)n])&&std::abs(out[(size_t)n])<8.f&&std::isfinite(other),"A head produced a non-finite or extreme sample");}
    return out;
}
auto sine(double hz,double amplitude){return [=](int n){return float(amplitude*std::sin(2*pi*hz*n/rate));};}
int window(const std::vector<float>& v,double hz,int from){return int(std::round(int((v.size()-size_t(from))*hz/rate)*rate/hz))-1;}
double tone(const std::vector<float>& v,double hz,int from,int length=0) {
    if(length<=0)length=window(v,hz,from);double re=0,im=0;
    for(int n=0;n<length;++n){const double w=2*pi*hz*n/rate;re+=v[size_t(from+n)]*std::cos(w);im+=v[size_t(from+n)]*std::sin(w);}
    return 2*std::sqrt(re*re+im*im)/length;
}
double db(double v){return 20*std::log10(std::max(v,1.e-30));}
double rms(const std::vector<float>& v,int from,int to){double s=0;for(int n=from;n<to;++n)s+=double(v[size_t(n)])*v[size_t(n)];return std::sqrt(s/(to-from));}
// Small-signal gain in dB at one frequency, and harmonic distortion of a played level.
double gainAt(const AmpNativeState& s,double hz,double amplitude=1.e-3){const auto out=render(s,int(rate),sine(hz,amplitude));return db(tone(out,hz,int(rate/2))/amplitude);}
double thd(const AmpNativeState& s,double hz,double amplitude) {
    const auto v=render(s,int(rate),sine(hz,amplitude));const int from=int(rate/2),length=window(v,hz,from);
    double h=0;for(int k=2;k<=7;++k){if(k*hz>rate*.45)break;h+=std::pow(tone(v,k*hz,from,length),2);}
    return db(std::sqrt(h)/tone(v,hz,from,length));
}
double level(const AmpNativeState& s,double hz,double amplitude){const auto v=render(s,int(rate),sine(hz,amplitude));return db(rms(v,int(rate/2),int(rate)));}
// Energy left one quarter-second after a half-second note stops, re the note.
double tail(const AmpNativeState& s) {
    const auto v=render(s,int(rate*1.25),[](int n){return n<int(rate/2)?float(.1*std::sin(2*pi*440*n/rate)):0.f;});
    return db(rms(v,int(rate*.75),int(rate*1.25))/rms(v,int(rate*.25),int(rate*.5)));
}
// Depth of a slow level change: highest over lowest 10 ms level in the last second.
double wobble(const AmpNativeState& s) {
    const auto v=render(s,int(rate*2),sine(440,.05));double lo=1e9,hi=0;
    for(int from=int(rate);from+480<=int(rate*2);from+=480){const double r=rms(v,from,from+480);lo=std::min(lo,r);hi=std::max(hi,r);}
    return db(hi/lo);
}
void silent(int model) {
    const auto& panel=ampNativePanel(model);
    for(int channel=0;channel<int(panel.channels.size());++channel){auto s=defaultAmpNativeState(model);s.channel=channel;
        const auto v=render(s,24000,[](int){return 0.f;});require(rms(v,0,24000)<1.e-6,"A head makes sound from silence");}
}

void twinstone() {
    constexpr int model=31;const auto base=defaultAmpNativeState(model);silent(model);
    const double clean=thd(base,440,.1);
    const double fet=gainAt(with(with(base,"hw.fet",1),"hw.fet_gain",1),1000)-gainAt(base,1000);
    const double fetOff=gainAt(with(base,"hw.fet_gain",1),1000)-gainAt(base,1000);
    std::cout<<"MEASURE Twinstone 440 Hz at 0.1 THD "<<clean<<" dB; FET with FET GAIN max "<<fet<<" dB at 1 kHz; FET GAIN with FET off "<<fetOff<<" dB\n";
    require(clean<-30,"Twinstone is not clean at its default setting");
    require(std::abs(fet-12)<1 && std::abs(fetOff)<.01,"FET GAIN is not a 12 dB input stage that only works with FET on");
    // Tone stack and BYPASS: the three tone knobs stop working, the switches keep working, level rises.
    const auto bypass=with(base,"hw.bypass",1);
    const double bass=gainAt(with(base,"hw.bass",1),90)-gainAt(with(base,"hw.bass",0),90);
    const double bypassedBass=gainAt(with(bypass,"hw.bass",1),90)-gainAt(with(bypass,"hw.bass",0),90);
    const double bypassedTreble=gainAt(with(bypass,"hw.treble",1),6000)-gainAt(with(bypass,"hw.treble",0),6000);
    const double lift=gainAt(bypass,1000)-gainAt(base,1000);
    const double bypassedDeep=gainAt(with(bypass,"hw.deep",1),60)-gainAt(bypass,60),bypassedMid=gainAt(with(bypass,"hw.mid",1),800)-gainAt(bypass,800);
    const double bypassedBright=gainAt(with(with(bypass,"hw.bright",1),"hw.gain",.25f),6000)-gainAt(with(bypass,"hw.gain",.25f),6000);
    std::cout<<"MEASURE Twinstone BASS span at 90 Hz "<<bass<<" dB; with BYPASS: BASS "<<bypassedBass<<" dB, TREBLE "<<bypassedTreble<<" dB, level "<<lift<<" dB, DEEP "<<bypassedDeep<<" dB, MID "<<bypassedMid<<" dB, BRIGHT "<<bypassedBright<<" dB\n";
    require(bass>9,"Twinstone BASS has too little range");
    require(std::abs(bypassedBass)<.01 && std::abs(bypassedTreble)<.01,"BYPASS leaves a tone knob in circuit");
    require(std::abs(lift-6)<.5,"BYPASS does not return the stack's 6 dB");
    require(bypassedDeep>2 && bypassedMid>2 && bypassedBright>2,"BYPASS disabled the Bright, Mid or Deep switch");
    // GAIN STRUCTURE: MIDDLE has the most gain; DOWN is scooped with slightly less than UP. EQ2 has more gain than EQ1.
    const double up=gainAt(base,1000),middle=gainAt(with(base,"hw.gain_structure",1),1000),down=gainAt(with(base,"hw.gain_structure",2),1000);
    const auto scoop=[&](const AmpNativeState& s){return gainAt(s,480)-.5*(gainAt(s,100)+gainAt(s,3000));};
    const double scoopUp=scoop(base),scoopDown=scoop(with(base,"hw.gain_structure",2));
    const double eq2=gainAt(with(base,"hw.eq",1),1000)-up;
    std::cout<<"MEASURE Twinstone GAIN STRUCTURE at 1 kHz re UP: MIDDLE "<<middle-up<<" dB, DOWN "<<down-up<<" dB; 480 Hz re 100 Hz/3 kHz: UP "<<scoopUp<<" dB, DOWN "<<scoopDown<<" dB; EQ2 re EQ1 "<<eq2<<" dB\n";
    require(middle>up+3 && down<up-.5 && down>up-4,"GAIN STRUCTURE positions are not most gain / standard / slightly less");
    require(scoopDown<scoopUp-3,"GAIN STRUCTURE DOWN is not scooped");
    require(eq2>2,"EQ2 does not have more gain than EQ1");
    // CONTOUR: flat at noon; one way more highs and fewer lows, the other way the reverse.
    const auto contour=[&](float v,double hz){return gainAt(with(base,"hw.contour",v),hz)-gainAt(base,hz);};
    std::cout<<"MEASURE Twinstone CONTOUR re noon: max at 8 kHz "<<contour(1,8000)<<" dB, at 60 Hz "<<contour(1,60)<<" dB; min at 8 kHz "<<contour(0,8000)<<" dB, at 60 Hz "<<contour(0,60)<<" dB\n";
    require(contour(1,8000)>4 && contour(1,60)<-4 && contour(0,8000)<-4 && contour(0,60)>4,"CONTOUR does not tilt both ways around noon");
    // Reverb: SEND and RETURN both have to be up for a tail.
    const double wet=tail(with(with(base,"hw.reverb_send",1),"hw.reverb_return",1)),noSend=tail(with(base,"hw.reverb_send",0)),noReturn=tail(with(base,"hw.reverb_return",0));
    std::cout<<"MEASURE Twinstone tail 250 ms after a note: SEND and RETURN max "<<wet<<" dB; SEND 0 "<<noSend<<" dB; RETURN 0 "<<noReturn<<" dB\n";
    require(wet>-45 && noSend<-70 && noReturn<-70,"Reverb SEND or RETURN does not gate the reverb");
    // POWER LOW: less output and more compression when driven.
    const auto hot=with(with(base,"hw.gain",.9f),"hw.master",.9f);
    const double high=level(hot,220,.3),low=level(with(hot,"hw.power",1),220,.3);
    std::cout<<"MEASURE Twinstone driven output: HIGH "<<high<<" dBFS, LOW "<<low<<" dBFS\n";
    require(low<high-1.5,"POWER LOW is not quieter than HIGH");
    std::cout<<"PASS Twinstone FET input, tone stack and bypass, gain structure, EQ select, contour, reverb send/return, power\n";
}

void sovereign() {
    constexpr int model=32;auto rhythm=defaultAmpNativeState(model);rhythm.channel=0;auto lead=rhythm;lead.channel=1;silent(model);
    const double rhythmTHD=thd(rhythm,220,.1),leadTHD=thd(lead,220,.1);
    const double scoop=gainAt(rhythm,500)-.5*(gainAt(rhythm,100)+gainAt(rhythm,3000));
    std::cout<<"MEASURE Sovereign 20 220 Hz at 0.1 THD: RHYTHM "<<rhythmTHD<<" dB, LEAD "<<leadTHD<<" dB; RHYTHM 500 Hz re 100 Hz/3 kHz "<<scoop<<" dB\n";
    require(rhythmTHD<-30 && leadTHD>rhythmTHD+12,"Rhythm is not the clean channel or Lead does not break up sooner");
    require(scoop<-2,"Rhythm lacks its scooped mids");
    const double bite=gainAt(with(lead,"hw.lead.mid_bite",1),800,1.e-4)-gainAt(with(lead,"hw.lead.mid_bite",0),800,1.e-4);
    const double biteTHD=thd(with(lead,"hw.lead.mid_bite",1),220,.05)-thd(with(lead,"hw.lead.mid_bite",0),220,.05);
    const double toneSpan=gainAt(with(lead,"hw.lead.tone",1),6000,1.e-4)-gainAt(with(lead,"hw.lead.tone",0),6000,1.e-4);
    std::cout<<"MEASURE Sovereign 20 MID-BITE at 800 Hz "<<bite<<" dB, THD change "<<biteTHD<<" dB; LEAD TONE span at 6 kHz "<<toneSpan<<" dB\n";
    require(bite>10 && biteTHD>3,"MID-BITE does not add mids and gain");
    require(toneSpan>12,"Lead TONE has too little range");
    // Attenuator: full is -36 dB; Rhythm can bypass it; HF COMP lifts the top with attenuation only.
    const auto cut=[&](AmpNativeState s,double hz){return gainAt(with(s,"hw.attenuation",1),hz)-gainAt(s,hz);};
    const double full=cut(lead,1000),half=gainAt(with(lead,"hw.attenuation",.5f),1000)-gainAt(lead,1000);
    const double bypassed=cut(with(rhythm,"hw.rhythm_bypass",1),1000),leadWithBypass=cut(with(lead,"hw.rhythm_bypass",1),1000);
    const auto comp=with(lead,"hw.hf_comp",1);
    const double compHigh=(gainAt(with(comp,"hw.attenuation",1),10000)-gainAt(with(lead,"hw.attenuation",1),10000)),compOff=gainAt(comp,10000)-gainAt(lead,10000);
    std::cout<<"MEASURE Sovereign 20 ATTENUATION at 1 kHz: full "<<full<<" dB, half "<<half<<" dB; RHYTHM BYPASS on Rhythm "<<bypassed<<" dB, on Lead "<<leadWithBypass<<" dB; HF COMP at 10 kHz: full attenuation "<<compHigh<<" dB, none "<<compOff<<" dB\n";
    require(std::abs(full+36)<.3 && std::abs(half+18)<.3,"ATTENUATION is not 0 to -36 dB");
    require(std::abs(bypassed)<.01 && std::abs(leadWithBypass+36)<.3,"RHYTHM BYPASS does not bypass the attenuator on Rhythm only");
    require(compHigh>4 && compHigh<6.5 && std::abs(compOff)<.01,"HF COMP does not follow the attenuation");
    const double still=wobble(rhythm),moving=wobble(with(rhythm,"hw.depth",1)),verb=tail(with(rhythm,"hw.reverb",1)),dry=tail(with(rhythm,"hw.reverb",0));
    std::cout<<"MEASURE Sovereign 20 tremolo level swing: DEPTH 0 "<<still<<" dB, DEPTH max "<<moving<<" dB; reverb tail: max "<<verb<<" dB, 0 "<<dry<<" dB\n";
    require(still<.5 && moving>8,"Tremolo DEPTH does not set the level swing");
    require(verb>-45 && dry<-70,"REVERB does not set the tail");
    std::cout<<"PASS Sovereign 20 channels, Mid-Bite, Tone, attenuator with bypass and HF Comp, tremolo, reverb\n";
}

void railspike() {
    constexpr int model=33;const auto base=defaultAmpNativeState(model);silent(model);
    require(ampNativeControlIndex(model,"hw.master")<0,"Railspike gained a master volume");
    const double low=thd(with(base,"hw.volume",.15f),220,.1),high=thd(with(base,"hw.volume",1),220,.1);
    const double soft=thd(base,220,.01),hard=thd(base,220,.3);
    std::cout<<"MEASURE Railspike 220 Hz THD: VOLUME 0.15 "<<low<<" dB, VOLUME max "<<high<<" dB; default VOLUME played at 0.01 "<<soft<<" dB, at 0.3 "<<hard<<" dB\n";
    require(low<-25 && high>-12,"VOLUME does not take Railspike from clean to overdrive");
    require(hard>soft+15,"Railspike does not clean up when played softly");
    const auto quiet=with(base,"hw.volume",.1f);
    for(const auto [key,hz]:{std::pair{"hw.bass",80.},std::pair{"hw.middle",700.},std::pair{"hw.treble",6000.},std::pair{"hw.presence",8000.}}) {
        const double span=gainAt(with(quiet,key,1),hz,1.e-4)-gainAt(with(quiet,key,0),hz,1.e-4);
        std::cout<<"MEASURE Railspike "<<key<<" span at "<<hz<<" Hz: "<<span<<" dB\n";
        require(span>10,"A Railspike tone control has too little range");
    }
    std::cout<<"PASS Railspike no master, volume drive, touch response, tone controls\n";
}

void skybolt() {
    constexpr int model=34;const auto base=defaultAmpNativeState(model);silent(model);
    require(ampNativePanel(model).controls.size()==3,"Skybolt is not Volume, Tone and the power switch");
    const auto quiet=with(base,"hw.volume",.1f);
    const double dark=gainAt(with(quiet,"hw.tone",0),5000,1.e-4)-gainAt(with(quiet,"hw.tone",1),5000,1.e-4),lowKept=gainAt(with(quiet,"hw.tone",0),200,1.e-4)-gainAt(with(quiet,"hw.tone",1),200,1.e-4);
    const double low=thd(with(base,"hw.volume",.15f),110,.1),high=thd(with(base,"hw.volume",1),110,.1);
    std::cout<<"MEASURE Skybolt TONE min re max: 5 kHz "<<dark<<" dB, 200 Hz "<<lowKept<<" dB; 110 Hz THD VOLUME 0.15 "<<low<<" dB, max "<<high<<" dB\n";
    require(dark<-12 && std::abs(lowKept)<1,"TONE is not a treble cut");
    require(low<-22 && high>-12,"VOLUME does not take Skybolt from clean to overdrive");
    // POWER: the lower settings give less output and sag more under a driven note.
    const auto hot=with(base,"hw.volume",.85f);double out[3],drive[3];
    for(int power=0;power<3;++power){const auto s=with(hot,"hw.power",float(power));out[power]=level(s,110,.3);drive[power]=thd(s,110,.3);}
    std::cout<<"MEASURE Skybolt driven 110 Hz at 0.3: 35 W "<<out[0]<<" dBFS THD "<<drive[0]<<" dB; 45 W "<<out[1]<<" dBFS THD "<<drive[1]<<" dB; 60 W "<<out[2]<<" dBFS THD "<<drive[2]<<" dB\n";
    require(out[0]<out[1]-.5 && out[1]<out[2]-.5,"POWER settings are not in order of output");
    require(drive[0]>drive[2],"The lowest POWER setting does not distort more than the highest");
    std::cout<<"PASS Skybolt volume drive, treble-cut tone, three power settings\n";
}

void atelier() {
    constexpr int model=35;auto one=defaultAmpNativeState(model);one.channel=0;auto two=one;two.channel=1;silent(model);
    const double cleanTHD=thd(one,220,.05),leadTHD=thd(two,220,.05);
    std::cout<<"MEASURE Atelier 100 220 Hz at 0.05 THD: CHANNEL 1 "<<cleanTHD<<" dB, CHANNEL 2 "<<leadTHD<<" dB\n";
    require(cleanTHD<-25 && leadTHD>cleanTHD+18,"Channel 1 is not the cleaner channel");
    const double boost=gainAt(with(two,"hw.ch2.boost",1),900,1.e-5)-gainAt(two,900,1.e-5);
    const double presence=gainAt(with(one,"hw.presence",1),8000)-gainAt(with(one,"hw.presence",0),8000);
    const double bright=gainAt(with(with(one,"hw.ch1.bright",1),"hw.ch1.gain",.2f),6000)-gainAt(with(one,"hw.ch1.gain",.2f),6000);
    const double brightFull=gainAt(with(with(one,"hw.ch1.bright",1),"hw.ch1.gain",1),6000)-gainAt(with(one,"hw.ch1.gain",1),6000);
    std::cout<<"MEASURE Atelier 100 BOOST at 900 Hz "<<boost<<" dB; PRESENCE span at 8 kHz "<<presence<<" dB; CHANNEL 1 BRIGHT at 6 kHz: GAIN 0.2 "<<bright<<" dB, GAIN max "<<brightFull<<" dB\n";
    require(boost>6,"Channel 2 BOOST adds too little gain");
    require(presence>10,"PRESENCE has too little range");
    require(bright>3 && std::abs(brightFull)<.2,"Channel 1 BRIGHT does not fade out as Gain rises");
    // Each channel's own controls do nothing on the other channel.
    for(const char* key:{"hw.ch2.gain","hw.ch2.treble","hw.ch2.level","hw.ch2.boost"})
        require(std::abs(gainAt(with(one,key,1),1000)-gainAt(with(one,key,0),1000))<.01,"A channel 2 control acts on channel 1");
    const double level1=gainAt(with(one,"hw.ch1.level",1),1000)-gainAt(with(one,"hw.ch1.level",.5f),1000);
    std::cout<<"MEASURE Atelier 100 CHANNEL 1 LEVEL max re noon "<<level1<<" dB\n";
    require(std::abs(level1-12.04)<.3,"LEVEL is not the channel's output volume");
    std::cout<<"PASS Atelier 100 two channels, boost, bright, presence, channel isolation\n";
}

void weald() {
    constexpr int model=36;const auto base=defaultAmpNativeState(model);silent(model);
    const auto mild=with(with(base,"hw.gain",.3f),"hw.overdrive",.3f);
    const double lowTHD=thd(mild,220,.02),gainTHD=thd(with(mild,"hw.gain",1),220,.02),overdriveTHD=thd(with(mild,"hw.overdrive",1),220,.02);
    std::cout<<"MEASURE Weald 50 220 Hz at 0.02 THD: GAIN 0.3 and OVERDRIVE 0.3 "<<lowTHD<<" dB; GAIN max "<<gainTHD<<" dB; OVERDRIVE max "<<overdriveTHD<<" dB\n";
    require(gainTHD>lowTHD+10 && overdriveTHD>lowTHD+10,"GAIN and OVERDRIVE are not two drive controls");
    // MASTER select: the unselected Master does nothing; the two differ by their volume law.
    const auto masters=with(with(base,"hw.master1",.3f),"hw.master2",.8f);
    const double step=gainAt(with(masters,"hw.master_select",1),1000,1.e-5)-gainAt(masters,1000,1.e-5);
    const double idle=gainAt(with(masters,"hw.master2",0),1000,1.e-5)-gainAt(masters,1000,1.e-5);
    std::cout<<"MEASURE Weald 50 MASTER 2 (0.8) re MASTER 1 (0.3) "<<step<<" dB; MASTER 2 moved while MASTER 1 is selected "<<idle<<" dB\n";
    require(std::abs(step-40*std::log10(.8/.3))<.5 && std::abs(idle)<.01,"MASTER select does not switch between the two masters");
    const double presence=gainAt(with(base,"hw.presence",1),8000,1.e-5)-gainAt(with(base,"hw.presence",0),8000,1.e-5);
    const double resonance=gainAt(with(base,"hw.resonance",1),85,1.e-5)-gainAt(with(base,"hw.resonance",0),85,1.e-5);
    const double volume=gainAt(with(base,"hw.volume",1),1000,1.e-5)-gainAt(with(base,"hw.volume",.5f),1000,1.e-5);
    std::cout<<"MEASURE Weald 50 PRESENCE span at 8 kHz "<<presence<<" dB; RESONANCE span at 85 Hz "<<resonance<<" dB; VOLUME max re noon "<<volume<<" dB\n";
    require(presence>10 && resonance>10,"PRESENCE or RESONANCE has too little range");
    require(std::abs(volume-12.04)<.3,"VOLUME is not the channel volume");
    require(level(with(base,"hw.overdrive",0),220,.1)<-100,"OVERDRIVE at zero does not close the second gain stage");
    std::cout<<"PASS Weald 50 gain and overdrive, two masters, presence, resonance\n";
}
}

int main() {
    try {twinstone();sovereign();railspike();skybolt();atelier();weald();}
    catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}
    return 0;
}
