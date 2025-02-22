#include "bitternline/purity.hpp"

#include <string>

#include "bitternline/brine.hpp"
#include "bitternline/error.hpp"
#include "bitternline/minerals.hpp"
#include "bitternline/path.hpp"
#include "bitternline/text.hpp"

namespace bl::purity {
namespace {

void share(double v, const char* what) {
    if (!(v >= 0 && v < 1)) {
        throw DesignError(std::string(what) + " is a share from 0 up to 1, not " +
                          text::fixed(v, 3));
    }
}

double grams(double moles, Ion ion) {
    return moles * molar_mass(ion);
}

}  // namespace

Salt of_crust(double from, double to, const Options& o) {
    share(o.porosity, "the crust's porosity");
    share(o.retained, "the brine held");
    share(o.insoluble, "the insoluble share");
    path::Between b = path::between(from, to, {o.celsius, brine::seawater_salinity});
    auto laid = [&](Mineral m) { return b.laid[static_cast<std::size_t>(m)]; };
    // a cubic metre of seawater gives this much halite; its crust holds this much bittern
    double halite_g = laid(Mineral::halite) * molar_mass(Mineral::halite);
    double crust_m3 = halite_g / 1000 / crystal_density(Mineral::halite) / (1 - o.porosity);
    Brine bittern = path::brine_at(brine::from_baume(to), {o.celsius, brine::seawater_salinity});
    double held_kg =
        crust_m3 * o.porosity * o.retained * brine::density(bittern.salinity(), o.celsius);
    // grams of each ion: the gypsum's and calcite's, and what the held bittern dries to
    std::array<double, ion_count> g{};
    for (std::size_t i = 0; i < ion_count; ++i) {
        g[i] = grams(bittern.moles(static_cast<Ion>(i)) * held_kg, static_cast<Ion>(i));
    }
    g[static_cast<std::size_t>(Ion::Ca)] +=
        grams(laid(Mineral::gypsum) + laid(Mineral::calcite), Ion::Ca);
    g[static_cast<std::size_t>(Ion::SO4)] += grams(laid(Mineral::gypsum), Ion::SO4);
    double gypsum_water = laid(Mineral::gypsum) * 2 * 18.0153;
    double carbonate = laid(Mineral::calcite) * 60.009;
    // the held bittern's own sodium and as much chloride count as salt, the rest as impurity
    double na = g[static_cast<std::size_t>(Ion::Na)];
    double nacl_held = na / molar_mass(Ion::Na) * molar_mass(Mineral::halite);
    double others = -nacl_held;
    for (std::size_t i = 0; i < ion_count; ++i) {
        others += g[i];
    }
    others += gypsum_water + carbonate;
    double soluble = halite_g + nacl_held + others;
    double dry = soluble / (1 - o.insoluble);
    Salt s{};
    s.sodium_chloride = (halite_g + nacl_held) / dry;
    s.calcium = g[static_cast<std::size_t>(Ion::Ca)] / dry;
    s.magnesium = g[static_cast<std::size_t>(Ion::Mg)] / dry;
    s.sulphate = g[static_cast<std::size_t>(Ion::SO4)] / dry;
    s.potassium = g[static_cast<std::size_t>(Ion::K)] / dry;
    s.insoluble = o.insoluble;
    s.held_brine = held_kg / (halite_g / 1000 + held_kg);
    return s;
}

}  // namespace bl::purity
