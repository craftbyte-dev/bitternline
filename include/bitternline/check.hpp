#pragma once

#include <string>
#include <vector>

#include "bitternline/works.hpp"

namespace bl::check {

/// Something in a works file a salt maker should look at.
struct Finding {
    /// The pond it is about, or nothing for the works as a whole.
    std::string pond;
    std::string message;
};

/// Reviews a works file: concentrators run past the strength salt starts at, crystallizers fed
/// brine too weak or run on into the magnesium salts, ponds worked too deep or too shallow for
/// their stage, high seepage, a crystallizer area out of proportion, no crystallizer at all, and
/// brine run back from a later stage to an earlier one.
std::vector<Finding> review(const works::Works& w);

}  // namespace bl::check
