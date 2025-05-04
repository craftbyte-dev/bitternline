#include "bitternline/mixing.hpp"

#include <algorithm>
#include <string>

#include "bitternline/brine.hpp"
#include "bitternline/error.hpp"
#include "bitternline/harvest.hpp"
#include "bitternline/path.hpp"
#include "bitternline/text.hpp"

namespace bl::mixing {
namespace {

constexpr std::size_t halite = static_cast<std::size_t>(Mineral::halite);

// a kilogram of brine made into so many kilograms of it
Brine scaled(const Brine& kilogram, double kg) {
    std::array<double, ion_count> moles{};
    for (std::size_t i = 0; i < ion_count; ++i) {
        moles[i] = kilogram.moles(static_cast<Ion>(i)) * kg;
    }
    return Brine(kilogram.water() * kg, moles);
}

double baume_of(const Brine& b) {
    return brine::baume(brine::gravity20(b.salinity()));
}

}  // namespace

Mixed mix(const std::vector<Parcel>& parcels, double celsius) {
    if (parcels.empty()) {
        throw DesignError("a mixture is of at least one brine");
    }
    path::Options o{celsius, brine::seawater_salinity};
    std::optional<Brine> total;
    for (const Parcel& p : parcels) {
        if (!(p.volume > 0)) {
            throw DesignError("a parcel of brine is more than nothing, not " +
                              text::fixed(p.volume, 3) + " m3");
        }
        double kg = p.volume * brine::density(p.salinity, celsius);
        Brine part = scaled(path::brine_at(p.salinity, o), kg);
        if (total) {
            total->add(part);
        } else {
            total = part;
        }
    }
    Mixed m{*total, 0, 0, {}};
    m.laid = precipitate(m.brine, celsius);
    m.volume = m.brine.mass() / brine::density(m.brine.salinity(), celsius);
    m.baume = baume_of(m.brine);
    return m;
}

Rained rain_on(double salinity, double depth, double rain, double crust, double celsius) {
    if (!(depth > 0)) {
        throw DesignError("rain falls on brine more than nothing deep");
    }
    if (!(rain >= 0) || !(crust >= 0)) {
        throw DesignError("rain and a crust are no less than nothing");
    }
    // a square metre of the pond: its brine, then the rain on it
    double kg = depth * brine::density(salinity, celsius);
    Brine pond = scaled(path::brine_at(salinity, {celsius, brine::seawater_salinity}), kg);
    Rained r{};
    r.baume_before = baume_of(pond);
    pond.dilute(rain * 1000);
    Deposit floor{};
    floor[halite] =
        crust * crystal_density(Mineral::halite) * 0.7 / (molar_mass(Mineral::halite) / 1000);
    double before = floor[halite];
    settle(pond, floor, celsius);
    r.dissolved = (before - floor[halite]) * molar_mass(Mineral::halite) / 1000;
    r.crust = harvest::crust(floor[halite] * molar_mass(Mineral::halite) / 1000, 1, 0.3);
    r.baume_after = baume_of(pond);
    r.depth = pond.mass() / brine::density(pond.salinity(), celsius);
    return r;
}

Outfall outfall(double bittern, double excess, double sea, double celsius) {
    if (!(excess > 0)) {
        throw DesignError("the excess over the sea is more than nothing");
    }
    if (!(bittern > sea + excess)) {
        throw DesignError("a bittern of " + text::fixed(bittern, 1) +
                          " g/kg needs no mixing to come within " + text::fixed(excess, 1) +
                          " g/kg of the sea");
    }
    // salts are kept: (b + N s) / (1 + N) = s + excess
    double target = sea + excess;
    Outfall o{};
    o.dilution = (bittern - target) / excess;
    o.salinity = target;
    o.heavier = brine::density(target, celsius) - brine::density(sea, celsius);
    return o;
}

}  // namespace bl::mixing
