#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

namespace spectralforge {
// Post-cabinet channel trims are independent of a head's MASTER and the
// legacy Level control. Unity preserves both old signal paths on recall.
inline constexpr int mixerParameterVersion=58, mixerParameterCount=3;
inline juce::String mixerTrimID(int lane) {return "rigFader"+juce::String(lane+1);}
inline juce::NormalisableRange<float> mixerFaderRange() {
    juce::NormalisableRange<float> range{-60.f,12.f,.1f};
    range.setSkewForCentre(-12.f);
    return range;
}
inline void appendMixerParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout) {
    const auto range=mixerFaderRange();
    for(int lane=0;lane<mixerParameterCount;++lane)
        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{mixerTrimID(lane),mixerParameterVersion},"Rig "+juce::String(lane+1)+" fader",range,0.f,
            juce::AudioParameterFloatAttributes().withLabel("dB")));
}
}
