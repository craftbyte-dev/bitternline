#pragma once

#include <vector>

#include "bitternline/works.hpp"

namespace bl::earthworks {

/// How the dikes are built.
struct Section {
    /// The width of a dike's top, metres.
    double crest = 3;
    /// Its faces, so many horizontal to one vertical.
    double slope = 3;
    /// Height left for the dike to settle into, metres.
    double settlement = 0.1;
};

/// One pond's dikes.
struct Dike {
    const works::Pond* pond;
    /// Their height above the pond's floor, the length of its share of them, metres, and the
    /// earth in them, cubic metres.
    double height;
    double length;
    double earth;
};

/// The dikes of every pond, each taken as a square of its area whose sides it shares with its
/// neighbours, so half its perimeter is its own, high enough for its brine, its freeboard in
/// `wind` and their settlement. Throws DesignError for a section not more than nothing.
std::vector<Dike> dikes(const works::Works& w, double wind, const Section& section = {});

}  // namespace bl::earthworks
