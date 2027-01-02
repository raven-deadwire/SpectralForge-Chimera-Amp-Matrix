#pragma once

#include <algorithm>
#include <cmath>

namespace spectralforge::analog {

// Full-band, one channel per instance. The caller owns model changes, bypass
// fades and oversampling. Pass the effective (possibly oversampled) rate.
// The stage voicings are design values, not fits to measured hardware.
enum class Model { off, tube, variZ, fet, noble, bp1 };
struct Settings {
    Model model{Model::off};
    float trimDb{};    // -24..24 dB into the circuit, inverse gain at the output
    float bassDb{};    // 0..18 dB, 150 Hz
    float trebleDb{};  // 0..20 dB, 3.5 kHz
    float levelDb{};   // -60..12 dB, ignored on the fixed-level XLR path
    float gainDb{};    // 0..24 dB preamp drive, independent of output level
    float loading{1.f}; // 0..1 from strongest pickup loading to open
    bool lowCut{}, jack{}; // 90 Hz, 6 dB/octave and buffered 1/4" output
};

class Channel {
    // Trim ramps in dB so the inverse gain also moves smoothly all the way
    // down to -24 dB. Repeated snapshots must never restart any ramp.
    template<bool logarithmic = false> struct Ramp {
        double value{}, target{}, step{};
        int left{};
        void aim(double v, int length) noexcept {
            if (!length) { value = target = v; left = 0; }
            else if (target != v) {
                target = v;
                left = length;
                if constexpr (logarithmic) step = std::pow(v / value, 1. / length);
                else step = (v - value) / length;
            }
        }
        double next() noexcept {
            if (left) value = --left ? (logarithmic ? value * step : value + step) : target;
            return value;
        }
    };
    struct Pole {
        double state{};
        // Trapezoidal one-pole with g = tan(pi * fc / fs) / (1 + tan(...)).
        double low(double x, double g) noexcept {
            const double v = (x - state) * g;
            const double y = v + state;
            state = y + v;
            return y;
        }
        double high(double x, double g) noexcept { return x - low(x, g); }
    };
    struct Stage {
        double charge{};
        double process(double x, double drive, double bias, double compression,
                       double attack, double release) noexcept {
            // Bounded, unit small-signal slope. The extra square term gives
            // asymmetry without a discontinuity at the zero crossing.
            const double v = x * drive;
            const double y = v / std::sqrt(1. + v * v);
            // Positive peaks move the operating point. Recovery is slower than
            // charging, so a following note sees slightly different headroom.
            const double demand = y > 0. ? y * y : 0.;
            charge += (demand > charge ? attack : release) * (demand - charge);
            const double point = bias - .12 * charge;
            return (y + point * y * y) / (drive * (1. + compression * charge));
        }
    };
    struct Core {
        double flux{}, memory{};
        double process(double x, double pole, double relax, double strength) noexcept {
            // Leaky volt-second integration. The magnetisation follows the
            // flux in proportion to distance travelled along a minor loop.
            // A slow relaxation bounds remanence during long rests.
            const double delta = pole * (x - flux);
            flux += delta;
            const double distance = std::abs(delta);
            memory += distance / (.09 + distance) * (flux - memory);
            memory -= relax * memory;
            const double field = strength * (.8 * flux + .2 * memory);
            return x / (1. + field * field);
        }
    };
    struct History {
        Pole pickup, lowMidHP, lowMidLP, bass, treble, lowCut, output, jackOutput;
        Stage input, amplifier, buffer;
        Core core;
    } history;
    Ramp<true> trim;
    Ramp<> level, gain, loading, bass, treble, bassPole, treblePole, lowCut, jack;
    Model model{Model::off};
    bool primed{};
    int rampSamples{};
    double attack{}, release{}, fluxPole{}, relax{}, dcPole{}, pickupPole{};
    double midHP{}, midLP{}, bassWarp{}, trebleWarp{}, cutPole{};

