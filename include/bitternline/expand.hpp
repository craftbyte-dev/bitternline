#pragma once

#include <map>
#include <string>
#include <vector>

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
/// that holds it back by `step`, a tenth unless given, until it makes `target` kilograms of salt
/// a year. Throws DesignError for a step outside 1 to 100 per cent, or when a hundred steps do
/// not get there.
Plan to(const works::Works& w, const climate::Climate& c, double target, double step = 0.1);

/// What lining one leaking pond does for a works.
struct Lining {
    /// The pond lined.
    std::string pond;
    /// The salt the works makes a year with only that pond lined, kilograms.
    double salt;
};

/// For each pond before the bittern that loses more than `lined` metres a day through its floor,
/// the salt the works makes with that pond alone lined down to it, the most gained first.
/// Throws DesignError for a lined seepage below nothing.
std::vector<Lining> linings(const works::Works& w, const climate::Climate& c,
                            double lined = 0.0002);

}  // namespace bl::expand
