#include "bitternline/activity.hpp"

#include <algorithm>
#include <cmath>

#include "bitternline/error.hpp"
#include "bitternline/text.hpp"

namespace bl::activity {

double total_molality(const Brine& b) {
    double sum = 0;
    for (std::size_t i = 0; i < ion_count; ++i) {
        sum += b.molality(static_cast<Ion>(i));
    }
    return sum;
}

double osmotic_coefficient(const Brine& b) {
    double m = total_molality(b);
    // for sodium chloride the ionic strength is half the total molality, so the last term counts
    // only the magnesium, calcium and sulphate
    double doubly = std::max(0.0, b.ionic_strength() - m / 2);
    return std::min(3.0, 0.869 + 0.0334 * m + 0.12 * doubly);
}

double water_activity(const Brine& b) {
    constexpr double water_kg_per_mol = 0.0180153;
    return std::exp(-water_kg_per_mol * osmotic_coefficient(b) * total_molality(b));
}

double saturation_pressure(double celsius) {
    if (!(celsius > -40 && celsius < 100)) {
        throw DesignError("a vapour pressure is taken between -40 and 100 C, not at " +
                          text::fixed(celsius, 1) + " C");
    }
    return 0.6108 * std::exp(17.27 * celsius / (celsius + 237.3));
}

double vapour_pressure(const Brine& b, double celsius) {
    return water_activity(b) * saturation_pressure(celsius);
}

double evaporation_ratio(const Brine& b, double humidity) {
    if (!(humidity >= 0 && humidity < 1)) {
        throw DesignError("a relative humidity is from 0 up to but not 100 per cent, not " +
                          text::fixed(100 * humidity, 1));
    }
    return (water_activity(b) - humidity) / (1 - humidity);
}

}  // namespace bl::activity
