#pragma once

#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

namespace bl {

/// The ions of seawater that matter to a saltworks, the minor ones left out: strontium is kept for
/// the gypsum it follows, bromide because it stays in the brine to the end and so tells how far
/// it has been concentrated.
enum class Ion { Na, K, Mg, Ca, Sr, Cl, SO4, HCO3, Br };

inline constexpr std::size_t ion_count = 9;

/// The ion's symbol, as "SO4".
std::string_view symbol(Ion ion);

/// The ion named by its symbol in any case, if it is one.
std::optional<Ion> ion_named(std::string_view symbol);

/// Grams in a mole of the ion.
double molar_mass(Ion ion);

/// The ion's charge.
int charge(Ion ion);

/// Grams of each ion in a kilogram of standard seawater, Millero and others (2008), with the
/// carbonate counted as bicarbonate.
double reference_grams(Ion ion);

/// A parcel of brine: the water in it, kilograms, and the moles of each ion dissolved in it.
/// Evaporation takes water away, rain adds it, and minerals coming out take ions and, for the
/// hydrated ones, water.
class Brine {
  public:
    /// `kilograms` of seawater of a salinity, g/kg, its ions in the proportions of standard
    /// seawater. Throws DesignError for a salinity no seawater brine has.
    static Brine seawater(double salinity = 35.16504, double kilograms = 1);

    /// A brine of so much water and so many moles of each ion. Throws DesignError for water that
    /// is not more than nothing or for a negative amount.
    Brine(double water, const std::array<double, ion_count>& moles);

    double water() const { return water_; }
    double moles(Ion ion) const { return moles_[static_cast<std::size_t>(ion)]; }

    /// Moles of an ion in a kilogram of the water.
    double molality(Ion ion) const;

    /// The dissolved salts, kilograms.
    double salts() const;

    /// Water and salts together, kilograms.
    double mass() const { return water_ + salts(); }

    /// Grams of salts in a kilogram of the brine.
    double salinity() const;

    /// Half the sum of each ion's molality times its charge squared, mol/kg.
    double ionic_strength() const;

    /// The sum of each ion's molality and charge, eq/kg, which is nothing for a balanced brine.
    double imbalance() const;

    /// How many times stronger than standard seawater the brine is, by its bromide, which no
    /// mineral of a saltworks takes up.
    double concentration() const;

    /// Takes away water, kilograms. Throws DesignError when it would take the last of it.
    void evaporate(double kilograms);

    /// Adds water, kilograms.
    void dilute(double kilograms);

    /// Takes moles of an ion out, as a mineral does when it forms. Throws DesignError for more
    /// than there is.
    void take(Ion ion, double moles);

    /// Puts moles of an ion back, as a crystal does when it dissolves.
    void give(Ion ion, double moles);

    /// A share of the brine, its water and ions alike.
    Brine portion(double share) const;

    /// Pours another brine into this one.
    void add(const Brine& other);

  private:
    double water_;
    std::array<double, ion_count> moles_;
};

}  // namespace bl
