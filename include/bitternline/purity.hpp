#pragma once

#include <array>

#include "bitternline/seawater.hpp"

namespace bl::purity {

/// How a crystallizer's crust is laid and drained.
struct Options {
    /// The crust's share of brine between its crystals.
    double porosity = 0.3;
    /// The share of that brine still held when the crust is drained and lifted.
    double retained = 0.4;
    /// The clay and sand lifted with the salt, a share of the dry weight.
    double insoluble = 0.002;
    /// The brine's temperature, C.
    double celsius = 25;
};

/// The make up of dry salt, each a share of its weight.
struct Salt {
    double sodium_chloride;
    double calcium;
    double magnesium;
    double sulphate;
    double potassium;
    double insoluble;
    /// The bittern held in a kilogram of crust as lifted, kilograms, which dries onto the salt.
    double held_brine;
};

/// The salt a crystallizer worked between two strengths, degrees Baume, gives once dried: the
/// halite and the gypsum and calcite laid with it, with the salts of the bittern its crust still
/// holds at the outlet strength, and the clay lifted with it. Throws DesignError for strengths out
/// of order or shares out of range.
Salt of_crust(double from_baume, double to_baume, const Options& options = {});

}  // namespace bl::purity
