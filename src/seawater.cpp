#include "bitternline/seawater.hpp"

#include <cmath>

#include "bitternline/brine.hpp"
#include "bitternline/error.hpp"
#include "bitternline/text.hpp"

namespace bl {
namespace {

struct IonData {
    std::string_view symbol;
    double molar_mass;
    int charge;
    double grams;
};

// Millero, Feistel, Wright and McDougall (2008), g/kg at a salinity of 35.16504; carbonate,
// 0.01434 g/kg, folded into the bicarbonate as the same moles
constexpr std::array<IonData, ion_count> ions{{
    {"Na", 22.98977, 1, 10.78145},
    {"K", 39.0983, 1, 0.39910},
    {"Mg", 24.305, 2, 1.28372},
    {"Ca", 40.078, 2, 0.41208},
    {"Sr", 87.62, 2, 0.00795},
    {"Cl", 35.453, -1, 19.35271},
    {"SO4", 96.0626, -2, 2.71235},
    {"HCO3", 61.0168, -1, 0.10481 + 0.01434 * 61.0168 / 60.0089},
    {"Br", 79.904, -1, 0.06728},
}};

const IonData& data(Ion ion) {
    return ions[static_cast<std::size_t>(ion)];
}

double reference_total() {
    double sum = 0;
    for (const IonData& d : ions) {
        sum += d.grams;
    }
    return sum;
}

}  // namespace

std::string_view symbol(Ion ion) {
    return data(ion).symbol;
}

std::optional<Ion> ion_named(std::string_view name) {
    std::string wanted = text::lower(text::trim(name));
    for (std::size_t i = 0; i < ion_count; ++i) {
        if (text::lower(ions[i].symbol) == wanted) {
            return static_cast<Ion>(i);
        }
    }
    return std::nullopt;
}

double molar_mass(Ion ion) {
    return data(ion).molar_mass;
}

int charge(Ion ion) {
    return data(ion).charge;
}

double reference_grams(Ion ion) {
    return data(ion).grams;
}

Brine Brine::seawater(double salinity, double kilograms) {
    if (!(salinity > 0 && salinity <= brine::most_salinity)) {
        throw DesignError("a seawater brine holds more than nothing and at most " +
                          text::fixed(brine::most_salinity, 0) + " g/kg, not " +
                          text::fixed(salinity, 1));
    }
    if (!(kilograms > 0)) {
        throw DesignError("a parcel of brine weighs more than nothing");
    }
    // the ions in seawater's proportions, scaled so they add up to the salinity asked for
    double scale = salinity / reference_total();
    std::array<double, ion_count> moles{};
    for (std::size_t i = 0; i < ion_count; ++i) {
        moles[i] = kilograms * ions[i].grams * scale / ions[i].molar_mass;
    }
    return Brine(kilograms * (1 - salinity / 1000), moles);
}

Brine::Brine(double water, const std::array<double, ion_count>& moles)
    : water_(water), moles_(moles) {
    if (!(water > 0)) {
        throw DesignError("a brine holds more than no water");
    }
    for (double m : moles) {
        if (!(m >= 0)) {
            throw DesignError("a brine holds no negative amount of an ion");
        }
    }
}

double Brine::molality(Ion ion) const {
    return moles(ion) / water_;
}

double Brine::salts() const {
    double grams = 0;
    for (std::size_t i = 0; i < ion_count; ++i) {
        grams += moles_[i] * ions[i].molar_mass;
    }
    return grams / 1000;
}

double Brine::salinity() const {
    return 1000 * salts() / mass();
}

double Brine::ionic_strength() const {
    double sum = 0;
    for (std::size_t i = 0; i < ion_count; ++i) {
        sum += moles_[i] / water_ * ions[i].charge * ions[i].charge;
    }
    return sum / 2;
}

double Brine::imbalance() const {
    double sum = 0;
    for (std::size_t i = 0; i < ion_count; ++i) {
        sum += moles_[i] / water_ * ions[i].charge;
    }
    return sum;
}

double Brine::concentration() const {
    static const double reference = Brine::seawater().molality(Ion::Br);
    return molality(Ion::Br) / reference;
}

void Brine::evaporate(double kilograms) {
    if (!(kilograms >= 0)) {
        throw DesignError("evaporation takes water away, never adds it");
    }
    if (!(kilograms < water_)) {
        throw DesignError("a brine cannot lose all its water to the sun");
    }
    water_ -= kilograms;
}

void Brine::dilute(double kilograms) {
    if (!(kilograms >= 0)) {
        throw DesignError("rain adds water, never takes it");
    }
    water_ += kilograms;
}

void Brine::take(Ion ion, double amount) {
    double& m = moles_[static_cast<std::size_t>(ion)];
    if (!(amount >= 0) || amount > m * (1 + 1e-12)) {
        throw DesignError("cannot take " + text::fixed(amount, 6) + " mol of " +
                          std::string(symbol(ion)) + " from a brine holding " + text::fixed(m, 6));
    }
    m = std::max(0.0, m - amount);
}

void Brine::give(Ion ion, double amount) {
    if (!(amount >= 0)) {
        throw DesignError("cannot give back a negative amount of " + std::string(symbol(ion)));
    }
    moles_[static_cast<std::size_t>(ion)] += amount;
}

Brine Brine::portion(double share) const {
    if (!(share > 0 && share <= 1)) {
        throw DesignError("a portion of a brine is more than none of it and at most all");
    }
    std::array<double, ion_count> moles = moles_;
    for (double& m : moles) {
        m *= share;
    }
    return Brine(water_ * share, moles);
}

void Brine::add(const Brine& other) {
    water_ += other.water_;
    for (std::size_t i = 0; i < ion_count; ++i) {
        moles_[i] += other.moles_[i];
    }
}

}  // namespace bl
