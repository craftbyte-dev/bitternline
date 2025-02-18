#pragma once

#include <optional>
#include <vector>

#include "bitternline/minerals.hpp"
#include "bitternline/seawater.hpp"

namespace bl::path {

/// How seawater is evaporated along its path.
struct Options {
    /// The brine's temperature, C, which sets how much of each mineral it holds.
    double celsius = 25;
    /// The salinity of the seawater taken in, g/kg.
    double salinity = 35.16504;
};

/// The brine where it reaches a strength, starting from a cubic metre of seawater.
struct Stage {
    double baume;
    /// Specific gravity at 20 C.
    double gravity;
    /// Grams of salts in a kilogram.
    double salinity;
    /// Times stronger than standard seawater.
    double concentration;
    /// Cubic metres of brine left from the cubic metre taken in.
    double volume;
    /// Kilograms of water the sun has taken so far.
    double evaporated;
    /// Moles of each mineral laid down since the stage before, and since the start.
    Deposit laid;
    Deposit total;
    /// The brine itself.
    Brine brine;
};

/// Evaporates a cubic metre of seawater and stops at each strength in `marks`, degrees Baume in
/// rising order, its crystals left behind as they form. The first stage is the seawater itself.
/// Throws DesignError for marks not rising, below the seawater's strength, or beyond any the brine
/// can reach before the last bittern salt comes out.
std::vector<Stage> evaporate(const std::vector<double>& marks, const Options& options = {});

/// A kilogram of the brine of a salinity: seawater thinned when it is weaker than the intake,
/// the brine the intake leaves when evaporated to it, its crystals left behind, when stronger.
Brine brine_at(double salinity, const Options& options = {});

/// The strength, degrees Baume, at which a mineral starts to come out of the seawater, or nothing
/// when it never does before the last bittern: warm brine holds its sylvite to the end.
std::optional<double> onset(Mineral m, const Options& options = {});

/// What a cubic metre of seawater lays down between two strengths, as in a crystallizer filled at
/// the first and drained at the second.
struct Between {
    /// Moles of each mineral.
    Deposit laid;
    /// Cubic metres of brine coming in at the first strength and going out at the second.
    double brine_in;
    double brine_out;
    /// Kilograms of water the sun takes in between.
    double evaporated;
};

Between between(double from_baume, double to_baume, const Options& options = {});

}  // namespace bl::path
