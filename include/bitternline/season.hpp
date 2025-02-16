#pragma once

#include <array>

#include "bitternline/climate.hpp"

namespace bl::season {

/// A site's year split into the months that dry a pond and those that wet it.
struct Season {
    /// Each month's evaporation from a pond of the brine and the rain on it, metres.
    std::array<double, 12> evaporation;
    std::array<double, 12> rain;
    /// The first and last months, 1 to 12, of the longest run of months in which the sun takes
    /// more than the rain gives, the run allowed to cross the new year; 0 when there is none.
    int first;
    int last;
    /// How many months the run has, and the net evaporation over them, metres.
    int months;
    double net;
    /// The net evaporation over the year, metres.
    double year;
};

/// The season of a site for a pond of brine of a water activity.
Season of(const climate::Climate& c, double water_activity = 1, double albedo = 0.08);

/// Whether a month is in the season.
bool within(const Season& s, int month);

}  // namespace bl::season
