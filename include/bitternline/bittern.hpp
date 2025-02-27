#pragma once

#include "bitternline/minerals.hpp"

namespace bl::bittern {

/// What a cubic metre of bittern holds, kilograms.
struct Contents {
    double magnesium;
    double potassium;
    double sulphate;
    double bromide;
    double sodium_chloride;
    /// The same as the salts they could be taken out as: the sulphate as magnesium sulphate, the
    /// rest of the magnesium as its chloride, the potassium as its chloride, and the bromide as
    /// bromine.
    double magnesium_sulphate;
    double magnesium_chloride;
    double potassium_chloride;
    double bromine;
};

/// What a cubic metre of the bittern evaporating seawater leaves at a strength holds.
Contents of(double baume, double celsius = 25);

/// A cubic metre of bittern evaporated further in a bittern pond.
struct Further {
    /// Moles of each mineral laid down, and the cubic metres of bittern left.
    Deposit laid;
    double left;
};

/// Evaporates a cubic metre of bittern from one strength to another. Throws DesignError for
/// strengths not rising, or beyond the last bittern.
Further evaporate(double from_baume, double to_baume, double celsius = 25);

}  // namespace bl::bittern
