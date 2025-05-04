#pragma once

#include <vector>

#include "bitternline/minerals.hpp"
#include "bitternline/seawater.hpp"

namespace bl::mixing {

/// A volume of brine of a salinity, as drawn from a pond.
struct Parcel {
    /// Grams of salts in a kilogram.
    double salinity;
    /// Cubic metres.
    double volume;
};

/// Brines poured together.
struct Mixed {
    Brine brine;
    /// Cubic metres of the mixture once what it lays down has come out.
    double volume;
    double baume;
    /// Moles of each mineral the mixture lays down, as when a magnesium bittern is run into a
    /// brine near saturation and salts it out.
    Deposit laid;
};

/// Pours parcels of seawater brine together at a temperature, each of the brine evaporating
/// seawater leaves at its strength. Throws DesignError for no parcels or a volume that is not
/// more than nothing.
Mixed mix(const std::vector<Parcel>& parcels, double celsius = 25);

/// What rain does to a pond.
struct Rained {
    double baume_before;
    double baume_after;
    /// The brine's depth after the rain, metres.
    double depth;
    /// Salt taken back from the floor, kg on each square metre.
    double dissolved;
    /// The floor's crust left, metres.
    double crust;
};

/// Rain of so many metres on brine of a salinity so deep, metres, standing on a crust of salt so
/// thick, metres, at a temperature: the brine thins, and if it falls short of saturation it takes
/// salt back from the crust until it is saturated again or the crust is gone.
Rained rain_on(double salinity, double depth, double rain, double crust = 0, double celsius = 25);

/// Bittern let back into the sea.
struct Outfall {
    /// Parts of seawater each part of bittern, by weight, must be mixed into.
    double dilution;
    /// The mixture's salinity, g/kg, and how much denser it is than the sea, kg/m3, so how
    /// readily the plume sinks to the bed.
    double salinity;
    double heavier;
};

/// The mixing that brings bittern of a salinity within `excess` g/kg of the sea's: the sea at
/// `sea` g/kg, both at a temperature. Throws DesignError for an excess that is not more than
/// nothing, or a bittern no stronger than the sea.
Outfall outfall(double bittern, double excess = 2, double sea = 35.16504, double celsius = 20);

}  // namespace bl::mixing
