#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <algorithm>
#include <cmath>

namespace spectralforge {
// A file IR (factory or loaded) is level-normalised, so that IRs recorded at
// different levels play alike. juce::dsp::Convolution's Normalise::yes does that
// on the IR as resampled to the session's rate: 0.125 / sqrt(sum of squares).
// That sum grows with the number of samples, so the same IR came out
// sqrt(rate) louder: +3.0 dB at 96 kHz and -0.6 dB at 44.1 kHz against 48 kHz.
//
// The level is therefore fixed once, at this reference rate, and carried to
// the session's rate by the ratio of the two rates (a resampled IR has
// rate / reference times as many samples of the same height, and the
// convolution adds them all; juce::dsp::Convolution divides by that when it
// is not asked to normalise). At 48 kHz nothing changes.
inline constexpr double cabIRReferenceRate=48000.;

// The IR as juce::dsp::Convolution resamples it (juce_Convolution.cpp,
// resampleImpulseResponse), so that the reference level is the one a 48 kHz
// session has always had.
inline juce::AudioBuffer<float> cabIRResampled(const juce::AudioBuffer<float>& ir,double irRate,double rate) {
    if(juce::approximatelyEqual(irRate,rate))return ir;
    const double ratio=irRate/rate;
    juce::AudioBuffer<float> original(ir);
    juce::MemoryAudioSource memory(original,false);
    juce::ResamplingAudioSource resampling(&memory,false,ir.getNumChannels());
    const int size=juce::roundToInt(juce::jmax(1.0,ir.getNumSamples()/ratio));
    resampling.setResamplingRatio(ratio);
    resampling.prepareToPlay(size,irRate);
    juce::AudioBuffer<float> result(ir.getNumChannels(),size);
    resampling.getNextAudioBlock({&result,0,size});
    return result;
}

// What to multiply the IR's own samples by before the convolution resamples
// them without normalising. With Normalise::no the convolution itself applies
// IR rate / session rate, so this does not depend on the session's rate:
// 0.125 / sqrt(energy at 48 kHz) * 48000 / IR rate. Silent or unusable: 1.
inline float cabIRScale(const juce::AudioBuffer<float>& ir,double irRate) {
    if(ir.getNumChannels()<1 || ir.getNumSamples()<1 || !(irRate>0) || !std::isfinite(irRate))return 1.f;
    const auto reference=cabIRResampled(ir,irRate,cabIRReferenceRate);
    float energy=0.f; // As JUCE: the loudest channel, summed in float.
    for(int c=0;c<reference.getNumChannels();++c) {
        float sum=0.f;
        const float* data=reference.getReadPointer(c);
        for(int n=0;n<reference.getNumSamples();++n)sum+=data[n]*data[n];
        energy=std::max(energy,sum);
    }
    if(!(energy>=1e-8f) || !std::isfinite(energy))return 1.f;
    return float(double(.125f/std::sqrt(energy))*cabIRReferenceRate/irRate);
}
}
