#pragma once

#include <string>
#include <string_view>

namespace bl::brine {

/// The absolute salinity of standard seawater, grams of dissolved salts in a kilogram.
inline constexpr double seawater_salinity = 35.16504;

/// The most salts a brine is taken to hold, grams in a kilogram: the last bittern of seawater,
/// once bischofite has come out, holds a little over 420.
inline constexpr double most_salinity = 450;

/// The density of pure water at a temperature, kg/m3, by Tanaka's formula, good from 0 to 40 C.
double water_density(double celsius);

/// The specific gravity at 20 C, against water at 20 C, of a brine holding `salinity` grams of
/// salts in a kilogram, fitted to seawater's (1.0248 at 35) and to halite saturation (1.212).
double gravity20(double salinity);

/// How much a brine's volume grows for each degree warmer, per kelvin: 0.00021 for fresh water,
/// rising with its salts to 0.00045 at halite saturation.
double expansion(double salinity);

/// A brine's density at a temperature, kg/m3.
double density(double salinity, double celsius);

/// The salinity that has a density at a temperature. Throws DesignError when the density is
/// below fresh water's or above the strongest brine's.
double salinity(double density, double celsius);

/// Grams of salts in a litre of the brine at a temperature.
double grams_per_litre(double salinity, double celsius);

/// The salinity of a brine holding so many grams of salts in a litre at a temperature. Throws
/// DesignError for more than any brine holds.
double from_grams_per_litre(double grams, double celsius = 20);

/// The two scales Baume hydrometers for liquids heavier than water are read on: the American, with
/// 145 as its modulus, and the rational scale of continental Europe with 144.3.
enum class Scale { american, rational };

/// The modulus of a scale.
double modulus(Scale scale);

/// Degrees Baume for a specific gravity.
double baume(double gravity, Scale scale = Scale::american);

/// The salinity, g/kg, of a brine of so many degrees Baume on the American scale at 20 C.
double from_baume(double degrees);

/// The specific gravity for degrees Baume. Throws DesignError for a reading at or above the
/// modulus, which no liquid has.
double gravity_from_baume(double degrees, Scale scale = Scale::american);

/// A hydrometer of glass made true at a reference temperature.
struct Hydrometer {
    /// The temperature it reads true at, C.
    double reference = 20;
    /// How much its glass grows for each degree, per kelvin.
    double glass = 2.5e-5;
};

/// What a reading taken at one temperature says about the brine.
struct Reading {
    /// The brine's salinity, g/kg.
    double salinity;
    /// Its density where it was read, kg/m3.
    double density;
    /// Its specific gravity as the hydrometer would read it at its reference temperature.
    double gravity;
};

/// Corrects a hydrometer's reading of specific gravity in a brine at `celsius` to what it would
/// read at the hydrometer's reference temperature. A warm brine is lighter and reads low, by about
/// a twentieth of a degree Baume for each degree.
Reading correct(double gravity, double celsius, const Hydrometer& h = {});

/// A brine's strength as written in a saltworks' log, read into its salinity, g/kg: degrees Baume
/// on the American scale ("25.7Be", or a bare number), specific gravity at 20 C ("1.215sg"),
/// grams in a kilogram ("272g/kg" or "272ppt"), grams in a litre at 20 C ("330g/L") or a density
/// ("1213kg/m3"). Throws InputError for anything else.
double parse_strength(std::string_view text);

/// What a hydrometer showed, read as the specific gravity on its scale: degrees Baume ("25.2Be",
/// or a bare number) or a specific gravity ("1.208sg"). Throws InputError for anything else.
double parse_reading(std::string_view text);

/// A salinity as a saltworks reads it, as "25.4 Be (1.2123 sg, 271.9 g/kg)".
std::string show_strength(double salinity);

}  // namespace bl::brine
