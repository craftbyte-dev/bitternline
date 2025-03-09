#include "bitternline/sluice.hpp"

#include <cmath>
#include <string>

#include "bitternline/error.hpp"
#include "bitternline/units.hpp"

namespace bl::sluice {
namespace {

void positive(double v, const char* what) {
    if (!(v > 0)) {
        throw DesignError(std::string(what) + " is more than nothing");
    }
}

// the rate at which the drop between two ponds closes, for each root metre of drop
double closing(double gate_area, double from_area, double to_area, double discharge) {
    positive(gate_area, "a gate's opening");
    positive(from_area, "a pond's area");
    positive(to_area, "a pond's area");
    positive(discharge, "a discharge coefficient");
    return discharge * gate_area * std::sqrt(2 * units::gravity) * (1 / from_area + 1 / to_area);
}

}  // namespace

double weir(double width, double head, double tail, double discharge) {
    positive(width, "a weir's width");
    positive(head, "the head over a weir");
    if (!(tail >= 0 && tail < head)) {
        throw DesignError(
            "the brine below a weir stands lower over its crest than the brine above");
    }
    // critical depth over a broad crest: Q = Cd b sqrt(g) (2H/3)^1.5
    double free = discharge * width * std::sqrt(units::gravity) * std::pow(2 * head / 3, 1.5);
    return free * std::pow(1 - std::pow(tail / head, 1.5), 0.385);
}

double gate(double area, double drop, double discharge) {
    positive(area, "a gate's opening");
    if (!(drop >= 0)) {
        throw DesignError("brine runs down through a gate, from the higher side");
    }
    return discharge * area * std::sqrt(2 * units::gravity * drop);
}

double level_out(double gate_area, double drop, double from_area, double to_area,
                 double discharge) {
    // d(drop)/dt = -k sqrt(drop), so the drop closes in 2 sqrt(drop) / k
    positive(drop, "the drop between two ponds");
    return 2 * std::sqrt(drop) / closing(gate_area, from_area, to_area, discharge);
}

double partly(double gate_area, double drop, double left, double from_area, double to_area,
              double discharge) {
    positive(drop, "the drop between two ponds");
    if (!(left >= 0 && left < drop)) {
        throw DesignError(
            "the drop left is less than the drop at the start and no less than "
            "nothing");
    }
    return 2 * (std::sqrt(drop) - std::sqrt(left)) /
           closing(gate_area, from_area, to_area, discharge);
}

}  // namespace bl::sluice
