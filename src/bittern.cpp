#include "bitternline/bittern.hpp"

#include <algorithm>

#include "bitternline/brine.hpp"
#include "bitternline/path.hpp"
#include "bitternline/seawater.hpp"

namespace bl::bittern {

Contents of(double baume, double celsius) {
    double s = brine::from_baume(baume);
    path::Options o{celsius, brine::seawater_salinity};
    double kg = brine::density(s, celsius);
    Brine b = path::brine_at(s, o);
    auto moles = [&](Ion i) { return b.moles(i) * kg; };
    Contents c{};
    c.magnesium = moles(Ion::Mg) * molar_mass(Ion::Mg) / 1000;
    c.potassium = moles(Ion::K) * molar_mass(Ion::K) / 1000;
    c.sulphate = moles(Ion::SO4) * molar_mass(Ion::SO4) / 1000;
    c.bromide = moles(Ion::Br) * molar_mass(Ion::Br) / 1000;
    c.sodium_chloride = moles(Ion::Na) * molar_mass(Mineral::halite) / 1000;
    // the sulphate takes magnesium first; the magnesium left is chloride
    double mgso4 = std::min(moles(Ion::SO4), moles(Ion::Mg));
    c.magnesium_sulphate = mgso4 * 120.37 / 1000;
    c.magnesium_chloride = (moles(Ion::Mg) - mgso4) * 95.21 / 1000;
    c.potassium_chloride = moles(Ion::K) * molar_mass(Mineral::sylvite) / 1000;
    c.bromine = c.bromide;
    return c;
}

Further evaporate(double from, double to, double celsius) {
    path::Between b = path::between(from, to, {celsius, brine::seawater_salinity});
    // the path follows a cubic metre of seawater; scale it to a cubic metre of the bittern
    double per = 1 / b.brine_in;
    Further f{};
    for (std::size_t k = 0; k < mineral_count; ++k) {
        f.laid[k] = b.laid[k] * per;
    }
    f.left = b.brine_out * per;
    return f;
}

}  // namespace bl::bittern
