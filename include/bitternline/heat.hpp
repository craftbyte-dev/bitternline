#pragma once

#include "bitternline/climate.hpp"

namespace bl::heat {

/// The parts of a pond's daily energy balance at its brine's temperature, MJ/m2 a day.
struct Balance {
    /// The brine's temperature, C.
    double celsius;
    /// Sunlight taken in, and long wave radiation from the sky in and from the brine out.
    double solar;
    double sky;
    double emitted;
    /// The heat carried off by evaporation and by the air.
    double latent;
    double sensible;
};

/// The temperature, C, at which a pond of brine of a water activity sheds by day all the energy
/// it takes in, on a mean day of a month: absorbed sunlight and the sky's long wave radiation in,
/// its own radiation, its evaporation by Dalton's law with Penman's wind function, and warmth
/// given to the air by Bowen's ratio out. A strong brine evaporates less and so runs warmer.
Balance equilibrium(const climate::Climate& c, int month, double water_activity = 1,
                    double albedo = 0.08);

}  // namespace bl::heat
