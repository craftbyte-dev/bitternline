#pragma once

#include <string>
#include <vector>

#include "bitternline/climate.hpp"
#include "bitternline/works.hpp"

namespace bl::cost {

/// What a works' running costs, in whatever money the prices are given in.
struct Prices {
    /// A kilowatt hour of electricity.
    double energy = 0.15;
    /// How far seawater is lifted into the works, metres, and the pumps' efficiency.
    double intake_lift = 2;
    double efficiency = 0.7;
    /// The harvester's rate, tonnes an hour, and an hour of it with its driver.
    double harvest_rate = 150;
    double harvest_hour = 120;
    /// Washing a tonne of salt.
    double wash = 1.5;
    /// Keeping up a kilometre of dike for a year, and the wind it is built for, m/s.
    double dike_km = 2000;
    double wind = 15;
};

/// What a works uses in a year to run at its capacity.
struct Use {
    /// Electricity to pump its seawater in and to lift brine between its ponds, kWh.
    double intake_kwh;
    double lift_kwh;
    /// The harvester's hours, the salt stacked dry, tonnes, and the kilometres of its dikes.
    double harvest_hours;
    double salt;
    double dike_km;
};

/// The year's use of a works at its capacity on its climate, the intake's lift its own when the
/// works file gives the sea's level and the price's when not.
Use use(const works::Works& w, const climate::Climate& c, const Prices& p = {});

/// What burning and generating cost the air.
struct Emissions {
    /// Kilograms of carbon dioxide for each kWh drawn from the grid, and for each litre of
    /// diesel the harvester burns, and the litres it burns an hour.
    double grid = 0.4;
    double diesel = 2.68;
    double litres_an_hour = 35;
};

/// One line of the costs.
struct Item {
    std::string what;
    /// The year's cost.
    double cost;
};

/// The year's costs of running a works at its capacity on its climate: pumping its seawater in,
/// lifting brine between ponds whose floors the file gives, harvesting and washing its salt, and
/// keeping up its dikes. Throws DesignError for prices below nothing.
std::vector<Item> year(const works::Works& w, const climate::Climate& c, const Prices& p = {});

}  // namespace bl::cost
