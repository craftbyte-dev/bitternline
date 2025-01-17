#include "bitternline/seawater.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bitternline/brine.hpp"
#include "bitternline/error.hpp"

using bl::Brine;
using bl::Ion;
using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;

TEST_CASE("standard seawater holds its ions in Millero's proportions") {
    Brine sea = Brine::seawater();
    CHECK_THAT(sea.salinity(), WithinAbs(bl::brine::seawater_salinity, 1e-9));
    CHECK_THAT(sea.mass(), WithinAbs(1, 1e-12));
    // moles in a kilogram of water, within the share the minor ions left out make
    CHECK_THAT(sea.molality(Ion::Na), WithinRel(0.4860, 0.002));
    CHECK_THAT(sea.molality(Ion::Cl), WithinRel(0.5657, 0.002));
    CHECK_THAT(sea.molality(Ion::Mg), WithinRel(0.05474, 0.002));
    CHECK_THAT(sea.molality(Ion::SO4), WithinRel(0.02926, 0.002));
    CHECK_THAT(sea.molality(Ion::Ca), WithinRel(0.01066, 0.002));
    CHECK_THAT(sea.ionic_strength(), WithinAbs(0.7226, 0.003));
    CHECK_THAT(sea.imbalance(), WithinAbs(0, 0.002));
    CHECK_THAT(sea.concentration(), WithinRel(1.0, 0.001));
}

TEST_CASE("ions by symbol, charge and mass") {
    CHECK(bl::ion_named("so4") == Ion::SO4);
    CHECK(bl::ion_named(" Mg ") == Ion::Mg);
    CHECK_FALSE(bl::ion_named("Fe").has_value());
    for (std::size_t i = 0; i < bl::ion_count; ++i) {
        auto ion = static_cast<Ion>(i);
        CHECK(bl::ion_named(bl::symbol(ion)) == ion);
        CHECK(bl::molar_mass(ion) > 20);
        CHECK(bl::charge(ion) != 0);
        CHECK(bl::reference_grams(ion) > 0);
    }
    CHECK(bl::charge(Ion::SO4) == -2);
}

TEST_CASE("evaporation concentrates the ions and rain thins them") {
    Brine b = Brine::seawater(35.16504, 1000);
    double water = b.water();
    b.evaporate(water * 0.9);
    CHECK_THAT(b.concentration(), WithinRel(10, 1e-9));
    CHECK_THAT(b.molality(Ion::Mg), WithinRel(10 * Brine::seawater().molality(Ion::Mg), 1e-9));
    CHECK(b.salinity() > 260);
    b.dilute(water * 0.1);
    CHECK_THAT(b.concentration(), WithinRel(5, 1e-9));
    CHECK_THROWS_WITH(b.evaporate(b.water()), ContainsSubstring("all its water"));
    CHECK_THROWS_AS(b.evaporate(-1), bl::DesignError);
    CHECK_THROWS_AS(b.dilute(-1), bl::DesignError);
}

TEST_CASE("a mineral takes ions out, never more than there are") {
    Brine b = Brine::seawater();
    double ca = b.moles(Ion::Ca);
    b.take(Ion::Ca, ca / 2);
    CHECK_THAT(b.moles(Ion::Ca), WithinRel(ca / 2, 1e-12));
    b.take(Ion::Ca, ca / 2);
    CHECK(b.moles(Ion::Ca) == 0);
    CHECK_THROWS_WITH(b.take(Ion::Ca, 1e-3), ContainsSubstring("cannot take"));
    b.give(Ion::Ca, ca);
    CHECK_THAT(b.moles(Ion::Ca), WithinRel(ca, 1e-12));
    CHECK_THROWS_AS(b.give(Ion::Ca, -1), bl::DesignError);
}

TEST_CASE("portions and mixtures keep their proportions") {
    Brine a = Brine::seawater(100, 10);
    Brine part = a.portion(0.25);
    CHECK_THAT(part.mass(), WithinRel(2.5, 1e-12));
    CHECK_THAT(part.salinity(), WithinRel(100, 1e-12));
    Brine sea = Brine::seawater(35.16504, 30);
    sea.add(a);
    // 30 kg at 35 and 10 kg at 100 make 40 kg at 51.4 g/kg
    CHECK_THAT(sea.salinity(), WithinRel((30 * 35.16504 + 10 * 100) / 40, 1e-12));
    CHECK_THROWS_AS(a.portion(0), bl::DesignError);
    CHECK_THROWS_AS(a.portion(1.5), bl::DesignError);
}

TEST_CASE("brines no saltworks has") {
    CHECK_THROWS_WITH(Brine::seawater(0), ContainsSubstring("more than nothing"));
    CHECK_THROWS_AS(Brine::seawater(500), bl::DesignError);
    CHECK_THROWS_AS(Brine::seawater(35, 0), bl::DesignError);
    std::array<double, bl::ion_count> none{};
    CHECK_THROWS_AS(Brine(0, none), bl::DesignError);
    none[0] = -1;
    CHECK_THROWS_AS(Brine(1, none), bl::DesignError);
}
