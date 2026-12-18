// A file IR plays at the same level at every session rate (Source/CabIRLevel.h).
#include "IRLibrary.h"
#include <cmath>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <vector>
using namespace spectralforge;
namespace {
void require(bool ok,const std::string& message){if(!ok)throw std::runtime_error(message);}
constexpr double pi=3.14159265358979323846;
// Five steady tones inside every tested rate's band; the same sound at each rate.
float tone(double t) {
    double v=0;
    for(const double f:{110.,440.,1000.,2500.,5000.})v+=std::sin(2*pi*f*t);
    return float(.05*v);
}
template<typename Process> std::vector<float> play(double rate,Process&& process) {
    const int block=256,blocks=int(rate*1.5)/block;
    juce::AudioBuffer<float> buffer(2,block);
    std::vector<float> out;
    for(int b=0;b<blocks;++b) {
        for(int n=0;n<block;++n){const float v=tone((double(b)*block+n)/rate);buffer.setSample(0,n,v);buffer.setSample(1,n,v);}
        process(buffer);
        if(double(b)*block>=rate*.5)for(int n=0;n<block;++n)out.push_back(buffer.getSample(0,n)); // The IR's tail has filled.
    }
    return out;
}
double levelDb(const std::vector<float>& x) {
    double sum=0;for(const float v:x)sum+=double(v)*v;
    return 10*std::log10(std::max(1e-30,sum/double(std::max<size_t>(1,x.size()))));
}
std::vector<float> withKernel(const juce::AudioBuffer<float>& ir,double irRate,double rate,bool preserveLevel=false) {
    Cab::Kernel kernel(juce::AudioBuffer<float>(ir),irRate,{rate,256,2},3,1,0,{},preserveLevel);
    return play(rate,[&](juce::AudioBuffer<float>& b){kernel.process(b);});
}
// The rule before: the convolution normalises the IR as resampled to the session's rate.
std::vector<float> withJuceNormalise(const juce::AudioBuffer<float>& ir,double irRate,double rate) {
    juce::dsp::Convolution convolution;
    convolution.loadImpulseResponse(juce::AudioBuffer<float>(ir),irRate,juce::dsp::Convolution::Stereo::yes,
        juce::dsp::Convolution::Trim::no,juce::dsp::Convolution::Normalise::yes);
    convolution.prepare({rate,256,2});
    return play(rate,[&](juce::AudioBuffer<float>& b){juce::dsp::AudioBlock<float> block(b);convolution.process(juce::dsp::ProcessContextReplacing<float>(block));});
}
struct Named {std::string name;juce::AudioBuffer<float> samples;double rate;};
// A loaded IR that is not one of ours: a decaying, band-limited burst, in stereo with
// a quieter second channel, at a rate above the reference.
Named synthetic(double rate) {
    const int n=int(rate*.08);
    juce::AudioBuffer<float> b(2,n);
    juce::Random random(20261218);
    double low=0;
    for(int i=0;i<n;++i) {
        const double white=random.nextDouble()*2-1;
        low+=(white-low)*(1-std::exp(-2*pi*4000/rate)); // One pole at 4 kHz.
        const float v=float(3.*low*std::exp(-double(i)/(rate*.012)));
        b.setSample(0,i,v);b.setSample(1,i,.5f*v);
    }
    return {"loaded stereo IR recorded at "+std::to_string(int(rate))+" Hz",std::move(b),rate};
}
}
int main(){try{
    const juce::ScopedJuceInitialiser_GUI juce;
    std::vector<Named> irs;
    const char* names[]{"factory V30 / SM57","factory Jensen / SM57"};
    for(int i=0;i<2;++i){const auto asset=IRLibrary::factoryIR(i);require(asset!=nullptr,"Factory IR missing");irs.push_back({names[i],asset->samples,asset->rate});}
    irs.push_back(synthetic(96000));irs.push_back(synthetic(44100));
    const double rates[]{44100,48000,88200,96000,192000};
    std::cout<<std::fixed<<std::setprecision(2);
    double worst=0,worstBefore=0;
    for(const auto& ir:irs) {
        const auto reference=withKernel(ir.samples,ir.rate,48000);
        const double referenceDb=levelDb(reference);
        require(referenceDb>-80 && referenceDb<20,ir.name+": no output at 48 kHz");
        // 48 kHz is the reference: the level a session at that rate always had.
        const auto before48=withJuceNormalise(ir.samples,ir.rate,48000);
        require(before48.size()==reference.size(),ir.name+": lengths differ at 48 kHz");
        double peak=0,difference=0;
        for(size_t n=0;n<reference.size();++n){peak=std::max(peak,double(std::abs(before48[n])));difference=std::max(difference,double(std::abs(before48[n]-reference[n])));}
        require(peak>0 && difference<=peak*1e-4,ir.name+": the output at 48 kHz moved (difference "+std::to_string(difference/peak)+" of the peak)");
        std::cout<<"MEASURE "<<ir.name<<" ("<<int(ir.rate)<<" Hz file), level against 48 kHz:";
        for(const double rate:rates) {
            const double now=levelDb(withKernel(ir.samples,ir.rate,rate))-referenceDb;
            const double before=levelDb(withJuceNormalise(ir.samples,ir.rate,rate))-levelDb(before48);
            std::cout<<"  "<<rate/1000<<" kHz "<<std::showpos<<now<<" dB (before "<<before<<")"<<std::noshowpos;
            worst=std::max(worst,std::abs(now));worstBefore=std::max(worstBefore,std::abs(before));
            require(std::abs(now)<=.15,ir.name+" at "+std::to_string(int(rate))+" Hz is "+std::to_string(now)+" dB from its level at 48 kHz");
        }
        std::cout<<"; 48 kHz output differs from the earlier rule by "<<std::scientific<<difference/peak<<std::fixed<<" of its peak\n";
    }
    require(worstBefore>2.5,"the earlier rule no longer shows the difference this test is about");
    // A cabinet response exported by the plug-in keeps its own level (Normalise::no): not touched here.
    {
        const auto& ir=irs[0];
        juce::dsp::Convolution convolution;
        convolution.loadImpulseResponse(juce::AudioBuffer<float>(ir.samples),ir.rate,juce::dsp::Convolution::Stereo::yes,
            juce::dsp::Convolution::Trim::no,juce::dsp::Convolution::Normalise::no);
        convolution.prepare({48000,256,2});
        const auto plain=play(48000,[&](juce::AudioBuffer<float>& b){juce::dsp::AudioBlock<float> block(b);convolution.process(juce::dsp::ProcessContextReplacing<float>(block));});
        const auto kept=withKernel(ir.samples,ir.rate,48000,true);
        double difference=0;for(size_t n=0;n<plain.size();++n)difference=std::max(difference,double(std::abs(plain[n]-kept[n])));
        require(difference==0,"an exported cabinet response's level changed");
    }
    // Silence and a one-sample IR do not divide by zero.
    {
        juce::AudioBuffer<float> silent(1,64);silent.clear();
        require(cabIRScale(silent,44100)==1.f,"a silent IR is scaled");
        require(std::isfinite(levelDb(withKernel(silent,44100,96000))),"a silent IR gives a non-finite output");
        juce::AudioBuffer<float> one(1,1);one.setSample(0,0,1.f);
        require(std::isfinite(cabIRScale(one,48000)) && std::abs(cabIRScale(one,48000)-.125f)<1e-6f,"a one-sample IR at 48 kHz is not 0.125");
        require(cabIRScale(one,0)==1.f,"an unusable rate is scaled");
    }
    std::cout<<"PASS file IRs play within "<<worst<<" dB of their 48 kHz level at 44.1, 88.2, 96 and 192 kHz (up to "<<worstBefore
             <<" dB before); 48 kHz output unchanged; exported cabinet responses untouched; silent and one-sample IRs safe\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}}
