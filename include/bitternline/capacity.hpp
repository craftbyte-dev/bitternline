#pragma once

#include <array>
#include <string>
#include <vector>

#include "bitternline/climate.hpp"
#include "bitternline/works.hpp"

namespace bl::capacity {

/// What one pond can do over a year.
struct PondLoad {
    const works::Pond* pond;
    /// The water activity of its brine halfway between the strengths it takes in and lets out.
    double activity;
    /// The year's net evaporation from it, metres.
    double evaporation;
    /// Cubic metres of water it takes off each cubic metre of seawater that passes through it.
    double water;
    /// The seawater it could serve in a year, cubic metres, were it alone at its strength.
    double seawater;
    /// The seawater whose salts seep out through its floor over a year, cubic metres.
    double lost;
    /// The share of that it works at when the works runs as hard as its narrowest stage allows;
    /// over one for a bittern pond that cannot take all the bittern, the rest let out to sea.
    double used;
};

/// What a works can make, and what holds it back.
struct Capacity {
    std::vector<PondLoad> ponds;
    /// Seawater the works can take in over a year, cubic metres.
    double seawater;
    /// The seawater whose salts seep out of the ponds before the bittern, cubic metres.
    double lost;
    /// The strengths, degrees Baume, of the band of the train that limits it.
    double narrow_from;
    double narrow_to;
    /// Salt a cubic metre of seawater gives between the crystallizers' strengths, kilograms.
    double salt_per_m3;
    /// Salt the works can make in a year, kilograms.
    double salt;
};

/// Works out how much seawater each pond can serve on a site's climate, and from the band of
/// strengths with the least room across all the ponds that work in it, the seawater and salt of
/// the whole works; bittern ponds hold none of it back. Brine seeping through a pond's floor is
/// lost to every pond after it, so the bands after a leaking pond see less seawater than was taken
/// in, and the salt is what reaches the crystallizers less half of what seeps from them. Brine
/// chemistry is taken at `celsius`. Throws DesignError for a band of strengths between the intake
/// and the last pond that no pond works in.
Capacity of(const works::Works& w, const climate::Climate& c, double celsius = 25);

/// The same with the works running only in the months marked, January first, and resting
/// through the rest, their rain and sun alike left out.
Capacity of(const works::Works& w, const climate::Climate& c, const std::array<bool, 12>& months,
            double celsius = 25);

}  // namespace bl::capacity
