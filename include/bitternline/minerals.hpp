#pragma once

#include <array>
#include <cstddef>
#include <optional>
#include <string_view>

#include "bitternline/seawater.hpp"

namespace bl {

/// The minerals evaporating seawater lays down, in the order they first come out of it: the
/// carbonate, gypsum, the halite a saltworks is for, and the bittern salts after it.
enum class Mineral { calcite, gypsum, halite, epsomite, sylvite, carnallite, bischofite };

inline constexpr std::size_t mineral_count = 7;

/// The mineral's name, as "halite".
std::string_view name(Mineral m);

/// Its formula, as "CaSO4.2H2O".
std::string_view formula(Mineral m);

/// The mineral named, in any case, if it is one.
std::optional<Mineral> mineral_named(std::string_view name);

/// Grams in a mole of the mineral, its water of crystallisation included.
double molar_mass(Mineral m);

/// Molecules of water in each formula unit.
int waters(Mineral m);

/// The density of the crystal, kg/m3.
double crystal_density(Mineral m);

/// How many of each ion a formula unit holds.
std::array<double, ion_count> recipe(Mineral m);

/// The product of the molalities of the mineral's ions, each raised to its count in the formula,
/// that the brine holds at saturation at a temperature. These are conditional products, not
/// thermodynamic ones: each was fitted so that the mineral starts to come out of seawater at 25 C
/// where McCaffrey, Lazar and Holland (1987) saw it, at 1.8, 3.8, 10.6, 70, 90, 100 and 115
/// times its strength, and each follows the solubility of its salt in water as it warms.
double solubility_product(Mineral m, double celsius);

/// The brine's product of molalities over the solubility product: above one it is oversaturated
/// in the mineral.
double saturation(const Brine& brine, Mineral m, double celsius);

/// Moles of each mineral.
using Deposit = std::array<double, mineral_count>;

/// The weight of a deposit, kilograms.
double deposit_mass(const Deposit& d);

/// The volume of a deposit's crystals, cubic metres, without the brine held between them.
double deposit_volume(const Deposit& d);

/// Brings the brine to saturation by taking out each mineral it holds too much of, with its water
/// of crystallisation, and gives the moles of each that came out. Nothing goes back into the
/// brine, as when brine is moved on and leaves its crystals behind.
Deposit precipitate(Brine& brine, double celsius);

/// As precipitate, with the brine standing on a floor of crystals it can take back: a mineral the
/// brine is short of dissolves from the floor until it is saturated or the floor has none left,
/// as when rain freshens a crystallizer. The floor gains what comes out and loses what goes back.
void settle(Brine& brine, Deposit& floor, double celsius);

}  // namespace bl
