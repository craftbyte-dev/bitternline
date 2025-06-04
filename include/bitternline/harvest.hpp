#pragma once

#include <vector>

namespace bl::harvest {

/// How a season's salt is lifted, washed and stacked.
struct Options {
    /// The salt floor left on the crystallizer bed under the machines, metres.
    double floor = 0.08;
    /// The share of a fresh crust that is brine between the crystals.
    double porosity = 0.3;
    /// The share of the salt lifted that is left behind, crushed into the floor or spilt.
    double loss = 0.12;
    /// The share the washer dissolves as it rinses the bittern off the crystals.
    double wash = 0.06;
    /// The water the washed salt still holds, a share of its wet weight.
    double moisture = 0.03;
    /// Whether this is the first season, which lays the floor before any salt is lifted.
    bool first = false;
};

/// The thickness of crust a weight of salt lays on an area, metres.
double crust(double kilograms, double area, double porosity = 0.3);

/// What a season's crystallization gives at harvest.
struct Harvest {
    /// The crust laid over the season, metres.
    double crust;
    /// The salt laid down, and what goes to build the floor, kilograms.
    double laid;
    double into_floor;
    /// The salt lifted, left behind, dissolved in washing, and stacked dry.
    double lifted;
    double lost;
    double washed_away;
    double dry;
    /// The stacked salt with its moisture, kilograms.
    double wet;
};

/// A season's harvest of `kilograms` of salt laid on `area` square metres of crystallizer. Throws
/// DesignError for an area or a weight that is not more than nothing, or shares out of range.
Harvest season(double kilograms, double area, const Options& options = {});

/// A month of a crystallizer's crop.
struct Month {
    int month;
    /// The salt laid that month, less what rain took back, kilograms.
    double laid;
    /// The crust on the floor at the month's end, metres, after any harvest.
    double crust;
    /// The salt lifted that month, kilograms.
    double lifted;
};

/// A year's harvests: the salt each month lays on so much crystallizer, the crust it builds, and
/// a harvest whenever the crust reaches `lift_at` metres, which lifts all of it. Rain may take a
/// crust back, never below nothing.
std::vector<Month> calendar(const std::vector<double>& monthly_salt, double area, double lift_at,
                            double porosity = 0.3, int first_month = 1);

/// One crystallizer's turn in a harvest.
struct Turn {
    /// Its crop, kilograms, and the days from the harvest's start it begins and ends on.
    double crop;
    double from;
    double to;
};

/// Lifts crops one after another with a harvester that lifts `rate` kilograms a day, and gives
/// each its turn. Throws DesignError for a rate that is not more than nothing.
std::vector<Turn> rotation(const std::vector<double>& crops, double rate);

/// A stockpile of salt laid as a long ridge with cone ends at its angle of repose.
struct Stockpile {
    /// Cubic metres of salt.
    double volume;
    /// Its height and the length of its ridge, metres.
    double height;
    double length;
};

/// The stockpile of so many kilograms of salt at a bulk density, kg/m3, and an angle of repose,
/// degrees, on a base so many metres wide.
Stockpile stack(double kilograms, double bulk = 1250, double repose = 37, double width = 20);

/// The ground a stockpile stands on, square metres: its ridge and the circle of its cone ends,
/// or the cone alone for a heap too small for a ridge.
double footprint(const Stockpile& s, double width = 20, double repose = 37);

/// The salt rain carries off an uncovered stockpile, kilograms: the rain falling on its footprint
/// runs off saturated to a share `wetting` of what it could dissolve, as a crust soon forms that
/// sheds most of it.
double rain_loss(const Stockpile& s, double rain, double width = 20, double repose = 37,
                 double wetting = 0.25);

}  // namespace bl::harvest
