#pragma once

namespace bl::haul {

/// The trucks that carry salt from the stockpile, and how they are worked.
struct Fleet {
    /// What a truck carries, kilograms.
    double payload = 25000;
    /// Its speed loaded and empty, m/s.
    double loaded_speed = 40 / 3.6;
    double empty_speed = 50 / 3.6;
    /// The time to load it at the stockpile and to tip it at the far end, seconds.
    double load = 600;
    double unload = 480;
    /// The hours a truck is worked a day, and the days a year.
    double hours = 10;
    double days = 250;
    /// What a truck burns, litres a kilometre, loaded and empty.
    double loaded_fuel = 0.38;
    double empty_fuel = 0.28;
};

/// What hauling a year's salt over a distance takes.
struct Haul {
    /// One round trip, seconds.
    double trip;
    /// The round trips one truck makes in a day, whole trips only.
    int trips_a_day;
    /// The loads a year's salt makes, the last part load counted whole.
    int loads;
    /// The trucks needed to carry it in the working days.
    int trucks;
    /// The share of the fleet's trips the salt fills, from 0 to 1.
    double used;
    /// The kilometres driven and diesel burnt in the year, litres.
    double kilometres;
    double litres;
    /// The carbon dioxide the diesel gives, kilograms, and a tonne of salt.
    double carbon;
    double carbon_a_tonne;
};

/// The diesel's carbon dioxide, kilograms a litre burnt.
inline constexpr double diesel_carbon = 2.68;

/// Works out the trucks to carry `mass` kilograms of salt a year a `distance` in metres, one way.
/// Throws DesignError for a mass or distance of no more than nothing, a fleet whose figures are
/// not more than nothing or not numbers, a trip longer than the working day, or more than ten
/// million loads.
Haul of(double mass, double distance, const Fleet& f = {});

}  // namespace bl::haul
