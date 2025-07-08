#include "bitternline/ship.hpp"

#include <algorithm>
#include <cmath>
#include <string>

#include "bitternline/error.hpp"
#include "bitternline/text.hpp"

namespace bl::ship {

Year of(double mass, const Berth& b) {
    for (double v : {mass, b.cargo, b.rate, b.warping, b.terms, b.demurrage, b.despatch}) {
        if (!std::isfinite(v)) {
            throw DesignError("a berth's figures are numbers");
        }
    }
    if (!(mass > 0 && b.cargo > 0 && b.rate > 0)) {
        throw DesignError(
            "a year's salt, a ship's cargo and a loader's rate are more than nothing");
    }
    if (!(b.running > 0 && b.running <= 1)) {
        throw DesignError("a loader runs for more than none and no more than all of the time");
    }
    if (b.warping < 0 || b.terms < 0 || b.demurrage < 0 || b.despatch < 0) {
        throw DesignError("warping, terms, demurrage and despatch are no less than nothing");
    }
    Year y{};
    if (mass / b.cargo > 1e6) {
        throw DesignError("a million ships a year is more than any berth takes");
    }
    y.ships = std::max(1, static_cast<int>(std::ceil(mass / b.cargo - 1e-9)));
    double loading = b.cargo / (b.rate * b.running);  // seconds
    y.berth_days = (loading + b.warping * 3600) / 86400;
    double full = mass / b.cargo;
    y.occupancy = full * y.berth_days / 365;
    if (y.occupancy > 1) {
        throw DesignError("the year's " + std::to_string(y.ships) + " ships need the berth " +
                          text::fixed(100 * y.occupancy, 0) + " per cent of the year");
    }
    if (b.terms > 0) {
        y.laytime = b.cargo / b.terms;
        double over = loading / 86400 - y.laytime;
        y.demurrage = full * (over > 0 ? over * b.demurrage : over * b.despatch);
    }
    y.ready = std::max(0.0, b.cargo - mass / (365 * 86400) * loading);
    return y;
}

}  // namespace bl::ship
