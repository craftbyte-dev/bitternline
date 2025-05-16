#pragma once

#include <string>
#include <vector>

#include "bitternline/climate.hpp"
#include "bitternline/works.hpp"

namespace bl::byproducts {

/// How much of each by-product the works draws off.
struct Recovery {
    /// The share of the gypsum laid in the concentrators that is dug out clean.
    double gypsum = 0.5;
    /// Kilograms of dry brine shrimp cysts a hectare of fit ponds gives in a year.
    double cysts_per_ha = 20;
    /// The share of the bittern's magnesium turned to magnesia with lime, of its potassium taken
    /// as potash, and of its bromide stripped as bromine.
    double magnesia = 0.9;
    double potash = 0.6;
    double bromine = 0.85;
};

/// One by-product and the tonnes a year the works could give.
struct Product {
    std::string name;
    double tonnes;
};

/// What the works could draw off besides its salt, running at its capacity on its climate: the
/// gypsum its concentrators lay, cysts from the ponds whose brine brine shrimp live in, and
/// magnesia, potash and bromine from the bittern its crystallizers let out. Throws DesignError
/// for a recovery out of range.
std::vector<Product> of(const works::Works& w, const climate::Climate& c, const Recovery& r = {});

}  // namespace bl::byproducts
