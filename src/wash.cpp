#include "bitternline/wash.hpp"

#include <string>

#include "bitternline/brine.hpp"
#include "bitternline/error.hpp"
#include "bitternline/minerals.hpp"
#include "bitternline/seawater.hpp"
#include "bitternline/text.hpp"

namespace bl::wash {
namespace {

// a brine saturated with sodium chloride alone holds 26.4 per cent of it
constexpr double saturated = 264;

void share(double v, const char* what) {
    if (!(v >= 0 && v <= 1)) {
        throw DesignError(std::string(what) + " is a share from 0 to 1, not " + text::fixed(v, 3));
    }
}

double salinity_of(Liquor l) {
    switch (l) {
        case Liquor::brine:
            return saturated;
        case Liquor::seawater:
            return brine::seawater_salinity;
        case Liquor::fresh:
            return 0;
    }
    return 0;
}

}  // namespace

std::optional<Liquor> liquor_named(std::string_view name) {
    std::string w = text::lower(text::trim(name));
    if (w == "brine") {
        return Liquor::brine;
    }
    if (w == "seawater") {
        return Liquor::seawater;
    }
    if (w == "fresh") {
        return Liquor::fresh;
    }
    return std::nullopt;
}

Washed wash(const purity::Salt& raw, const Options& o) {
    if (!(o.ratio > 0 && o.ratio < 10)) {
        throw DesignError("a washer uses more than no liquor and under 10 m3 a tonne");
    }
    share(o.efficiency, "the washer's efficiency");
    share(o.fines, "the share of fines carried off");
    share(o.contact, "the liquor's approach to saturation");
    share(o.held, "the liquor held");
    // a tonne of the raw salt, kilograms of each part
    double nacl = 1000 * raw.sodium_chloride;
    double ca = 1000 * raw.calcium;
    double mg = 1000 * raw.magnesium;
    double so4 = 1000 * raw.sulphate;
    double k = 1000 * raw.potassium;
    double ins = 1000 * raw.insoluble;
    double other = 1000 - nacl - ca - mg - so4 - k - ins;
    // the gypsum's sulphate goes with its calcium; the rest came in the bittern
    double gypsum_so4 = std::min(so4, ca * molar_mass(Ion::SO4) / molar_mass(Ion::Ca));
    double bittern_so4 = so4 - gypsum_so4;
    double keep = 1 - o.efficiency;
    ca *= 1 - o.fines;
    so4 = gypsum_so4 * (1 - o.fines) + bittern_so4 * keep;
    mg *= keep;
    k *= keep;
    other *= keep;
    // an unsaturated liquor dissolves salt on its way through
    double s0 = salinity_of(o.liquor);
    double liquor_kg = o.ratio * brine::density(s0, 25);
    double water = liquor_kg * (1 - s0 / 1000);
    double room = std::max(0.0, water * saturated / (1000 - saturated) - liquor_kg * s0 / 1000);
    double dissolved = std::min(nacl, room * o.contact);
    nacl -= dissolved;
    // the drained crystals hold a film of the liquor, whose salts dry onto them
    double film = o.held * (nacl + ca + mg + so4 + k + ins + other);
    if (o.liquor == Liquor::seawater) {
        Brine sea = Brine::seawater(s0, film);
        mg += sea.moles(Ion::Mg) * molar_mass(Ion::Mg) / 1000;
        k += sea.moles(Ion::K) * molar_mass(Ion::K) / 1000;
        ca += sea.moles(Ion::Ca) * molar_mass(Ion::Ca) / 1000;
        so4 += sea.moles(Ion::SO4) * molar_mass(Ion::SO4) / 1000;
        nacl += sea.moles(Ion::Na) * molar_mass(Mineral::halite) / 1000;
    } else if (o.liquor == Liquor::brine) {
        nacl += film * saturated / 1000;
    }
    double dry = nacl + ca + mg + so4 + k + ins + other;
    Washed w{};
    w.salt = purity::Salt{nacl / dry, ca / dry, mg / dry, so4 / dry, k / dry, ins / dry, o.held};
    w.dissolved = dissolved;
    w.liquor = o.ratio;
    return w;
}

}  // namespace bl::wash
