// Standalone tests of the full-band core. External resampling, routing and
// parameter persistence are exercised by the host-facing tests.
#include "../Source/AnalogEngine.h"
#include <array>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <numbers>

namespace {
using namespace spectralforge::analog;
constexpr double tau = 2. * std::numbers::pi;
constexpr std::array models{Model::tube, Model::variZ, Model::fet, Model::noble, Model::bp1};
void check(bool ok, const char* message) {
    if (!ok) {
        std::cerr << "FAIL " << message << '\n';
        std::exit(1);
    }
}

double db(double value) { return 20. * std::log10(std::max(1.e-15, value)); }

// Coherent two-second measurements include A0 (27.5 Hz). The first second
// establishes operating point, crossover state and transformer history.
double measure(Settings s, double hz, double peak, double bin,
               int rate = 48000, double second = 0.) {
    Channel channel;
    channel.prepare(rate);
    channel.set(s);
    double re = 0., im = 0.;
    for (int n = 0; n < 3 * rate; ++n) {
        const double w = tau * n / rate;
        const auto sample = float(peak * (std::sin(hz * w) + std::sin(second * w)));
        const double output = channel.tick(sample);
        if (n >= rate) {
            re += output * std::cos(bin * w);
            im -= output * std::sin(bin * w);
        }
    }
    return std::hypot(re, im) / (rate * peak);
}

double gain(Settings s, double frequency, double peak = .0001, int rate = 48000) {
    return db(measure(s, frequency, peak, frequency, rate));
}

void toneControls() {
    Settings tube{Model::noble};
    tube.bassDb = 18.f;
    check(std::abs(gain(tube, 150.) - 9.) < .02, "bass shelf midpoint");
    check(gain(tube, 20.) > 17. && gain(tube, 10000.) < .1, "bass shelf limits");
    tube.bassDb = 0.f;
    tube.trebleDb = 20.f;
    check(std::abs(gain(tube, 3500.) - 10.) < .02, "treble shelf midpoint");
    check(gain(tube, 20000.) > 19. && std::abs(gain(tube, 90.)) < .1, "treble shelf limits");
    tube.trebleDb = 0.f;
    tube.lowCut = true;
    for (double hz : {27.5, 55., 90., 1000.}) {
        const double response = gain(tube, hz) - gain({Model::noble}, hz);
        check(std::abs(response - db(hz / std::hypot(hz, 90.))) < .02, "90 Hz one-pole low cut");
    }

    tube.lowCut = false;
    tube.levelDb = -15.f;
    const double diLevel = gain(tube, 440., .2);
    tube.levelDb = 3.f;
    check(diLevel == gain(tube, 440., .2), "volume leaked into fixed DI");
    tube.jack = true;
    const double lineLevel = gain(tube, 440., .2);
    tube.levelDb = -15.f;
    check(std::abs(lineLevel - gain(tube, 440., .2) - 18.) < .001, "jack level is not independent");

    Settings pre{Model::bp1};
    check(gain(pre, 250.) > gain(pre, 2000.) + .6, "low-mid preamp voicing");
    pre.gainDb = 18.f;
    pre.levelDb = -18.f;
    check(std::abs(gain(pre, 997.) - gain({Model::bp1}, 997.)) < .01, "preamp gain / level calibration");
    check(gain(pre, 997., .5) < gain({Model::bp1}, 997., .5) - 2., "drive does not compress peaks");

    Settings loaded{Model::variZ};
    loaded.loading = 0.f;
    check(gain(loaded, 8000.) < -6. && gain(loaded, 100.) > -.1, "pickup damping");
    loaded.loading = 1.f;
    check(std::abs(gain(loaded, 8000.)) < .01, "open input response");
}

void harmonics() {
    for (Model model : models) {
        Settings s{model};
        const double gain0 = gain(s, 997.);
        const double quiet = measure(s, 997., .125, 1994.);
        s.trimDb = 12.f;
        check(std::abs(gain(s, 997.) - gain0) < .001, "trim small-signal compensation");
        const double hot = measure(s, 997., .125, 1994.);
        check(quiet > .0001 && hot > 2. * quiet, "level-dependent second harmonic");
        check(measure(s, 997., .125, 2991.) > .0001, "third harmonic missing");
        check(measure(s, 27.5, .125, 969.5, 48000, 997.) > .0001, "lower intermodulation missing");
        check(measure(s, 27.5, .125, 1024.5, 48000, 997.) > .0001, "upper intermodulation missing");
        std::cout << "Model " << int(model) << " H2 (dB relative to input) "
                  << db(quiet) << " -> " << db(hot) << " at +12 dB trim\n";
    }
    Settings s{Model::noble};
    const double iron = measure(s, 27.5, .7, 82.5) / measure(s, 997., .7, 2991.);
    s.jack = true;
    const double buffered = measure(s, 27.5, .7, 82.5) / measure(s, 997., .7, 2991.);
    check(iron > 1.2 * buffered, "transformer low-frequency response missing");
    const double reference = gain({Model::noble}, 55., .55);
    for (int rate : {44100, 96000, 192000, 384000}) {
        check(std::abs(gain({Model::noble}, 55., .55, rate) - reference) < .01,
              "low-frequency response depends on oversampling rate");
    }
}

// Measure the incremental gain on two copies with opposite tiny impulses.
// The subtraction rejects DC-blocker and EQ tails from the conditioning tone.
double slope(Channel positive) {
    auto negative = positive;
    return (positive.tick(.001f) - negative.tick(-.001f)) / .002;
}
void recovery() {
    for (int rate : {48000, 192000}) {
        for (Model model : models) {
            Channel c;
            c.prepare(rate);
            c.set({model, 18.f});
            const double rest = slope(c);
            for (int n = 0; n < rate / 10; ++n)
                c.tick(float(.5 * std::sin(tau * 55. * n / rate)));
            const double hot = slope(c);
            for (int n = 0; n < rate / 20; ++n) c.tick(0.f);
            const double after50ms = slope(c);
            for (int n = 0; n < rate / 2; ++n) c.tick(0.f);
            check(hot < after50ms && after50ms < rest - .002, "stage has no gain memory");
            check(std::abs(slope(c) - rest) < .0001, "gain did not recover after silence");
        }
    }
}

void stateAndAutomation() {
    Channel a, b;
    a.prepare(48000.);
    b.prepare(48000.);
    for (int n = 0; n < 1000; ++n) {
        const auto x = float(std::sin(.13 * n));
        check(a.tick(x) == x, "default bypass");
    }
    for (Model model : models) {
        Settings s{model};
        a.reset();
        a.set(s);
        b.reset();
        b.set(s);
        for (int n = 0; n < 24000; ++n) {
            if (n == 999) {
                s.trimDb = 8.f; s.bassDb = 10.f; s.trebleDb = 11.f; s.lowCut = true;
                s.loading = .1f; s.jack = true; s.gainDb = 8.f; s.levelDb = -7.f;
                a.set(s);
                b.set(s);
            }
            if (n % 7 == 0) b.set(s);
            const auto x = float(.1 * std::sin(.034 * n));
            check(a.tick(x) == b.tick(x), "block boundary changed the render");
        }
        a.reset();
        a.set(s);
        b.prepare(48000.);
        b.set(s);
        for (int n = 0; n < 48000; ++n) {
            const auto x = n < 4800 ? .4f : 0.f;
            const float y = a.tick(x);
            check(y == b.tick(x), "reset left stale filter or bias state");
            if (n > 47000) check(std::abs(y) < 1.e-8f, "DC or self-oscillation after rest");
        }
    }

    // With both shelves raised, dropping the compensated input trim must not
    // multiply the stored low-frequency tail by the 48 dB gain change.
    Settings hot{Model::noble};
    hot.bassDb = 18.f; hot.trebleDb = 18.f; hot.trimDb = 24.f;
    a.prepare(48000.);
    a.set(hot);
    for (int n = 0; n < 10000; ++n) {
        if (n == 5000) { hot.trimDb = -24.f; a.set(hot); }
        const float y = a.tick(float(.4 * std::sin(tau * 27.5 * n / 48000.)));
        check(std::abs(y) < 4.f, "trim increased the stored filter tail");
    }

    // An output-level change on a steady tone should take 12 ms at any rate.
    for (int rate : {48000, 192000}) {
        Settings s{Model::tube};
        a.prepare(rate); b.prepare(rate); a.set(s); b.set(s);
        s.levelDb = -12.f; b.set(s);
        const int length = int(.012 * rate);
        for (int n = 0; n < length * 2; ++n) {
            const auto x = float(.01 * std::sin(tau * 1000. * n / rate));
            const double y = a.tick(x), z = b.tick(x);
            const double ramp = std::min(1., double(n + 1) / length);
            const double target = 1. + (std::pow(10., -.6) - 1.) * ramp;
            check(std::abs(y * target - z) < 1.e-8, "level change was not smoothed");
        }
    }
}

void malformedInput() {
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const float inf = std::numeric_limits<float>::infinity();
    for (double rate : {0., double(nan), 44100., 384000.}) {
        Channel c;
        c.prepare(rate);
        for (Model model : models) {
            c.set({model, nan, inf, nan, -inf, nan, inf, true, true});
            for (float x : {nan, inf, -inf, 1.e30f, -1.e30f, .1f})
                check(std::isfinite(c.tick(x)), "invalid input poisoned the channel");
            c.set({model, 24.f, 18.f, 20.f, 12.f, 24.f, 1.f, true, true});
            for (int n = 0; n < 12000; ++n)
                check(std::isfinite(c.tick(float(std::sin(n * .127)))), "unstable extreme controls");
        }
    }
}
} // namespace

int main() {
    toneControls();
    harmonics();
    recovery();
    stateAndAutomation();
    malformedInput();
    std::cout << "PASS full-band analog stage response, nonlinearities and state\n";
}
