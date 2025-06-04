#include "bitternline/harvest.hpp"

#include <algorithm>
#include <cmath>
#include <string>

#include "bitternline/error.hpp"
#include "bitternline/minerals.hpp"
#include "bitternline/text.hpp"
#include "bitternline/units.hpp"

namespace bl::harvest {
namespace {

void share(double v, const char* what) {
    if (!(v >= 0 && v < 1)) {
        throw DesignError(std::string(what) + " is a share from 0 up to 1, not " +
                          text::fixed(v, 2));
    }
}

}  // namespace

double crust(double kilograms, double area, double porosity) {
    if (!(area > 0)) {
        throw DesignError("a crystallizer's area is more than nothing");
    }
    share(porosity, "the crust's porosity");
    return kilograms / (crystal_density(Mineral::halite) * (1 - porosity) * area);
}

Harvest season(double kilograms, double area, const Options& o) {
    if (!(kilograms > 0)) {
        throw DesignError("a season lays down more than no salt");
    }
    share(o.loss, "the harvest loss");
    share(o.wash, "the washing loss");
    share(o.moisture, "the moisture");
    if (!(o.floor >= 0 && o.floor < 0.5)) {
        throw DesignError("a salt floor is from nothing to half a metre thick");
    }
    Harvest h{};
    h.laid = kilograms;
    h.crust = crust(kilograms, area, o.porosity);
    // the first season lays the floor before any salt is lifted
    double floor_salt =
        o.first ? o.floor * area * crystal_density(Mineral::halite) * (1 - o.porosity) : 0;
    h.into_floor = std::min(kilograms, floor_salt);
    h.lifted = kilograms - h.into_floor;
    h.lost = h.lifted * o.loss;
    h.washed_away = (h.lifted - h.lost) * o.wash;
    h.dry = h.lifted - h.lost - h.washed_away;
    h.wet = h.dry / (1 - o.moisture);
    return h;
}

std::vector<Month> calendar(const std::vector<double>& monthly_salt, double area, double lift_at,
                            double porosity, int first_month) {
    if (!(lift_at > 0)) {
        throw DesignError("a crust is lifted at more than nothing thick");
    }
    double per_metre = crystal_density(Mineral::halite) * (1 - porosity) * area;
    if (!(per_metre > 0)) {
        throw DesignError("a crystallizer's area is more than nothing");
    }
    std::vector<Month> out;
    double crust = 0;
    for (std::size_t i = 0; i < monthly_salt.size(); ++i) {
        Month m{static_cast<int>((static_cast<std::size_t>(first_month) - 1 + i) % 12) + 1,
                monthly_salt[i], 0, 0};
        crust = std::max(0.0, crust + monthly_salt[i] / per_metre);
        if (crust >= lift_at) {
            m.lifted = crust * per_metre;
            crust = 0;
        }
        m.crust = crust;
        out.push_back(m);
    }
    return out;
}

std::vector<Turn> rotation(const std::vector<double>& crops, double rate) {
    if (!(rate > 0)) {
        throw DesignError("a harvester lifts more than nothing a day");
    }
    std::vector<Turn> out;
    double day = 0;
    for (double crop : crops) {
        double days = std::max(0.0, crop) / rate;
        out.push_back({crop, day, day + days});
        day += days;
    }
    return out;
}

Stockpile stack(double kilograms, double bulk, double repose, double width) {
    if (!(bulk > 500 && bulk < 2165)) {
        throw DesignError("stacked salt weighs between 500 and 2165 kg a cubic metre");
    }
    if (!(repose > 20 && repose < 50)) {
        throw DesignError("salt stands at between 20 and 50 degrees");
    }
    if (!(width > 1)) {
        throw DesignError("a stockpile is more than a metre wide");
    }
    Stockpile s{};
    s.volume = std::max(0.0, kilograms) / bulk;
    double t = std::tan(repose * units::pi / 180);
    s.height = width / 2 * t;
    // the two cone ends together make one cone; the ridge between them holds the rest
    double cone = units::pi * (width / 2) * (width / 2) * s.height / 3;
    double ridge = width * width * t / 4;
    if (s.volume <= cone) {
        // a small heap is a cone of its own, lower than the width allows
        s.height = std::cbrt(3 * s.volume * t * t / units::pi);
        s.length = 0;
        return s;
    }
    s.length = (s.volume - cone) / ridge;
    return s;
}

double footprint(const Stockpile& s, double width, double repose) {
    if (s.length == 0) {
        double r = s.height / std::tan(repose * units::pi / 180);
        return units::pi * r * r;
    }
    return s.length * width + units::pi * width * width / 4;
}

double rain_loss(const Stockpile& s, double rain, double width, double repose, double wetting) {
    if (!(rain >= 0)) {
        throw DesignError("rain is no less than nothing");
    }
    if (!(wetting >= 0 && wetting <= 1)) {
        throw DesignError("the share of the runoff that dissolves salt is from 0 to 1");
    }
    // a kilogram of water dissolves about 0.36 kg of salt before it is saturated
    constexpr double dissolves = 0.36;
    double lost = rain * footprint(s, width, repose) * 1000 * dissolves * wetting;
    return std::min(lost, s.volume * 1250);
}

}  // namespace bl::harvest
