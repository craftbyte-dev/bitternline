#include "bitternline/conveyor.hpp"

#include <array>
#include <cmath>
#include <numbers>

#include "bitternline/error.hpp"

namespace bl::conveyor {
namespace {

constexpr double radians = std::numbers::pi / 180;
constexpr double g = 9.80665;
constexpr std::array<double, 10> widths{0.4, 0.5, 0.65, 0.8, 1.0, 1.2, 1.4, 1.6, 1.8, 2.0};

}  // namespace

Carry of(const Belt& b) {
    for (double v : {b.width, b.speed, b.length, b.lift, b.density}) {
        if (!std::isfinite(v)) {
            throw DesignError("a belt's figures are numbers");
        }
    }
    if (!(b.width >= 0.3)) {
        throw DesignError("a belt is 300 mm wide or more");
    }
    if (!(b.speed > 0 && b.length > 0)) {
        throw DesignError("a belt runs at more than no speed over more than no length");
    }
    if (!(std::abs(b.lift) < b.length)) {
        throw DesignError("a belt lifts salt through less than its length");
    }
    if (!(b.trough >= 0 && b.trough < 90 && b.surcharge > 0 && b.surcharge < 45)) {
        throw DesignError("a trough is from 0 to 90 degrees and a surcharge from 0 to 45");
    }
    if (!(b.density > 0 && b.friction > 0 && b.efficiency > 0 && b.efficiency <= 1)) {
        throw DesignError("a density, friction and efficiency are more than nothing");
    }
    Carry c{};
    c.incline = std::asin(std::abs(b.lift) / b.length) / radians;
    if (c.incline > steepest) {
        throw DesignError("salt rolls back down a belt steeper than 18 degrees");
    }
    double usable = 0.9 * b.width - 0.05;
    double centre = 0.38 * b.width;
    double wing = (usable - centre) / 2;
    double lambda = b.trough * radians;
    double beta = b.surcharge * radians;
    double top = 0.25 * std::tan(beta) * std::pow(centre + 2 * wing * std::cos(lambda), 2);
    double trough = (centre + wing * std::cos(lambda)) * wing * std::sin(lambda);
    c.area = top + trough;
    // on a slope the surcharge slumps back, and only it
    double delta = c.incline * radians;
    double cb = std::cos(beta) * std::cos(beta);
    double k1 = std::sqrt(std::max(0.0, (std::cos(delta) * std::cos(delta) - cb) / (1 - cb)));
    double k = 1 - top / c.area * (1 - k1);
    c.rate = c.area * b.speed * b.density * k;
    // belt and the rolls it turns, kilograms a metre, and the load on it
    double parts = 30 * b.width;
    double load = c.rate / b.speed;
    double pull = b.friction * (b.length + 70) * g * (2 * parts + load) + b.lift * g * load;
    c.power = std::max(0.0, pull * b.speed / b.efficiency);
    return c;
}

std::optional<double> width_for(double rate, Belt b) {
    if (!(rate > 0)) {
        throw DesignError("a belt is sized to carry more than nothing");
    }
    for (double w : widths) {
        b.width = w;
        if (of(b).rate >= rate) {
            return w;
        }
    }
    return std::nullopt;
}

}  // namespace bl::conveyor
