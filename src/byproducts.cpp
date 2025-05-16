#include "bitternline/byproducts.hpp"

#include <algorithm>

#include "bitternline/biology.hpp"
#include "bitternline/bittern.hpp"
#include "bitternline/brine.hpp"
#include "bitternline/capacity.hpp"
#include "bitternline/error.hpp"
#include "bitternline/path.hpp"

namespace bl::byproducts {
namespace {

void share(double v, const char* what) {
    if (!(v >= 0 && v <= 1)) {
        throw DesignError(std::string(what) + " is a share from 0 to 1");
    }
}

}  // namespace

std::vector<Product> of(const works::Works& w, const climate::Climate& c, const Recovery& r) {
    share(r.gypsum, "the gypsum recovered");
    share(r.magnesia, "the magnesium recovered");
    share(r.potash, "the potassium recovered");
    share(r.bromine, "the bromide recovered");
    if (!(r.cysts_per_ha >= 0)) {
        throw DesignError("cysts a hectare are no less than nothing");
    }
    capacity::Capacity cap = capacity::of(w, c);
    path::Options po{25, w.intake};
    // gypsum laid between the intake and the crystallizers' inlet, per cubic metre of seawater
    double c_in = 99;
    double c_out = 0;
    for (const works::Pond& p : w.ponds) {
        if (p.stage == works::Stage::crystallizer) {
            c_in = std::min(c_in, p.in);
            c_out = std::max(c_out, p.out);
        }
    }
    std::vector<Product> out;
    double gypsum = 0;
    if (c_out > 0) {
        auto s = path::evaporate({c_in}, po);
        gypsum = s.back().total[static_cast<std::size_t>(Mineral::gypsum)] *
                 molar_mass(Mineral::gypsum) / 1000;
    }
    out.push_back({"gypsum", gypsum * cap.seawater * r.gypsum / 1000});
    // brine shrimp live in the ponds whose brine holds 70 to 200 g/L
    double fit = 0;
    for (const works::Pond& p : w.ponds) {
        double gl =
            brine::grams_per_litre(brine::from_baume(std::max((p.in + p.out) / 2, 3.6)), 20);
        for (const biology::Life& l : biology::living(gl)) {
            if (l.name == "brine shrimp") {
                fit += p.area;
            }
        }
    }
    out.push_back({"brine shrimp cysts", fit / 1e4 * r.cysts_per_ha / 1000});
    // the bittern let out of the crystallizers, with what it holds
    double mg = 0;
    double k = 0;
    double br = 0;
    if (c_out > 0) {
        double bittern_m3 = path::evaporate({c_out}, po).back().volume * cap.seawater;
        bittern::Contents b = bittern::of(c_out);
        mg = b.magnesium * bittern_m3;
        k = b.potassium * bittern_m3;
        br = b.bromide * bittern_m3;
    }
    // magnesia as the hydroxide, 58.32 g for each 24.305 g of magnesium; potash as the chloride
    out.push_back({"magnesia", mg * 58.32 / 24.305 * r.magnesia / 1000});
    out.push_back({"potash", k * 74.551 / 39.0983 * r.potash / 1000});
    out.push_back({"bromine", br * r.bromine / 1000});
    return out;
}

}  // namespace bl::byproducts
