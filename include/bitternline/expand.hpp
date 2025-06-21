#pragma once

#include <map>
#include <string>

#include "bitternline/climate.hpp"
#include "bitternline/works.hpp"

namespace bl::expand {

/// A works grown to make more salt.
struct Plan {
    /// The works as grown.
    works::Works grown;
    /// The water surface each pond gains, square metres, by name.
    std::map<std::string, double> added;
    /// The salt it then makes in a year, kilograms.
    double salt;
};

/// Grows a works, a step at a time, by enlarging every pond working in the band of strengths
/// that holds it back by a tenth, until it makes `target` kilograms of salt a year. Throws
/// DesignError when a hundred steps do not get there.
Plan to(const works::Works& w, const climate::Climate& c, double target);

}  // namespace bl::expand
