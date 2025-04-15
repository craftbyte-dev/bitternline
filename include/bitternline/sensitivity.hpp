#pragma once

#include <string>
#include <vector>

#include "bitternline/climate.hpp"
#include "bitternline/works.hpp"

namespace bl::sensitivity {

/// One change to the works or its weather, and the salt the works then makes.
struct Case {
    std::string change;
    /// Salt a year, kilograms, and its change from the works as it stands, a share.
    double salt;
    double against;
};

/// The salt the works can make as it stands and under each of a set of changes: rain halved and
/// half again, wind and sunshine a fifth and a tenth either way, the air two degrees warmer and
/// cooler, the air's humidity five points either way, no seepage and twice it, and an intake a
/// tenth weaker. The first case is the works as it stands.
std::vector<Case> cases(const works::Works& w, const climate::Climate& c);

}  // namespace bl::sensitivity
