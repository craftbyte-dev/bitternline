#include "bitternline/brine.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bitternline/error.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;
namespace br = bl::brine;

TEST_CASE("pure water is densest near 4 C") {
    CHECK_THAT(br::water_density(4), WithinAbs(999.975, 0.001));
    CHECK_THAT(br::water_density(20), WithinAbs(998.206, 0.002));
    CHECK_THAT(br::water_density(25), WithinAbs(997.047, 0.002));
    CHECK(br::water_density(4) > br::water_density(0));
    CHECK(br::water_density(4) > br::water_density(8));
}

TEST_CASE("seawater and a saturated brine read as a saltworks knows them") {
    double sea = br::gravity20(br::seawater_salinity);
    CHECK_THAT(sea, WithinAbs(1.0248, 0.0002));
    CHECK_THAT(br::baume(sea), WithinAbs(3.5, 0.05));
    // halite starts to come out of seawater brine at about 25.5 Be
    CHECK_THAT(br::baume(br::gravity20(272)), WithinAbs(25.4, 0.1));
    CHECK_THAT(br::grams_per_litre(br::seawater_salinity, 20), WithinAbs(35.96, 0.05));
}

TEST_CASE("degrees Baume and specific gravity both ways") {
    CHECK_THAT(br::gravity_from_baume(25.7), WithinRel(145.0 / 119.3, 1e-12));
    CHECK_THAT(br::gravity_from_baume(25.7, br::Scale::rational), WithinRel(144.3 / 118.6, 1e-12));
    CHECK_THAT(br::baume(1.0), WithinAbs(0, 1e-12));
    for (double be : {0.0, 3.5, 12.0, 25.7, 29.0, 34.5}) {
        INFO(be);
        CHECK_THAT(br::baume(br::gravity_from_baume(be)), WithinAbs(be, 1e-10));
        CHECK_THAT(br::baume(br::gravity_from_baume(be, br::Scale::rational), br::Scale::rational),
                   WithinAbs(be, 1e-10));
    }
    // the same brine reads a little lower on the rational scale
    CHECK(br::baume(1.2, br::Scale::rational) < br::baume(1.2));
    CHECK_THROWS_AS(br::gravity_from_baume(145), bl::DesignError);
    CHECK_THROWS_AS(br::baume(0), bl::DesignError);
}

TEST_CASE("salinity is found again from density at any pond temperature") {
    for (double t : {5.0, 20.0, 35.0, 48.0}) {
        for (double s : {0.5, 35.0, 120.0, 272.0, 400.0}) {
            INFO(t << " C, " << s << " g/kg");
            CHECK_THAT(br::salinity(br::density(s, t), t), WithinAbs(s, 1e-9));
        }
    }
    // a warmer brine is lighter
    CHECK(br::density(272, 40) < br::density(272, 20));
    CHECK(br::expansion(272) > br::expansion(35));
}

TEST_CASE("densities no brine has") {
    CHECK_THROWS_WITH(br::salinity(990, 20), ContainsSubstring("lighter than fresh water"));
    CHECK_THROWS_WITH(br::salinity(1400, 20), ContainsSubstring("heavier than any brine"));
}

TEST_CASE("a hydrometer read in warm brine is corrected to its reference") {
    br::Hydrometer h;
    double s = 272;
    double true20 = br::gravity20(s);
    // what the hydrometer shows at 30 C: the brine is lighter and the glass has grown
    double shown = br::density(s, 30) * (1 + h.glass * 10) / br::water_density(20);
    CHECK(shown < true20);
    br::Reading r = br::correct(shown, 30, h);
    CHECK_THAT(r.gravity, WithinAbs(true20, 1e-9));
    CHECK_THAT(r.salinity, WithinAbs(s, 1e-6));
    CHECK_THAT(r.density, WithinAbs(br::density(s, 30), 1e-6));
    // about a twentieth of a degree Baume for every degree warmer
    double per_degree = (br::baume(true20) - br::baume(shown)) / 10;
    CHECK(per_degree > 0.04);
    CHECK(per_degree < 0.06);
    // read at the reference, nothing changes
    CHECK_THAT(br::correct(true20, 20, h).gravity, WithinAbs(true20, 1e-9));
    // a hydrometer made true at 15.56 C, the old 60 F of the trade
    br::Hydrometer old{15.56, 2.5e-5};
    CHECK(br::correct(true20, 20, old).gravity > true20);
    CHECK_THROWS_AS(br::correct(1.2, 70, h), bl::DesignError);
}

