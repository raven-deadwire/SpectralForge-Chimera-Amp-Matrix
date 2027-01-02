#pragma once

#include "AnalogEngine.h"
#include "MixerParameters.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <memory>

namespace spectralforge {

// End of the v60 PRE banks. None of the new controls reuse an existing
// parameter, and the input stage and DI return both default to off.
inline constexpr int analogRoutingVersion = 61;
inline constexpr std::array<const char*, 10> analogRoutingIDs {
    "inputBuffer", "bufferTrim", "bufferLoad", "bufferStudio", "mixDIOn",
    "mixDITrim", "mixDIFader", "mixDIInvert", "mixDIMute", "mixDISolo"
};
inline constexpr int analogRoutingParameterCount = int(analogRoutingIDs.size());

inline void appendAnalogRoutingParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout) {
    const auto id = [](size_t index) { return juce::ParameterID{analogRoutingIDs[index], analogRoutingVersion}; };
    const auto value = [&](size_t i, const char* name, float lo, float hi, float initial, const char* unit) {
        layout.add(std::make_unique<juce::AudioParameterFloat>(id(i), name,
            juce::NormalisableRange<float>(lo, hi, .1f), initial,
            juce::AudioParameterFloatAttributes().withLabel(unit)));
    };
    layout.add(std::make_unique<juce::AudioParameterChoice>(id(0), "Input buffer",
        juce::StringArray{"Off", "Tube", "Vari-Z", "FET"}, 0));
    value(1, "Buffer drive trim", -24.f, 24.f, 0.f, "dB");
    value(2, "Buffer load", 0.f, 100.f, 100.f, "%");
    layout.add(std::make_unique<juce::AudioParameterBool>(id(3), "Buffer Studio 4x", false,
        juce::AudioParameterBoolAttributes().withAutomatable(false)));
    layout.add(std::make_unique<juce::AudioParameterBool>(id(4), "Mixer DI on", false));
    value(5, "Mixer DI trim", -24.f, 24.f, 0.f, "dB");
    layout.add(std::make_unique<juce::AudioParameterFloat>(id(6), "Mixer DI fader",
        mixerFaderRange(), 0.f, juce::AudioParameterFloatAttributes().withLabel("dB")));
    layout.add(std::make_unique<juce::AudioParameterBool>(id(7), "Mixer DI invert polarity", false));
    layout.add(std::make_unique<juce::AudioParameterBool>(id(8), "Mixer DI mute", false));
    layout.add(std::make_unique<juce::AudioParameterBool>(id(9), "Mixer DI solo", false));
}

struct AnalogRoutingSettings {
    analog::Settings input{};
    bool studio{}, enabled{}, invert{}, mute{}, solo{};
    float trimDb{}, faderDb{};
};

class AnalogRoutingParameters {
public:
    void bind(juce::AudioProcessorValueTreeState& state) {
        for (size_t i = 0; i < params.size(); ++i)
            params[i] = state.getRawParameterValue(analogRoutingIDs[i]);
    }
    AnalogRoutingSettings read() const noexcept {
        const auto get = [this](size_t i) { return params[i]->load(std::memory_order_relaxed); };
        AnalogRoutingSettings s;
        constexpr std::array modes{analog::Model::off, analog::Model::tube, analog::Model::variZ, analog::Model::fet};
        s.input.model = modes[size_t(juce::jlimit(0, 3, juce::roundToInt(get(0))))];
        s.input.trimDb = get(1);
        s.input.loading = .01f * get(2);
        s.studio = get(3) > .5f && s.input.model != analog::Model::off;
        s.enabled = get(4) > .5f;
        s.trimDb = get(5);
        s.faderDb = get(6);
        s.invert = get(7) > .5f;
        s.mute = get(8) > .5f;
        s.solo = s.enabled && get(9) > .5f;
        return s;
    }
private:
    std::array<std::atomic<float>*, analogRoutingIDs.size()> params{};
};

