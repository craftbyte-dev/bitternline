#pragma once

#include <array>
#include <vector>

#include "bitternline/climate.hpp"
#include "bitternline/minerals.hpp"
#include "bitternline/risk.hpp"
#include "bitternline/seawater.hpp"
#include "bitternline/works.hpp"

namespace bl::simulate {

/// How the works is run day by day.
struct Options {
    /// Years run; the last is reported, the ones before let the ponds settle into their work.
    int years = 2;
    /// Start every pond full of the brine it works on, halfway between its strengths; otherwise
    /// every pond starts full of seawater.
    bool warm = true;
    /// Take each pond's brine temperature, which sets how much salt it holds, from its heat
    /// balance at the start of each month; otherwise it is the air's and `warmer` more.
    bool heat = true;
    /// How much warmer than the air the brine is taken to be when not from its heat balance, K.
    double warmer = 2;
    /// The share of sunlight the ponds reflect.
    double albedo = 0.08;
    /// The least depth brine is drawn down to, metres.
    double least_depth = 0.05;
    /// How far over its working depth a bittern pond fills before it spills to the sea, metres.
    double spill = 0.3;
    /// How far short of its feeder's outlet strength, degrees Baume, a crystallizer that is nearly
    /// dry will take brine rather than stand empty.
    double slack = 3;
    /// Let a pond's salt floor seal it: the seepage falls towards a tenth as the crust thickens,
    /// most of the way in the first few centimetres.
    bool seal = true;
    /// The month each year of the run starts in, 1 for January; a southern site whose season
    /// runs across the new year reads best starting in its winter.
    int first_month = 1;
    /// Rain year by year from a gauge's record in place of the climate's mean rain; when given,
    /// the run lasts as many years as the record has.
    std::vector<risk::Year> record;
};

/// A pond on a day: its brine and what lies on its floor.
struct Pond {
    const works::Pond* pond;
    Brine brine;
    Deposit floor;

    /// The brine's volume and depth at a temperature.
    double volume(double celsius) const;
    double depth(double celsius) const;
    /// Its strength, degrees Baume.
    double baume() const;
};

/// What the works did over a month, cubic metres unless said.
struct Month {
    int month;
    double intake;
    double rain;
    double evaporated;
    double seeped;
    /// Bittern let out of the crystallizers and spilt from the bittern ponds to the sea.
    double bittern;
    /// Salt laid on the crystallizer floors, less what rain took back, kilograms.
    double salt;
    /// Salt laid in ponds before the crystallizers, where nobody harvests it, kilograms.
    double stray_salt;
    /// Each pond's strength and depth at the month's end, in the order of the works' train.
    std::vector<double> baume;
    std::vector<double> depth;
    /// Each pond's brine temperature over the month, C.
    std::vector<double> celsius;
};

/// The run: the last year's months, and the ponds as they stand at its end.
struct Result {
    std::vector<const works::Pond*> train;
    std::vector<Month> months;
    /// Each year's totals, every year of the run in turn.
    std::vector<Month> years;
    std::vector<Pond> ponds;
    /// The ponds as they stood at the start of the run.
    std::vector<Pond> start;
    /// Cubic metres each pond lost through its floor over the last year, in the train's order.
    std::vector<double> seeped;
    /// Moles of each ion taken in with seawater, and let out as bittern and seepage, over the
    /// whole run.
    std::array<double, ion_count> taken_in{};
    std::array<double, ion_count> let_out{};

    /// The last year's totals, summed over its months.
    Month year() const;
};

/// Runs the works day by day on the climate's mean weather of each month. Each day the sun takes
/// water from every pond by Penman's equation at its brine's water activity, rain falls on it,
/// brine seeps through its floor and minerals come out of the brine or go back into it. Then the
/// crystallizers whose brine has reached their outlet strength let it out as bittern, and each
/// pond, the last first, tops itself up to its working depth from the ponds that feed it; a
/// crystallizer only once its feeder's brine has reached the strength it passes it on at. Ponds
/// nothing feeds take seawater.
/// Throws DesignError for years that are not one or more.
Result run(const works::Works& w, const climate::Climate& c, const Options& options = {});

}  // namespace bl::simulate
