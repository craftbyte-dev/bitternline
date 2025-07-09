#pragma once

#include <string>

#include "bitternline/climate.hpp"
#include "bitternline/works.hpp"

namespace bl::report {

/// A works written up in Markdown on a climate: its ponds, what the review names, what it can
/// make and what holds it back, a season's harvest, the salt's make up, building it and its
/// tidal gate if it has one, the ponds to enlarge or line for half again its salt, brine stored
/// through the wet months, and a year run day by day after one to settle.
std::string markdown(const works::Works& w, const climate::Climate& c);

}  // namespace bl::report
