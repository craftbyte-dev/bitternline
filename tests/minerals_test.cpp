#include "bitternline/minerals.hpp"

#include <cmath>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bitternline/error.hpp"

using bl::Brine;
using bl::Deposit;
using bl::Ion;
using bl::Mineral;
using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;

namespace {

std::size_t at(Mineral m) {
    return static_cast<std::size_t>(m);
}

// seawater taken to a strength by one per cent steps, its crystals left behind as they form
Brine concentrated(double times, Deposit& laid, double celsius = 25) {
    Brine b = Brine::seawater();
    double cf = 1;
    while (cf < times - 1e-12) {
        cf = std::min(times, cf * 1.01);
        b.evaporate(b.water() - b.water() * b.concentration() / cf);
        Deposit d = bl::precipitate(b, celsius);
        for (std::size_t i = 0; i < bl::mineral_count; ++i) {
            laid[i] += d[i];
        }
    }
    return b;
}

}  // namespace

TEST_CASE("minerals by name, formula and weight") {
    CHECK(bl::mineral_named("Halite") == Mineral::halite);
    CHECK_FALSE(bl::mineral_named("quartz").has_value());
    CHECK(bl::formula(Mineral::gypsum) == "CaSO4.2H2O");
    CHECK(bl::waters(Mineral::epsomite) == 7);
    CHECK_THAT(bl::molar_mass(Mineral::halite), WithinAbs(58.443, 1e-9));
    for (std::size_t i = 0; i < bl::mineral_count; ++i) {
        auto m = static_cast<Mineral>(i);
        CHECK(bl::mineral_named(bl::name(m)) == m);
        CHECK(bl::crystal_density(m) > 1500);
        // a formula unit's charges balance
        double charge = 0;
        auto r = bl::recipe(m);
        for (std::size_t k = 0; k < bl::ion_count; ++k) {
            charge += r[k] * bl::charge(static_cast<Ion>(k));
        }
        CHECK(charge == 0);
    }
}

TEST_CASE("seawater is short of every mineral but the carbonate's onset") {
    Brine sea = Brine::seawater();
    CHECK(bl::saturation(sea, Mineral::gypsum, 25) < 0.1);
    CHECK_THAT(bl::saturation(sea, Mineral::halite, 25), WithinRel(1 / (10.6 * 10.6), 1e-4));
    CHECK_THAT(bl::saturation(sea, Mineral::calcite, 25), WithinRel(1 / (1.8 * 1.8 * 1.8), 1e-4));
    Deposit none = bl::precipitate(sea, 25);
    CHECK(bl::deposit_mass(none) == 0);
}

TEST_CASE("each mineral starts where McCaffrey saw it in evaporating seawater") {
    struct Onset {
        Mineral m;
        double before;
        double after;
    };
    for (Onset o : {Onset{Mineral::calcite, 1.75, 1.85}, Onset{Mineral::gypsum, 3.7, 3.9},
                    Onset{Mineral::halite, 10.4, 10.8}, Onset{Mineral::epsomite, 66, 74}}) {
        INFO(bl::name(o.m));
        Deposit early{};
        concentrated(o.before, early);
        CHECK(early[at(o.m)] == 0);
        Deposit late{};
        concentrated(o.after, late);
        CHECK(late[at(o.m)] > 0);
    }
}

TEST_CASE("the salt laid down from a tonne of seawater") {
    Deposit laid{};
    Brine b = concentrated(30, laid);
    double kg = 1000;
    // grams from a kilogram, near what Usiglio weighed from a litre: 0.12 g of carbonate with its
    // iron oxide, 1.75 g of gypsum, and most of the salt between 25.5 and 29 Be
    double carbonate = laid[at(Mineral::calcite)] * 100.087 / kg * 1000;
    CHECK(carbonate > 0.07);
    CHECK(carbonate < 0.12);
    double gypsum = laid[at(Mineral::gypsum)] * 172.17 / kg * 1000;
    CHECK(gypsum > 1.4);
    CHECK(gypsum < 1.8);
    CHECK_THAT(laid[at(Mineral::halite)] * 58.443, WithinRel(19.0, 0.05));
    CHECK(laid[at(Mineral::epsomite)] == 0);
    CHECK_THAT(bl::saturation(b, Mineral::halite, 25), WithinAbs(1, 1e-9));
    // nothing is lost: what left the brine is on the floor
    Brine sea = Brine::seawater();
    CHECK_THAT(b.moles(Ion::Na) + laid[at(Mineral::halite)], WithinRel(sea.moles(Ion::Na), 1e-9));
    CHECK_THAT(b.moles(Ion::Ca) + laid[at(Mineral::calcite)] + laid[at(Mineral::gypsum)],
               WithinRel(sea.moles(Ion::Ca), 1e-9));
    CHECK(bl::deposit_volume(laid) > 0);
    CHECK_THAT(bl::deposit_volume(laid), WithinRel(bl::deposit_mass(laid) / 2165, 0.1));
}

TEST_CASE("rain on a crystallizer takes salt back from its floor") {
    Deposit floor{};
    Brine b = concentrated(20, floor);
    double salt = floor[at(Mineral::halite)];
    b.dilute(b.water() * 0.05);
    CHECK(bl::saturation(b, Mineral::halite, 25) < 1);
    bl::settle(b, floor, 25);
    CHECK_THAT(bl::saturation(b, Mineral::halite, 25), WithinAbs(1, 1e-9));
    CHECK(floor[at(Mineral::halite)] < salt);
    // with nothing on the floor to take back, the brine stays short
    Deposit bare{};
    b.dilute(b.water());
    bl::settle(b, bare, 25);
    CHECK(bl::saturation(b, Mineral::halite, 25) < 0.5);
    Deposit bad{};
    bad[0] = -1;
    CHECK_THROWS_AS(bl::settle(b, bad, 25), bl::DesignError);
}

TEST_CASE("warm brine holds more salt and less carbonate") {
    CHECK(bl::solubility_product(Mineral::halite, 40) >
          bl::solubility_product(Mineral::halite, 25));
    CHECK(bl::solubility_product(Mineral::calcite, 40) <
          bl::solubility_product(Mineral::calcite, 25));
    CHECK(bl::solubility_product(Mineral::epsomite, 10) <
          bl::solubility_product(Mineral::epsomite, 25));
    for (std::size_t i = 0; i < bl::mineral_count; ++i) {
        CHECK(bl::solubility_product(static_cast<Mineral>(i), 30) > 0);
    }
    CHECK_THROWS_WITH(bl::solubility_product(Mineral::halite, 70),
                      ContainsSubstring("between 0 and 60 C"));
}