// Two prepared paths keep the previous circuit running during an input
// switch. Coalesce rapid repeated switches instead of allocating more paths.
class AnalogInput {
    struct Path {
        std::array<analog::Channel, 2> channels;
        std::unique_ptr<juce::dsp::Oversampling<float>> oversampler;
        analog::Settings controls;
        bool studio{};
        void start(double rate, const AnalogRoutingSettings& s) noexcept {
            studio = s.studio;
            controls = s.input;
            if (studio && oversampler) oversampler->reset();
            for (auto& channel : channels) channel.prepare(rate * (studio ? 4. : 1.));
        }
        void render(juce::AudioBuffer<float>& audio) noexcept {
            if (controls.model == analog::Model::off) return;
            juce::dsp::AudioBlock<float> block(audio);
            auto samples = studio ? oversampler->processSamplesUp(block) : block;
            for (size_t c = 0; c < samples.getNumChannels(); ++c) {
                auto& channel = channels[c];
                channel.set(controls);
                auto* x = samples.getChannelPointer(c);
                for (size_t n = 0; n < samples.getNumSamples(); ++n) x[n] = channel.tick(x[n]);
            }
            if (studio) oversampler->processSamplesDown(block);
        }
    };
public:
    void prepare(const juce::dsp::ProcessSpec& spec, const AnalogRoutingSettings& s) {
        rate = spec.sampleRate;
        for (auto& path : paths) {
            path.oversampler = std::make_unique<juce::dsp::Oversampling<float>>(
                spec.numChannels, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true);
            path.oversampler->initProcessing(spec.maximumBlockSize);
        }
        studioDelay = juce::roundToInt(paths[0].oversampler->getLatencyInSamples());
        scratch.setSize(int(spec.numChannels), int(spec.maximumBlockSize));
        fadeLength = juce::jmax(1, int(rate * .008));
        reset(s);
    }
    void reset(const AnalogRoutingSettings& s) noexcept {
        current = 0;
        remaining = 0;
        paths[current].start(rate, s);
    }
    int latency() const noexcept { return paths[current].studio ? studioDelay : 0; }
    int maximumLatency() const noexcept { return studioDelay; }
    void process(juce::AudioBuffer<float>& audio, const AnalogRoutingSettings& s) noexcept {
        const bool changed = paths[current].controls.model != s.input.model || paths[current].studio != s.studio;
        if (changed && remaining == 0) {
            current ^= 1;
            paths[current].start(rate, s);
            remaining = fadeLength;
        } else if (!changed) paths[current].controls = s.input;
        if (remaining == 0) {
            paths[current].render(audio);
            return;
        }
        const int length = juce::jmin(remaining, audio.getNumSamples());
        juce::AudioBuffer<float> previous(scratch.getArrayOfWritePointers(), audio.getNumChannels(), length);
        for (int c = 0; c < audio.getNumChannels(); ++c)
            previous.copyFrom(c, 0, audio, c, 0, length);
        paths[current ^ 1].render(previous);
        paths[current].render(audio);
        for (int n = 0; n < length; ++n) {
            const auto old = float(--remaining) / float(fadeLength);
            // A quality change moves the host delay. Ramp through silence
            // instead of summing two copies with different group delays.
            const bool delayChange = paths[current].studio != paths[current ^ 1].studio;
            const float priorGain = delayChange ? juce::jmax(0.f, 2.f * old - 1.f) : old;
            const float nextGain = delayChange ? juce::jmax(0.f, 1.f - 2.f * old) : 1.f - old;
            for (int c = 0; c < audio.getNumChannels(); ++c) {
                auto& x = audio.getWritePointer(c)[n];
                x = nextGain * x + priorGain * previous.getSample(c, n);
            }
        }
    }
private:
    std::array<Path, 2> paths;
    juce::AudioBuffer<float> scratch;
    double rate{};
    size_t current{};
    int remaining{}, fadeLength{}, studioDelay{};
};

