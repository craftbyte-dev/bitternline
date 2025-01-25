#pragma once

#include "bitternline/seawater.hpp"

namespace bl::activity {

/// The sum of the molalities of every ion, mol/kg.
double total_molality(const Brine& b);

/// The brine's osmotic coefficient, fitted to sodium chloride solutions (0.94 at 1 mol/kg, 1.27
/// at saturation) with a term for the doubly charged ions that makes a magnesium bittern hold its
/// water harder.
double osmotic_coefficient(const Brine& b);

/// The brine's water activity: the share of pure water's vapour pressure it has. Seawater is at
/// 0.98, a brine saturated with salt near 0.75 and the last bitterns below 0.5.
double water_activity(const Brine& b);

/// The vapour pressure over pure water at a temperature, kPa, by Tetens's formula.
double saturation_pressure(double celsius);

/// The vapour pressure over the brine at a temperature, kPa.
double vapour_pressure(const Brine& b, double celsius);

/// How fast the brine evaporates against fresh water at the same temperature in air of a
/// relative humidity, from the vapour pressure each has over the air's: one for fresh water, less
/// for brine, nothing once the air's humidity reaches the brine's water activity, below nothing
/// when the brine takes water from damp air.
double evaporation_ratio(const Brine& b, double humidity);

}  // namespace bl::activity