TEST_CASE("a strength written any way a log writes it") {
    double s = br::parse_strength("25.7Be");
    CHECK_THAT(br::baume(br::gravity20(s)), WithinAbs(25.7, 1e-9));
    CHECK_THAT(br::parse_strength("25.7"), WithinAbs(s, 1e-12));
    CHECK_THAT(br::parse_strength(" 25.7 be "), WithinAbs(s, 1e-12));
    CHECK_THAT(br::gravity20(br::parse_strength("1.215sg")), WithinAbs(1.215, 1e-9));
    CHECK_THAT(br::parse_strength("272g/kg"), WithinAbs(272, 1e-12));
    CHECK_THAT(br::parse_strength("35ppt"), WithinAbs(35, 1e-12));
    CHECK_THAT(br::grams_per_litre(br::parse_strength("330g/L"), 20), WithinAbs(330, 1e-9));
    CHECK_THAT(br::density(br::parse_strength("1213kg/m3"), 20), WithinAbs(1213, 1e-9));
    CHECK_THROWS_WITH(br::parse_strength("strong"), ContainsSubstring("needs a number"));
    CHECK_THROWS_WITH(br::parse_strength("25 brix"), ContainsSubstring("brix is not a measure"));
    CHECK_THROWS_WITH(br::parse_strength("500g/kg"), ContainsSubstring("no brine holds"));
    CHECK_THROWS_WITH(br::parse_strength("60Be"), ContainsSubstring("heavier than any brine"));
    CHECK_THROWS_AS(br::parse_strength("2000g/L"), bl::InputError);
}

TEST_CASE("a strength shown the way a saltworks reads it") {
    CHECK(br::show_strength(272) == "25.4 Be (1.2124 sg, 272.0 g/kg)");
    CHECK(br::show_strength(0) == "0.0 Be (1.0000 sg, 0.0 g/kg)");
}

TEST_CASE("what a hydrometer showed") {
    CHECK_THAT(br::parse_reading("25.2"), WithinRel(145.0 / 119.8, 1e-12));
    CHECK_THAT(br::parse_reading("25.2Be"), WithinRel(145.0 / 119.8, 1e-12));
    CHECK_THAT(br::parse_reading(" 1.21SG "), WithinAbs(1.21, 1e-12));
    CHECK_THROWS_WITH(br::parse_reading("25.2g/kg"),
                      ContainsSubstring("a reading is degrees Baume"));
    CHECK_THROWS_WITH(br::parse_reading("xBe"), ContainsSubstring("a reading is degrees Baume"));
    CHECK_THROWS_WITH(br::parse_reading("150"), ContainsSubstring("beyond the scale"));
}

TEST_CASE("salinity from degrees Baume") {
    for (double be : {3.5, 12.0, 25.7, 30.0}) {
        INFO(be);
        CHECK_THAT(br::baume(br::gravity20(br::from_baume(be))), WithinAbs(be, 1e-9));
    }
    CHECK_THROWS_AS(br::from_baume(50), bl::DesignError);
}

TEST_CASE("salinity from grams in a litre") {
    for (double t : {10.0, 20.0, 35.0}) {
        for (double s : {0.0, 35.0, 270.0}) {
            INFO(t << " C, " << s << " g/kg");
            CHECK_THAT(br::from_grams_per_litre(br::grams_per_litre(s, t), t), WithinAbs(s, 1e-9));
        }
    }
    CHECK_THROWS_WITH(br::from_grams_per_litre(900), ContainsSubstring("no brine holds"));
    CHECK_THROWS_AS(br::from_grams_per_litre(-1), bl::DesignError);
}
