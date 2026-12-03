#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>
#include "SynthSampleIO.h"

// SYNTH input capture (docs/SYNTH_INPUT_CAPTURE.md): records the plugin's
// input - the guitar, before input gain and every effect - so that it becomes
// a sample oscillator's sample. start / stop / finish run on the message
// thread, push on the audio thread; push takes no lock and allocates nothing.
namespace spectralforge {
class SynthCapture {
public:
    enum State { idle, recording, stopping, done };
    static constexpr float silence = .003f;        // -50 dBFS: what counts as the start of the playing
    static constexpr double leadSeconds = .01, minimumSeconds = .05;
    static constexpr float normalizedPeak = .891f;  // -1 dBFS

    // Message thread. Allocates the whole recording (up to SynthSample::maximumSeconds, two channels).
    bool start(int oscillator, double sampleRate) {
        if (state.load() != idle || sampleRate < 8000) return false;
        capacity = int(SynthSample::maximumSeconds * sampleRate);
        for (auto& channel : data) channel.assign(size_t(capacity), 0.f);
        rate = sampleRate;osc = oscillator;length.store(0);peakValue.store(0);stereoSeen.store(false);
        state.store(recording);
        return true;
    }
    // Message thread. The audio thread ends the recording at its next block.
    void stop() noexcept { int expected = recording;state.compare_exchange_strong(expected, stopping); }
    // Message thread, with no audio callback running (nothing would end a stopped recording): ends it here.
    void endStopped() noexcept { int expected = stopping;state.compare_exchange_strong(expected, done); }
    // Message thread. Discards a finished or stopped recording. A recording
    // still running is stopped first (stop, then discard once it is done).
    void discard() { if (state.load() == done) { release();state.store(idle); } }
    // Before the audio settings change (no callback runs): whatever was being recorded is dropped.
    void abort() { if (state.load() != idle) { state.store(idle);release();aborted.store(true); } }
    bool takeAborted() noexcept { return aborted.exchange(false); }

    // Audio thread.
    void push(const float* left, const float* right, int count) noexcept {
        const int now = state.load(std::memory_order_acquire);
        if (now == stopping) { state.store(done, std::memory_order_release);return; }
        if (now != recording || left == nullptr) return;
        const int at = length.load(std::memory_order_relaxed), take = std::min(count, capacity - at);
        float peak = peakValue.load(std::memory_order_relaxed);bool stereo = false;
        for (int n = 0; n < take; ++n) {
            const float l = left[n], r = right != nullptr ? right[n] : l;
            const float a = std::isfinite(l) ? l : 0.f, b = std::isfinite(r) ? r : 0.f;
            data[0][size_t(at + n)] = a;data[1][size_t(at + n)] = b;
            peak = std::max(peak, std::max(std::abs(a), std::abs(b)));stereo |= std::abs(a - b) > 1e-6f;
        }
        peakValue.store(peak, std::memory_order_relaxed);if (stereo) stereoSeen.store(true, std::memory_order_relaxed);
        length.store(at + take, std::memory_order_release);
        if (at + take >= capacity) state.store(done, std::memory_order_release);
    }

    int currentState() const noexcept { return state.load(); }
    int oscillator() const noexcept { return osc; }
    double seconds() const noexcept { return rate > 0 ? length.load() / rate : 0; }
    float peak() const noexcept { return peakValue.load(); }

    // Message thread, state done. The recording from 10 ms before the first
    // sample above -50 dBFS to its end, scaled so that its peak is -1 dBFS;
    // one channel when both sides were the same. Leaves the recorder idle.
    juce::Result finish(const juce::String& name, std::unique_ptr<SynthSample>& result) {
        if (state.load() != done) return juce::Result::fail("No finished recording");
        const int total = length.load();const bool stereo = stereoSeen.load();const float peak = peakValue.load();const double sampleRate = rate;
        int first = -1;
        for (int n = 0; n < total && first < 0; ++n) if (std::abs(data[0][size_t(n)]) > silence || std::abs(data[1][size_t(n)]) > silence) first = n;
        juce::Result outcome = juce::Result::ok();
        if (first < 0) outcome = juce::Result::fail("Nothing recorded: input below -50 dBFS");
        else {
            const int from = std::max(0, first - int(leadSeconds * sampleRate)), kept = total - from;
            if (kept < int(minimumSeconds * sampleRate)) outcome = juce::Result::fail("The recording is shorter than 50 ms");
            else {
                juce::AudioBuffer<float> audio(stereo ? 2 : 1, kept);
                const float gain = peak > 0 ? normalizedPeak / peak : 1.f;
                for (int c = 0; c < audio.getNumChannels(); ++c) { float* out = audio.getWritePointer(c);const float* in = data[size_t(c)].data() + from;for (int n = 0; n < kept; ++n) out[n] = in[n] * gain; }
                result = synthSample::make(audio, sampleRate, name);
                if (result == nullptr) outcome = juce::Result::fail("The recording could not be made into a sample");
            }
        }
        release();state.store(idle);
        return outcome;
    }

private:
    void release() { for (auto& channel : data) { channel.clear();channel.shrink_to_fit(); } capacity = 0;length.store(0); }
    std::array<std::vector<float>, 2> data;
    std::atomic<int> state{idle}, length{0};
    std::atomic<float> peakValue{0};
    std::atomic<bool> stereoSeen{false}, aborted{false};
    int capacity{}, osc{};
    double rate{};
};
} // namespace spectralforge
