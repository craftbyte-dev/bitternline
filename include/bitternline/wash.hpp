#pragma once

#include <optional>
#include <string_view>

#include "bitternline/purity.hpp"

namespace bl::wash {

/// What the salt is washed with: brine already saturated with salt, seawater, or fresh water.
enum class Liquor { brine, seawater, fresh };

/// The liquor named, if it is one.
std::optional<Liquor> liquor_named(std::string_view name);

/// How the washer works.
struct Options {
    Liquor liquor = Liquor::brine;
    /// Cubic metres of liquor for each tonne of salt.
    double ratio = 0.5;
    /// The share of the bittern on the crystals the liquor displaces.
    double efficiency = 0.8;
    /// The share of the gypsum, fine crystals among coarse salt, the liquor carries off.
    double fines = 0.5;
    /// How near saturation an unsaturated liquor comes before it leaves the washer.
    double contact = 0.5;
    /// The liquor the washed salt holds when drained, a share of its weight.
    double held = 0.04;
};

/// Washed salt, and what washing it cost.
struct Washed {
    purity::Salt salt;
    /// Salt the liquor dissolved, kilograms for each tonne washed.
    double dissolved;
    /// Liquor used, cubic metres for each tonne.
    double liquor;
};

/// Washes salt of a make up. Throws DesignError for shares out of range or a ratio that is not
/// more than nothing.
Washed wash(const purity::Salt& raw, const Options& options = {});

}  // namespace bl::wash
