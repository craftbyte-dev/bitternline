#include "bitternline/settling.hpp"

#include <algorithm>

#include "bitternline/brine.hpp"
#include "bitternline/error.hpp"
#include "bitternline/seepage.hpp"
#include "bitternline/units.hpp"

namespace bl::settling {

double speed(double size, double density, double salinity, double celsius) {
    if (!(size > 0 && size < 1e-3)) {
        throw DesignError("Stokes's law holds for grains under a millimetre across");
    }
    double rho = brine::density(salinity, celsius);
    if (!(density > rho)) {
        throw DesignError("a grain lighter than the brine floats rather than sinks");
    }
    double mu = seepage::water_viscosity(celsius) * seepage::relative_viscosity(salinity);
    return units::gravity * size * size * (density - rho) / (18 * mu);
}

double held(double v, double area, double flow) {
    if (!(area > 0 && flow > 0)) {
        throw DesignError("a basin's area and the flow through it are more than nothing");
    }
    return std::min(1.0, std::max(0.0, v) * area / flow);
}

}  // namespace bl::settling
