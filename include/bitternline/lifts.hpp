#pragma once

#include <string>
#include <vector>

#include "bitternline/climate.hpp"
#include "bitternline/works.hpp"

namespace bl::lifts {

/// Brine passed from one pond to the next.
struct Transfer {
    const works::Pond* from;
    const works::Pond* to;
    /// How far the receiving pond's surface stands above the giving one's, metres; below
    /// nothing, the brine runs down by gravity.
    double head;
    /// The brine passed over a year, cubic metres, and the energy to lift it, joules.
    double volume;
    double energy;
};

/// Every transfer between ponds whose floors the works file gives, with the brine the works
/// passes along it running at its capacity on the climate, and the energy to lift what must be
/// lifted at a pump's efficiency. Ponds without a floor are left out.
std::vector<Transfer> transfers(const works::Works& w, const climate::Climate& c,
                                double efficiency = 0.7);

}  // namespace bl::lifts
