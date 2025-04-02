#pragma once

#include <string_view>
#include <vector>

namespace bl::biology {

/// Life that a saltworks' brine supports at some strengths, and what it does for the works.
struct Life {
    std::string_view name;
    /// What it does for the works.
    std::string_view role;
    /// The salinity it lives in, grams in a litre of brine, from and to.
    double from;
    double to;
};

/// The life of a saltworks from the intake to the crystallizers, in the order the brine meets it.
const std::vector<Life>& all();

/// What lives in brine of so many grams of salts in a litre.
std::vector<Life> living(double grams_per_litre);

}  // namespace bl::biology