    static double safe(double x, double lo, double hi, double fallback = 0.) noexcept {
        return std::isfinite(x) ? std::clamp(x, lo, hi) : fallback;
    }
    static double amplitude(double db) noexcept { return std::pow(10., db / 20.); }
    static double coefficient(double warped) noexcept { return warped / (1. + warped); }

public:
    void prepare(double sampleRate) noexcept {
        const double rate = safe(sampleRate, 8000., 3072000., 48000.);
        const auto warp = [rate](double hz) { return std::tan(3.14159265358979323846 * hz / rate); };
        const auto time = [rate](double seconds) { return -std::expm1(-1. / (rate * seconds)); };
        attack = time(.0018);
        release = time(.055);
        relax = time(.23);
        fluxPole = time(1. / (6.283185307179586 * 36.));
        dcPole = coefficient(warp(5.));
        pickupPole = coefficient(warp(2600.));
        midHP = coefficient(warp(88.));
        midLP = coefficient(warp(680.));
        bassWarp = warp(150.);
        trebleWarp = warp(3500.);
        cutPole = coefficient(warp(90.));
        rampSamples = int(rate * .012);
        model = Model::off;
        reset();
    }
    void reset() noexcept {
        history = {};
        primed = false;
    }

    void set(const Settings& s) noexcept {
        if (model != s.model) {
            reset();
            model = s.model;
        }
        const int length = primed ? rampSamples : 0;
        primed = true;
        if (model == Model::off) return;
        trim.aim(amplitude(safe(s.trimDb, -24., 24.)), length);
        level.aim(amplitude(safe(s.levelDb, -60., 12.)), length);
        if (model == Model::noble) {
            const double lo = amplitude(safe(s.bassDb, 0., 18.));
            const double hi = amplitude(safe(s.trebleDb, 0., 20.));
            // Pivot the shelves so each corner is at half of the boost in dB.
            bassPole.aim(coefficient(bassWarp / std::sqrt(lo)), length);
            treblePole.aim(coefficient(trebleWarp * std::sqrt(hi)), length);
            bass.aim(lo - 1., length);
            treble.aim(hi - 1., length);
            lowCut.aim(s.lowCut ? 1. : 0., length);
            jack.aim(s.jack ? 1. : 0., length);
        } else if (model == Model::bp1) {
            gain.aim(amplitude(safe(s.gainDb, 0., 24.)), length);
        } else if (model == Model::variZ) {
            loading.aim(safe(s.loading, 0., 1., 1.), length);
        }
    }

    float tick(float input) noexcept {
        if (!std::isfinite(input)) input = 0.f;
        if (model == Model::off) return input;
        auto& h = history;
        const double scale = trim.next();
        const double outputGain = level.next();
        // Store linear filter history in untrimmed units. Inverse trim must
        // never amplify the previous block's boosted filter tail.
        const double raw = std::clamp(double(input), -64., 64.);
        const double x = raw * scale;
        double y{};
        switch (model) {
            case Model::tube:
                y = h.input.process(x, .26, .115, .10, attack, release);
                break;
            case Model::variZ: {
                // Approximate the damping of a passive pickup's upper band.
                // Digital processing cannot alter the converter's impedance.
                const double load = 1. - loading.next();
                const double v = raw + .78 * load * (h.pickup.low(raw, pickupPole) - raw);
                y = h.input.process(v * scale, .36, .145, .14, attack, release);
                break;
            }
            case Model::fet:
                y = h.input.process(x, .17, -.034, .06, attack, release);
                break;
            case Model::noble: {
                double v = h.input.process(x, .41, .16, .18, attack, release) / scale;
                v -= lowCut.next() * h.lowCut.low(v, cutPole);
                v += bass.next() * h.bass.low(v, bassPole.next());
                v += treble.next() * h.treble.high(v, treblePole.next());
                v = h.amplifier.process(v * scale, .32, -.05, .14, attack, release);
                // Keep both paths warm for an immediate, smoothed output swap.
                const double di = h.core.process(v, fluxPole, relax, .40);
                const double amp = h.buffer.process(v, .22, .08, .09, attack, release);
                const double mix = jack.next();
                const double direct = h.output.high(di / scale, dcPole);
                const double buffered = h.jackOutput.high(amp / scale, dcPole);
                return float(direct * (1. - mix) + buffered * (mix * outputGain));
            }
            case Model::bp1: {
                const double v = h.input.process(x, .17, -.034, .06, attack, release);
                const double body = h.lowMidLP.low(h.lowMidHP.high(v / scale, midHP), midLP);
                const double driven = (v + .16 * body * scale) * gain.next();
                const double stage = h.amplifier.process(driven, .35, -.066, .48, attack, release);
                y = h.core.process(stage, fluxPole, relax, .32);
                break;
            }
            default: return input;
        }
        return float(h.output.high(y / scale, dcPole) * outputGain);
    }
};
} // namespace spectralforge::analog
