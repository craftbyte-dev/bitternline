#pragma once

#include <vector>

#include "bitternline/climate.hpp"

namespace bl::winter {

/// A month of brine stored over the wet season.
struct Month {
    /// The month, 1 to 12.
    int month;
    /// The rain on the store and the water the sun takes from it, metres.
    double rain;
    double evaporation;
    /// The brine's depth and strength at the month's end, metres and degrees Baume.
    double depth;
    double baume;
};

/// Strong brine stored deep through the months the rain outweighs the sun, to start the
/// crystallizers early when the dry season comes.
struct Store {
    std::vector<Month> months;
    /// The brine's strength and depth when stored and when drawn.
    double baume_from;
    double depth_from;
    double baume_to;
    double depth_to;
    /// The salt laid down on the store's floor in any month the sun outweighs the rain,
    /// kilograms a square metre.
    double laid;
};

/// The strongest a store's brine is taken to run before it lays down salt, degrees Baume.
inline constexpr double saturated = 29.5;

/// Stores brine of a strength, degrees Baume, so deep, metres, from the start of month `from` to
/// the end of month `to`, 1 to 12, the run allowed to cross the new year. Each month the rain
/// thins it and the sun takes water from it as fast as its strength allows, by mass of salt and
/// water kept. Throws DesignError for a strength outside 1 to 29.5 Be, a depth outside 0.05 to
/// 10 m, a month outside 1 to 12, or a store the sun dries out.
Store over(const climate::Climate& c, double baume, double depth, int from, int to,
           double celsius = 25);

/// The same over the months after the site's longest drying season, for a crystallizer's brine,
/// until it comes again. Throws DesignError for a site with no drying season or one the year
/// round.
Store over(const climate::Climate& c, double baume, double depth);

/// The least depth, to a centimetre, that keeps the stored brine at `least` degrees Baume or
/// stronger when it is drawn. Throws DesignError when ten metres do not.
double depth_for(const climate::Climate& c, double baume, double least, int from, int to,
                 double celsius = 25);

}  // namespace bl::winter
