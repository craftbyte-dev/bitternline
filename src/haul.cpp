#include "bitternline/haul.hpp"

#include <algorithm>
#include <cmath>

#include "bitternline/error.hpp"
#include "bitternline/units.hpp"

namespace bl::haul {

Haul of(double mass, double distance, const Fleet& f) {
    for (double v : {mass, distance, f.payload, f.loaded_speed, f.empty_speed, f.load, f.unload,
                     f.loaded_fuel, f.empty_fuel}) {
        if (!std::isfinite(v)) {
            throw DesignError("a haul's figures are numbers");
        }
    }
    if (!(mass > 0)) {
        throw DesignError("a haul carries more than no salt");
    }
    if (!(distance > 0)) {
        throw DesignError("a haul goes further than nowhere");
    }
    if (!(f.payload > 0 && f.loaded_speed > 0 && f.empty_speed > 0 && f.hours > 0 && f.days > 0)) {
        throw DesignError("a truck carries something, moves, and is worked some hours and days");
    }
    if (f.load < 0 || f.unload < 0 || f.loaded_fuel < 0 || f.empty_fuel < 0) {
        throw DesignError("loading, tipping and fuel are no less than nothing");
    }
    if (f.hours > 24 || f.days > 366) {
        throw DesignError("a truck is worked no more than 24 hours a day and 366 days a year");
    }
    Haul h{};
    h.trip = distance / f.loaded_speed + distance / f.empty_speed + f.load + f.unload;
    h.trips_a_day = static_cast<int>(std::floor(f.hours * 3600 / h.trip + 1e-9));
    if (h.trips_a_day < 1) {
        throw DesignError("a round trip takes " + units::duration(h.trip) +
                          ", longer than a truck's working day");
    }
    if (mass / f.payload > 1e7) {
        throw DesignError("a haul of more than ten million loads a year is no truck's work");
    }
    // any salt at all is a load, however little
    h.loads = std::max(1, static_cast<int>(std::ceil(mass / f.payload - 1e-9)));
    double a_truck = h.trips_a_day * f.days;
    h.trucks = static_cast<int>(std::ceil(h.loads / a_truck - 1e-9));
    h.used = h.loads / (h.trucks * a_truck);
    h.kilometres = 2 * distance / 1000 * h.loads;
    h.litres = distance / 1000 * h.loads * (f.loaded_fuel + f.empty_fuel);
    h.carbon = h.litres * diesel_carbon;
    h.carbon_a_tonne = h.carbon / (mass / 1000);
    return h;
}

}  // namespace bl::haul
