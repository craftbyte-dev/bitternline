#pragma once

#include <array>

#include "bitternline/climate.hpp"

namespace bl::evaporation {

/// The day of the year in the middle of a month, January's 15th being day 15.
int mid_month_day(int month);

/// Solar radiation at the top of the atmosphere over a day, MJ/m2, FAO 56's equation 21.
double extraterrestrial(double latitude, int day);

/// The hours from sunrise to sunset.
double daylength(double latitude, int day);

/// The wind at 2 m from one measured at a height, by FAO 56's logarithmic profile.
double wind_at_two_metres(double wind, double height);

/// The air's pressure at an elevation, kPa.
double air_pressure(double elevation);

/// The parts of a day's evaporation from a pond, metres of water a day.
struct Day {
    /// Solar radiation reaching the ground and the net radiation the water keeps, MJ/m2.
    double solar;
    double net;
    /// What the sun's energy evaporates and what the wind carries off.
    double radiative;
    double aerodynamic;
    /// The two together.
    double total;
};

/// What a pond of water of an activity evaporates on a mean day of a month by Penman's equation:
/// the net radiation from sunshine or measured radiation by FAO 56, the wind function of Penman
/// (1956), and the slope and vapour pressure over the water scaled by its activity as Calder and
/// Neal (1984) did for brine. `albedo` is the share of sunlight the water reflects.
Day penman(const climate::Climate& c, int month, double water_activity = 1, double albedo = 0.08);

/// What a class A pan's evaporation says of a pond's, the pan's being the larger.
inline constexpr double pan_coefficient = 0.7;

/// Penman's evaporation set beside a site's pan readings.
struct PanFit {
    /// Each month's evaporation from fresh water by Penman and from the pan, metres.
    std::array<double, 12> penman;
    std::array<double, 12> pan;
    /// The pan coefficient that makes the pan's year match Penman's, and how far a month's pan
    /// times it strays from Penman's on the root mean square, metres.
    double coefficient;
    double scatter;
};

/// Fits a pan coefficient to a climate table that has pan readings. Throws DesignError when it
/// has none.
PanFit fit_pan(const climate::Climate& c, double albedo = 0.08);

}  // namespace bl::evaporation
