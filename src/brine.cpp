#include "bitternline/brine.hpp"

#include <cmath>
#include <string>

#include "bitternline/error.hpp"
#include "bitternline/text.hpp"

namespace bl::brine {

double water_density(double celsius) {
    // Tanaka, Girard, Davis, Peuto and Bignell (2001), for air free water
    constexpr double a1 = -3.983035;
    constexpr double a2 = 301.797;
    constexpr double a3 = 522528.9;
    constexpr double a4 = 69.34881;
    constexpr double a5 = 999.974950;
    double t = celsius;
    return a5 * (1 - (t + a1) * (t + a1) * (t + a2) / (a3 * (t + a4)));
}

double gravity20(double salinity) {
    // through 1.0247 at 35 g/kg and 1.215 at 275, where halite starts to come out
    constexpr double a = 6.94615e-4;
    constexpr double b = 3.171e-7;
    return 1 + a * salinity + b * salinity * salinity;
}

double expansion(double salinity) {
    return 2.1e-4 + 9e-7 * salinity;
}

double density(double salinity, double celsius) {
    return water_density(20) * gravity20(salinity) * (1 - expansion(salinity) * (celsius - 20));
}

double salinity(double rho, double celsius) {
    double lo = 0;
    double hi = most_salinity;
    if (!(rho >= density(lo, celsius))) {
        throw DesignError("a density of " + text::fixed(rho, 1) +
                          " kg/m3 is lighter than fresh water at " + text::fixed(celsius, 0) +
                          " C");
    }
    if (rho > density(hi, celsius)) {
        throw DesignError("a density of " + text::fixed(rho, 1) +
                          " kg/m3 is heavier than any brine seawater leaves");
    }
    // density rises with salinity at any temperature a pond sees, so halving finds it
    for (int i = 0; i < 80; ++i) {
        double mid = (lo + hi) / 2;
        (density(mid, celsius) < rho ? lo : hi) = mid;
    }
    return (lo + hi) / 2;
}

double grams_per_litre(double salinity, double celsius) {
    return salinity * density(salinity, celsius) / 1000;
}

double from_grams_per_litre(double grams, double celsius) {
    // grams in a litre rise with salinity, so halving finds the salinity that gives them
    double lo = 0;
    double hi = most_salinity;
    if (!(grams >= 0 && grams <= grams_per_litre(hi, celsius))) {
        throw DesignError("no brine holds " + text::fixed(grams, 1) + " g/L");
    }
    for (int i = 0; i < 80; ++i) {
        double mid = (lo + hi) / 2;
        (grams_per_litre(mid, celsius) < grams ? lo : hi) = mid;
    }
    return (lo + hi) / 2;
}

double modulus(Scale scale) {
    return scale == Scale::american ? 145.0 : 144.3;
}

double baume(double gravity, Scale scale) {
    if (!(gravity > 0)) {
        throw DesignError("a specific gravity is more than nothing");
    }
    return modulus(scale) - modulus(scale) / gravity;
}

double gravity_from_baume(double degrees, Scale scale) {
    double m = modulus(scale);
    if (!(degrees < m)) {
        throw DesignError(text::fixed(degrees, 1) + " Be is beyond the scale, whose modulus is " +
                          text::fixed(m, 1));
    }
    return m / (m - degrees);
}

double from_baume(double degrees) {
    return salinity(gravity_from_baume(degrees) * water_density(20), 20);
}

Reading correct(double gravity, double celsius, const Hydrometer& h) {
    if (!(celsius > -10 && celsius < 60)) {
        throw DesignError("a brine is read between -10 and 60 C, not at " +
                          text::fixed(celsius, 1) + " C");
    }
    // the glass has grown, so it sinks further and shows a lower gravity than the brine's
    double rho = gravity * water_density(h.reference) / (1 + h.glass * (celsius - h.reference));
    double s = salinity(rho, celsius);
    return Reading{s, rho, density(s, h.reference) / water_density(h.reference)};
}

double parse_strength(std::string_view input) {
    std::string_view t = text::trim(input);
    std::size_t split = 0;
    for (std::size_t i = t.size(); i > 0; --i) {
        if (text::number(t.substr(0, i))) {
            split = i;
            break;
        }
    }
    if (split == 0) {
        throw InputError("a brine's strength needs a number, not " + std::string(t));
    }
    double v = *text::number(t.substr(0, split));
    std::string unit = text::lower(text::trim(t.substr(split)));
    try {
        if (unit.empty() || unit == "be" || unit == "baume") {
            return from_baume(v);
        }
        if (unit == "sg") {
            return salinity(v * water_density(20), 20);
        }
        if (unit == "g/kg" || unit == "ppt") {
            if (!(v >= 0 && v <= most_salinity)) {
                throw DesignError("no brine holds " + text::fixed(v, 1) + " g/kg");
            }
            return v;
        }
        if (unit == "g/l") {
            return from_grams_per_litre(v, 20);
        }
        if (unit == "kg/m3") {
            return salinity(v, 20);
        }
    } catch (const DesignError& e) {
        throw InputError(std::string(e.what()) + ", in " + std::string(t));
    }
    throw InputError(unit + " is not a measure of a brine's strength, in " + std::string(t));
}

double parse_reading(std::string_view input) {
    std::string t(text::trim(input));
    std::string unit = t.size() > 2 ? text::lower(t.substr(t.size() - 2)) : "";
    std::string figure = unit == "be" || unit == "sg" ? t.substr(0, t.size() - 2) : t;
    auto v = text::number(figure);
    if (!v) {
        throw InputError(
            "a reading is degrees Baume or a specific gravity, as 25.2Be or 1.21sg, "
            "not " +
            t);
    }
    try {
        return unit == "sg" ? *v : gravity_from_baume(*v);
    } catch (const DesignError& e) {
        throw InputError(std::string(e.what()) + ", in " + t);
    }
}

std::string show_strength(double s) {
    double g = gravity20(s);
    return text::fixed(baume(g), 1) + " Be (" + text::fixed(g, 4) + " sg, " + text::fixed(s, 1) +
           " g/kg)";
}

}  // namespace bl::brine
