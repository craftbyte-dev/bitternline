#pragma once

namespace bl::seepage {

/// The viscosity of pure water at a temperature, Pa s, by Vogel's equation.
double water_viscosity(double celsius);

/// How many times more viscous than pure water a brine of a salinity is: 1.08 for seawater, 1.9
/// at halite saturation.
double relative_viscosity(double salinity);

/// A clay floor under a pond.
struct Liner {
    /// Its hydraulic conductivity to fresh water at 20 C, m/s: about 1e-9 for a well compacted
    /// clay, 1e-7 for a sandy one.
    double conductivity;
    /// Its thickness, metres.
    double thickness;
};

/// What leaks through a liner from brine standing on it, metres of brine a day. The water table
/// is taken below the liner, so the brine is driven by its depth and by its own weight through
/// the liner, Darcy's law with the conductivity scaled for the brine's density and viscosity.
double rate(const Liner& liner, double depth, double salinity, double celsius = 25);

/// The thickness of clay, metres, of a conductivity to fresh water that holds the leak from
/// brine so deep down to `target` metres a day. Throws DesignError when no thickness can, as even
/// a deep floor passes brine at its own conductivity.
double thickness_for(double target, double conductivity, double depth, double salinity,
                     double celsius = 25);

/// The salts carried out with a seepage of so many metres of brine a day from an area, kg a day.
double salt_lost(double rate, double area, double salinity, double celsius = 25);

}  // namespace bl::seepage
