#include "bitternline/seepage.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bitternline/error.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;
namespace sp = bl::seepage;

TEST_CASE("water and brine viscosity") {
    CHECK_THAT(sp::water_viscosity(20), WithinRel(1.002e-3, 0.005));
    CHECK_THAT(sp::water_viscosity(40), WithinRel(0.653e-3, 0.01));
    CHECK_THAT(sp::relative_viscosity(35.165), WithinAbs(1.08, 0.005));
    CHECK_THAT(sp::relative_viscosity(270), WithinAbs(1.9, 0.01));
    CHECK(sp::relative_viscosity(0) == 1);
}

TEST_CASE("fresh water through a clay floor by Darcy's law") {
    sp::Liner clay{1e-8, 0.5};
    // half a metre of water on half a metre of clay: a gradient of two
    double r = sp::rate(clay, 0.5, 0, 20);
    CHECK_THAT(r, WithinRel(1e-8 * 2 * 86400, 1e-3));
    CHECK_THAT(r * 1000, WithinAbs(1.73, 0.01));
    // twice the clay, less than half the leak at the same depth
    CHECK(sp::rate({1e-8, 1.0}, 0.5, 0, 20) < r);
}

TEST_CASE("strong brine is heavier and slower, and warm brine runs freer") {
    sp::Liner clay{1e-8, 0.5};
    double sea = sp::rate(clay, 0.4, 35, 20);
    double strong = sp::rate(clay, 0.4, 270, 20);
    // its viscosity grows faster than its density, so it leaks less
    CHECK(strong < sea);
    CHECK(sp::rate(clay, 0.4, 270, 35) > strong);
    CHECK_THROWS_WITH(sp::rate({0, 0.5}, 0.4, 35), ContainsSubstring("conductivity"));
    CHECK_THROWS_AS(sp::rate({1e-8, 0}, 0.4, 35), bl::DesignError);
    CHECK_THROWS_AS(sp::rate(clay, -1, 35), bl::DesignError);
}

TEST_CASE("the salt seepage carries off") {
    // a millimetre a day of saturated brine from 16 ha
    double kg = sp::salt_lost(0.001, 160000, 270, 25);
    CHECK_THAT(kg, WithinRel(0.001 * 160000 * 270 * 1.21, 0.01));
    CHECK(sp::salt_lost(0, 160000, 270) == 0);
}

TEST_CASE("the clay a floor needs to hold its leak down") {
    double l = sp::thickness_for(0.001, 2e-9, 0.4, 35, 25);
    CHECK_THAT(sp::rate({2e-9, l}, 0.4, 35, 25), WithinRel(0.001, 1e-9));
    // a tighter aim wants more clay
    CHECK(sp::thickness_for(0.0005, 2e-9, 0.4, 35, 25) > l);
    CHECK_THROWS_WITH(sp::thickness_for(0.0001, 2e-9, 0.4, 35, 25),
                      ContainsSubstring("no thickness of this clay"));
    CHECK_THROWS_AS(sp::thickness_for(0, 2e-9, 0.4, 35), bl::DesignError);
}
