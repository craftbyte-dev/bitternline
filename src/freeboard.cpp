#include "bitternline/freeboard.hpp"

#include <algorithm>
#include <cmath>

#include "bitternline/error.hpp"
#include "bitternline/units.hpp"

namespace bl::freeboard {

double setup(double wind, double fetch, double depth) {
    // the Zuider Zee formula, S = U2 F / 1400 D in miles an hour, miles and feet, taken to SI
    return wind * wind * fetch / (4.846e6 * depth);
}

Waves waves(double wind, double fetch, double depth) {
    constexpr double g = units::gravity;
    double u2 = wind * wind;
    double d = g * depth / u2;
    double f = g * fetch / u2;
    double a = std::tanh(0.530 * std::pow(d, 0.75));
    double b = std::tanh(0.833 * std::pow(d, 0.375));
    double h = 0.283 * u2 / g * a * std::tanh(0.00565 * std::sqrt(f) / a);
    double t = 7.54 * wind / g * b * std::tanh(0.0379 * std::cbrt(f) / b);
    return Waves{h, t};
}

double runup(const Waves& w, double slope, double roughness) {
    if (w.height <= 0) {
        return 0;
    }
    double deep = units::gravity * w.period * w.period / (2 * units::pi);
    double surf = (1 / slope) / std::sqrt(w.height / deep);
    // a wave surging up a steep face runs no higher than about twice and a half its height
    return roughness * w.height * std::min(surf, 2.5);
}

Freeboard needed(const Exposure& e, double allowance) {
    if (!(e.wind > 0 && e.fetch > 0 && e.depth > 0 && e.slope > 0)) {
        throw DesignError("a wind, a fetch, a depth and a dike's slope are more than nothing");
    }
    if (!(e.roughness > 0 && e.roughness <= 1)) {
        throw DesignError("a dike's roughness is more than nothing and at most one");
    }
    if (!(allowance >= 0)) {
        throw DesignError("an allowance is no less than nothing");
    }
    Freeboard f{};
    f.setup = setup(e.wind, e.fetch, e.depth);
    f.waves = waves(e.wind, e.fetch, e.depth);
    f.runup = runup(f.waves, e.slope, e.roughness);
    f.total = f.setup + f.runup + allowance;
    return f;
}

}  // namespace bl::freeboard
