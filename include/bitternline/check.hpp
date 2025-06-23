#pragma once

#include <string>
#include <vector>

#include "bitternline/climate.hpp"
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

/// The same, with what the site's climate adds: a crystallizer whose brine the rain outweighs
/// over the year, a drying season of fewer than four months, a bittern pond too small to dry the
/// bittern it is sent, an intake pond that holds the whole works back, and a tidal gate that
/// lets in less seawater than the works takes, on the mean day or at neaps.
std::vector<Finding> review(const works::Works& w, const climate::Climate& c);

/// The level an intake pond is held at, metres above the works' datum: the first intake pond's
/// floor and depth, or the tidal gate's sill when its floor is not given.
double intake_level(const works::Works& w);

}  // namespace bl::check
