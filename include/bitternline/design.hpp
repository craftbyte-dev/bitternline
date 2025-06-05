#pragma once

#include <array>
#include <vector>

#include "bitternline/climate.hpp"
#include "bitternline/minerals.hpp"

namespace bl::design {

/// How a works is laid out for design.
struct Options {
    /// The salinity of the seawater taken in, g/kg.
    double intake = 35.16504;
    /// The strengths, degrees Baume, at which the concentrators hand brine on to the next, rising.
    std::vector<double> marks{7, 12, 18};
    /// The strength brine goes into the crystallizers at and is let out at as bittern.
    double crystallize_in = 25.7;
    double crystallize_out = 29;
    /// The temperature the brine's chemistry is taken at, C.
    double celsius = 25;
    /// The share of sunlight the ponds reflect.
    double albedo = 0.08;
    /// What every pond loses through its floor, metres of brine a day.
    double seepage = 0;
    /// The share of the works' land that dikes and channels take.
    double dikes = 0;
};

/// The year's evaporation from a pond of brine of a water activity less the rain on it, metres.
double net_evaporation(const climate::Climate& c, double water_activity, double albedo = 0.08);

/// The same over only the months marked, January first.
double net_evaporation(const climate::Climate& c, double water_activity, double albedo,
                       const std::array<bool, 12>& months);

/// One stage of the train: the ponds that take brine from one strength to the next.
struct Stage {
    double from;
    double to;
    bool crystallizer;
    /// Cubic metres of water the stage takes off each cubic metre of seawater.
    double water;
    /// The water activity of the brine halfway through it.
    double activity;
    /// Its year's net evaporation, metres.
    double evaporation;
    /// The water surface it needs, square metres.
    double area;
    /// Cubic metres of seawater a year whose salts seep out of it.
    double lost;
    /// Cubic metres of seawater a year whose brine passes through it.
    double through;
};

/// The strengths, degrees Baume, at which `stages` concentrator stages each take off an equal
/// share of the water between the intake and the crystallizers. Throws DesignError for fewer
/// than one stage or more than twelve.
std::vector<double> even_marks(int stages, const Options& options = {});

/// A works laid out for a year's salt.
struct Plan {
    std::vector<Stage> stages;
    /// Kilograms of salt each cubic metre of seawater gives in the crystallizers.
    double salt_per_m3;
    /// Cubic metres of seawater taken in over the year.
    double seawater;
    /// What else the crystallizers lay down with the salt, kilograms over the year.
    Deposit with_salt;
    /// The bittern let out of the crystallizers over the year, cubic metres.
    double bittern;

    /// The seawater whose salts seep away over the year, cubic metres.
    double lost;
    /// The land the works takes, dikes and channels with its water.
    double gross_area;

    double total_area() const;
    double crystallizer_area() const;
};

/// Lays out the stages that make `production` kilograms of salt a year on a site's climate.
/// With seepage, each stage must pass the seawater its floor loses as well as what the stages
/// after it need, working back from the crystallizers. Throws DesignError for strengths out of
/// order, a crystallizer window that lays down no salt, a stage whose brine the rain dilutes
/// faster than the sun can dry it, or one that loses brine through its floor as fast as the sun
/// can concentrate it.
Plan plan(const climate::Climate& c, double production, const Options& options = {});

}  // namespace bl::design
