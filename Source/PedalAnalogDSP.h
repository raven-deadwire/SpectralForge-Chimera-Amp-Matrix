#pragma once
#include "AnalogEngine.h"
#include "PedalBoardCatalog.h"
#include <juce_dsp/juce_dsp.h>
#include <memory>

namespace spectralforge {
// Per-owner full-band preamps. Gilded DI's OUTPUT selects which physical
// output to hear, independent of where the board signal is mixed downstream.
class PedalAnalog {
    using Oversampling=juce::dsp::Oversampling<float>;
    std::unique_ptr<Oversampling> oversampling;
    std::array<analog::Channel,2> channels;

    static analog::Settings read(const PedalInstanceState& s) noexcept {
        analog::Settings settings;
        const auto& p=s.controls;
        if(s.model==52) {
            settings.model=analog::Model::noble;
            settings.bassDb=p[0];settings.trebleDb=p[1];
            settings.levelDb=p[2];settings.trimDb=p[3];
            settings.lowCut=p[4]>.5f;settings.jack=p[5]>.5f;
        } else {
            settings.model=analog::Model::bp1;
            settings.gainDb=p[0];settings.levelDb=p[1];settings.trimDb=p[2];
        }
        return settings;
    }
public:
    void prepare(const juce::dsp::ProcessSpec& spec) {
        // Same 4x IIR kernel as the other PRE drives. The dry delay and
        // branch padding are managed once by PedalEffectInstance.
        oversampling=std::make_unique<Oversampling>(spec.numChannels,2,Oversampling::filterHalfBandPolyphaseIIR,true,true);
        oversampling->initProcessing(spec.maximumBlockSize);
        for(auto& ch:channels)ch.prepare(4.*spec.sampleRate);
        reset();
    }
    void reset() noexcept {
        if(oversampling)oversampling->reset();
        for(auto& ch:channels)ch.reset();
    }
    int latency() const noexcept {
        return oversampling?juce::roundToInt(oversampling->getLatencyInSamples()):0;
    }
    void process(juce::AudioBuffer<float>& buffer,const PedalInstanceState& state) noexcept {
        const auto settings=read(state);
        juce::dsp::AudioBlock<float> block(buffer);
        auto up=oversampling->processSamplesUp(block);
        for(size_t c=0;c<up.getNumChannels();++c) {
            auto& channel=channels[c];
            channel.set(settings);
            auto* x=up.getChannelPointer(c);
            for(size_t n=0;n<up.getNumSamples();++n)x[n]=channel.tick(x[n]);
        }
        oversampling->processSamplesDown(block);
    }
};
} // namespace spectralforge
