#include "bitternline/seepage.hpp"

#include <cmath>
#include <string>

#include "bitternline/brine.hpp"
#include "bitternline/error.hpp"
#include "bitternline/text.hpp"
#include "bitternline/units.hpp"

namespace bl::seepage {

double water_viscosity(double celsius) {
    double k = celsius + 273.15;
    return 2.414e-5 * std::pow(10.0, 247.8 / (k - 140));
}

double relative_viscosity(double salinity) {
    return 1 + 0.0021 * salinity + 4.6e-6 * salinity * salinity;
}

double rate(const Liner& liner, double depth, double salinity, double celsius) {
    if (!(liner.conductivity > 0 && liner.conductivity < 1e-3)) {
        throw DesignError("a liner's conductivity is between nothing and 0.001 m/s, not " +
                          text::fixed(liner.conductivity * 1e9, 3) + "e-9");
    }
    if (!(liner.thickness > 0)) {
        throw DesignError("a liner is more than nothing thick");
    }
    if (!(depth >= 0)) {
        throw DesignError("brine stands no less than nothing deep");
    }
    // the conductivity to fresh water at 20 C, scaled for the brine's weight and its viscosity
    double rho = brine::density(salinity, celsius) / brine::water_density(20);
    double mu = water_viscosity(celsius) * relative_viscosity(salinity) / water_viscosity(20);
    double k = liner.conductivity * rho / mu;
    double gradient = (depth + liner.thickness) / liner.thickness;
    return k * gradient * units::day;
}

double thickness_for(double target, double conductivity, double depth, double salinity,
                     double celsius) {
    if (!(target > 0)) {
        throw DesignError("a seepage aimed at is more than nothing");
    }
    // the leak through a floor of unit gradient, which no thickness gets below
    double floor = rate({conductivity, 1e9}, depth, salinity, celsius);
    if (!(target > floor * (1 + 1e-9))) {
        throw DesignError("no thickness of this clay holds the leak to " +
                          text::fixed(1000 * target, 2) + " mm a day; even a deep floor passes " +
                          text::fixed(1000 * floor, 2));
    }
    // target = k (depth + L) / L, so L = k depth / (target - k)
    return floor * depth / (target - floor);
}

double salt_lost(double r, double area, double salinity, double celsius) {
    return r * area * brine::density(salinity, celsius) * salinity / 1000;
}

}  // namespace bl::seepage
