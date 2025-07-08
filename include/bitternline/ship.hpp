#pragma once

namespace bl::ship {

/// The ships salt is loaded into at the works' jetty, and the terms they come on.
struct Berth {
    /// The cargo a ship takes, kilograms.
    double cargo;
    /// The shiploader's rate, kg/s, and the share of the time at berth it runs, from 0 to 1.
    double rate;
    double running = 0.7;
    /// The hours a ship takes to come alongside and leave, and the loading the charter allows,
    /// kilograms a day.
    double warping = 4;
    double terms = 0;
    /// What a day over the allowed time costs, and what a day saved earns back.
    double demurrage = 0;
    double despatch = 0;
};

/// A year of ships at the berth.
struct Year {
    /// The ships a year's salt fills, the last one part loaded.
    int ships;
    /// The days one full ship is at the berth.
    double berth_days;
    /// The share of the year the berth has a ship at it.
    double occupancy;
    /// The days the charter allows to load a ship, or nothing without terms.
    double laytime;
    /// What the year's ships cost in demurrage, less the despatch they earn, a full ship's worth
    /// each.
    double demurrage;
    /// The salt that must stand ready on the stockpile when a ship comes, kilograms: its cargo
    /// less what the works makes while it loads.
    double ready;
};

/// Works out the ships to carry `mass` kilograms of salt a year from a berth. Throws DesignError
/// for a mass, cargo or rate of no more than nothing, a running share outside 0 to 1, or a year
/// of ships the berth cannot hold; and for figures that are not numbers.
Year of(double mass, const Berth& b);

}  // namespace bl::ship
