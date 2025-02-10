#include "bitternline/minerals.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <string>

#include "bitternline/error.hpp"
#include "bitternline/text.hpp"

namespace bl {
namespace {

constexpr double water_molar_mass = 18.0153;

struct MineralData {
    std::string_view name;
    std::string_view formula;
    double molar_mass;
    int waters;
    double density;
    // moles of Na K Mg Ca Sr Cl SO4 HCO3 Br in a formula unit; calcite takes two bicarbonates,
    // the second leaving as carbon dioxide and water
    std::array<double, ion_count> recipe;
    double product25;
};

constexpr std::array<MineralData, mineral_count> minerals{{
    {"calcite", "CaCO3", 100.087, 0, 2710, {0, 0, 0, 1, 0, 0, 0, 2, 0}, 2.56243e-07},
    {"gypsum", "CaSO4.2H2O", 172.17, 2, 2310, {0, 0, 0, 1, 0, 0, 1, 0, 0}, 4.22607e-03},
    {"halite", "NaCl", 58.443, 0, 2165, {1, 0, 0, 0, 0, 1, 0, 0, 0}, 30.9497},
    {"epsomite", "MgSO4.7H2O", 246.47, 7, 1680, {0, 0, 1, 0, 0, 0, 1, 0, 0}, 5.26636},
    {"sylvite", "KCl", 74.551, 0, 1990, {0, 1, 0, 0, 0, 1, 0, 0, 0}, 9.72962},
    {"carnallite", "KMgCl3.6H2O", 277.85, 6, 1600, {0, 1, 1, 0, 0, 3, 0, 0, 0}, 5204.84},
    {"bischofite", "MgCl2.6H2O", 203.30, 6, 1560, {0, 0, 1, 0, 0, 2, 0, 0, 0}, 598.823},
}};

const MineralData& data(Mineral m) {
    return minerals[static_cast<std::size_t>(m)];
}

// a salt's solubility in water at a temperature over its solubility at 25 C
double halite_ratio(double t) {
    auto s = [](double c) { return 35.65 + 0.0084 * c + 0.00031 * c * c; };
    return s(t) / s(25);
}

double gypsum_ratio(double t) {
    auto s = [](double c) { return 1.76 + 0.0187 * c - 0.00023 * c * c; };
    return s(t) / s(25);
}

double epsomite_ratio(double t) {
    return (22.0 + 0.55 * t) / (22.0 + 0.55 * 25);
}

double sylvite_ratio(double t) {
    return (28.0 + 0.30 * t) / (28.0 + 0.30 * 25);
}

double bischofite_ratio(double t) {
    return (52.9 + 0.12 * t) / (52.9 + 0.12 * 25);
}

double ion_product(const std::array<double, ion_count>& moles, double water,
                   const std::array<double, ion_count>& recipe) {
    double p = 1;
    for (std::size_t i = 0; i < ion_count; ++i) {
        // the counts are small whole numbers, so multiplying is quicker than a power
        double m = moles[i] / water;
        for (double k = 0; k < recipe[i]; ++k) {
            p *= m;
        }
    }
    return p;
}

std::array<double, ion_count> moles_of(const Brine& b) {
    std::array<double, ion_count> out{};
    for (std::size_t i = 0; i < ion_count; ++i) {
        out[i] = b.moles(static_cast<Ion>(i));
    }
    return out;
}

// moles of the mineral that move out of the brine (positive) or back into it (negative) to bring
// it to saturation, at most `back` going back
double shift(const Brine& b, const MineralData& d, double product, double back) {
    std::array<double, ion_count> n = moles_of(b);
    double w = b.water();
    auto at = [&](double x) {
        std::array<double, ion_count> m = n;
        for (std::size_t i = 0; i < ion_count; ++i) {
            m[i] -= d.recipe[i] * x;
        }
        return ion_product(m, w - d.waters * water_molar_mass / 1000 * x, d.recipe);
    };
    double now = ion_product(n, w, d.recipe);
    double lo = 0;
    double hi = 0;
    if (now > product) {
        hi = std::numeric_limits<double>::max();
        for (std::size_t i = 0; i < ion_count; ++i) {
            if (d.recipe[i] > 0) {
                hi = std::min(hi, n[i] / d.recipe[i]);
            }
        }
        if (d.waters > 0) {
            hi = std::min(hi, 0.999 * w / (d.waters * water_molar_mass / 1000));
        }
    } else if (now < product && back > 0) {
        if (at(-back) <= product) {
            return -back;
        }
        lo = -back;
    } else {
        return 0;
    }
    // the product falls as the mineral comes out, so halving finds where it meets saturation
    const double width = hi - lo;
    for (int i = 0; i < 200 && hi - lo > 1e-13 * width; ++i) {
        double mid = (lo + hi) / 2;
        (at(mid) > product ? lo : hi) = mid;
    }
    return now > product ? hi : lo;
}

void move(Brine& b, const MineralData& d, double x) {
    if (x > 0) {
        for (std::size_t i = 0; i < ion_count; ++i) {
            if (d.recipe[i] > 0) {
                b.take(static_cast<Ion>(i),
                       std::min(d.recipe[i] * x, b.moles(static_cast<Ion>(i))));
            }
        }
        b.evaporate(d.waters * water_molar_mass / 1000 * x);
    } else if (x < 0) {
        for (std::size_t i = 0; i < ion_count; ++i) {
            if (d.recipe[i] > 0) {
                b.give(static_cast<Ion>(i), -d.recipe[i] * x);
            }
        }
        b.dilute(-d.waters * water_molar_mass / 1000 * x);
    }
}

void balance(Brine& b, Deposit& floor, double celsius, bool redissolve) {
    // each mineral in turn, round again until none moves, as the later ones change the earlier
    for (int round = 0; round < 300; ++round) {
        bool moved = false;
        for (std::size_t k = 0; k < mineral_count; ++k) {
            const MineralData& d = minerals[k];
            double product = solubility_product(static_cast<Mineral>(k), celsius);
            double x = shift(b, d, product, redissolve ? floor[k] : 0);
            if (x == 0) {
                continue;
            }
            // a move counts when it is more than a whisker of the ions it works on
            double scale = std::numeric_limits<double>::max();
            for (std::size_t i = 0; i < ion_count; ++i) {
                if (d.recipe[i] > 0) {
                    scale = std::min(scale, b.moles(static_cast<Ion>(i)) / d.recipe[i]);
                }
            }
            move(b, d, x);
            floor[k] = std::max(0.0, floor[k] + x);
            if (std::abs(x) > 1e-10 * scale) {
                moved = true;
            }
        }
        if (!moved) {
            return;
        }
    }
}

}  // namespace

std::string_view name(Mineral m) {
    return data(m).name;
}

std::string_view formula(Mineral m) {
    return data(m).formula;
}

std::optional<Mineral> mineral_named(std::string_view word) {
    std::string wanted = text::lower(text::trim(word));
    for (std::size_t i = 0; i < mineral_count; ++i) {
        if (minerals[i].name == wanted) {
            return static_cast<Mineral>(i);
        }
    }
    return std::nullopt;
}

double molar_mass(Mineral m) {
    return data(m).molar_mass;
}

int waters(Mineral m) {
    return data(m).waters;
}

double crystal_density(Mineral m) {
    return data(m).density;
}

std::array<double, ion_count> recipe(Mineral m) {
    return data(m).recipe;
}

double solubility_product(Mineral m, double celsius) {
    if (!(celsius >= 0 && celsius <= 60)) {
        throw DesignError("brine in a pond is between 0 and 60 C, not " + text::fixed(celsius, 1) +
                          " C");
    }
    double k = data(m).product25;
    double t = celsius;
    switch (m) {
        case Mineral::calcite:
            // less soluble as it warms
            return k * std::exp(-0.012 * (t - 25));
        case Mineral::gypsum:
            return k * std::pow(gypsum_ratio(t), 2);
        case Mineral::halite:
            return k * std::pow(halite_ratio(t), 2);
        case Mineral::epsomite:
            return k * std::pow(epsomite_ratio(t), 2);
        case Mineral::sylvite:
            return k * std::pow(sylvite_ratio(t), 2);
        case Mineral::carnallite:
            return k * std::pow(sylvite_ratio(t), 2) * std::pow(bischofite_ratio(t), 3);
        case Mineral::bischofite:
            return k * std::pow(bischofite_ratio(t), 3);
    }
    return k;
}

double saturation(const Brine& brine, Mineral m, double celsius) {
    return ion_product(moles_of(brine), brine.water(), data(m).recipe) /
           solubility_product(m, celsius);
}

double deposit_mass(const Deposit& d) {
    double kg = 0;
    for (std::size_t i = 0; i < mineral_count; ++i) {
        kg += d[i] * minerals[i].molar_mass / 1000;
    }
    return kg;
}

double deposit_volume(const Deposit& d) {
    double m3 = 0;
    for (std::size_t i = 0; i < mineral_count; ++i) {
        m3 += d[i] * minerals[i].molar_mass / 1000 / minerals[i].density;
    }
    return m3;
}

Deposit precipitate(Brine& brine, double celsius) {
    Deposit out{};
    balance(brine, out, celsius, false);
    return out;
}

void settle(Brine& brine, Deposit& floor, double celsius) {
    for (double m : floor) {
        if (!(m >= 0)) {
            throw DesignError("a floor holds no negative amount of a mineral");
        }
    }
    balance(brine, floor, celsius, true);
}

}  // namespace bl