// The full-range DI tap is after the PRE merge and before the additional
// amp-input inserts. Only the algorithmic head latency is missing on this
// path. Never trim IR time, never take the separate MATRIX LOW tap here.
class MixerDirect {
public:
    void prepare(const juce::dsp::ProcessSpec& spec, int delay) {
        alignment.setMaximumDelayInSamples(juce::jmax(1, delay));
        alignment.prepare(spec);
        alignment.setDelay(float(delay));
        direct.setSize(int(spec.numChannels), int(spec.maximumBlockSize));
        rigEnvelope.setSize(1, int(spec.maximumBlockSize));
        level.reset(spec.sampleRate, .008);
        rig.reset(spec.sampleRate, .008);
        reset();
    }
    void reset() noexcept {
        alignment.reset();
        primed = false;
        clearMeter();
    }
    float peak() const noexcept { return meter.load(std::memory_order_relaxed); }
    void clearMeter() noexcept { meter.store(0.f, std::memory_order_relaxed); }
    void capture(const juce::AudioBuffer<float>& input) noexcept {
        // Keep history warm even while off, so opening the fader mid-note
        // never replays stale samples or inserts a hole on the first block.
        const juce::dsp::AudioBlock<const float> from(input);
        auto to = juce::dsp::AudioBlock<float>(direct).getSubBlock(0, from.getNumSamples());
        juce::dsp::ProcessContextNonReplacing<float> context(from, to);
        alignment.process(context);
    }
    void mix(juce::AudioBuffer<float>& audio, juce::AudioBuffer<float>* send,
             const AnalogRoutingSettings& s, bool rigSolo, float meterDecay) noexcept {
        const bool audible = s.enabled && !s.mute && (!rigSolo || s.solo);
        const float target = audible ? juce::Decibels::decibelsToGain(s.trimDb + s.faderDb)
                                       * (s.invert ? -1.f : 1.f) : 0.f;
        const float rigTarget = s.enabled && s.solo && !rigSolo ? 0.f : 1.f;
        if (!primed) {
            rig.setCurrentAndTargetValue(rigTarget);
            level.setCurrentAndTargetValue(target);
            primed = true;
        }
        rig.setTargetValue(rigTarget);
        level.setTargetValue(target);
        isolateRoom = rig.isSmoothing() || rigTarget < .5f;
        if (!isolateRoom && !level.isSmoothing() && !audible) {
            clearMeter();
            return; // bit-transparent with DI off, even for signed zero
        }
        float maximum = 0.f;
        auto* gains = rigEnvelope.getWritePointer(0);
        for (int n = 0; n < audio.getNumSamples(); ++n) {
            const float wet = level.getNextValue(), amps = rig.getNextValue();
            gains[n] = amps;
            for (int c = 0; c < audio.getNumChannels(); ++c) {
                const float value = direct.getSample(c, n) * wet;
                maximum = juce::jmax(maximum, std::abs(value));
                auto& out = audio.getWritePointer(c)[n];
                out = amps * out + value;
                if (send != nullptr && isolateRoom) send->getWritePointer(c)[n] *= amps;
            }
        }
        meter.store(juce::jmax(maximum, peak() * meterDecay), std::memory_order_relaxed);
    }
    template <class Room>
    void returnRoom(Room& room, juce::AudioBuffer<float>* send, juce::AudioBuffer<float>& audio) noexcept {
        if (!isolateRoom) {
            room.process(send, audio);
            return;
        }
        // Advance the room even when DI alone is soloed, without leaking
        // its existing tail to the solo. The DI scratch is free after mix().
        juce::AudioBuffer<float> roomOnly(direct.getArrayOfWritePointers(), audio.getNumChannels(), audio.getNumSamples());
        roomOnly.clear();
        room.process(send, roomOnly);
        for (int c = 0; c < audio.getNumChannels(); ++c)
            juce::FloatVectorOperations::addWithMultiply(audio.getWritePointer(c), roomOnly.getReadPointer(c),
                                                        rigEnvelope.getReadPointer(0), audio.getNumSamples());
    }
private:
    juce::AudioBuffer<float> direct, rigEnvelope;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None> alignment;
    juce::SmoothedValue<float> level, rig;
    bool primed{}, isolateRoom{};
    std::atomic<float> meter{};
};
} // namespace spectralforge
