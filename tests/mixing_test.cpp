#include "bitternline/mixing.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bitternline/brine.hpp"
#include "bitternline/error.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;
namespace mx = bl::mixing;
namespace br = bl::brine;

TEST_CASE("brines poured together meet between their strengths") {
    double weak = br::parse_strength("10");
    double strong = br::parse_strength("20");
    mx::Mixed m = mx::mix({{weak, 100}, {strong, 100}});
    CHECK(m.baume > 10);
    CHECK(m.baume < 20);
    // no salt, but the weaker brine's carbonate meets the stronger one's calcium and a trace of
    // calcite comes out, under a tenth of a gram a cubic metre
    CHECK(m.laid[static_cast<std::size_t>(bl::Mineral::halite)] == 0);
    CHECK(m.laid[static_cast<std::size_t>(bl::Mineral::calcite)] > 0);
    CHECK(bl::deposit_mass(m.laid) < 0.001 * 200);
    CHECK_THAT(m.volume, WithinRel(200, 0.01));
    // one parcel is itself
    mx::Mixed one = mx::mix({{strong, 50}});
    CHECK_THAT(one.baume, WithinAbs(20, 1e-6));
    CHECK_THAT(one.volume, WithinRel(50, 1e-9));
}

TEST_CASE("a strong bittern run into a saturated brine salts it out") {
    double saturated = br::parse_strength("26");
    double bittern = br::parse_strength("33");
    mx::Mixed m = mx::mix({{saturated, 100}, {bittern, 100}});
    // the bittern's magnesium chloride pushes the salt past saturation
    CHECK(m.laid[static_cast<std::size_t>(bl::Mineral::halite)] > 0);
    CHECK_THAT(bl::saturation(m.brine, bl::Mineral::halite, 25), WithinAbs(1, 1e-6));
    CHECK(m.volume < 200);
}

TEST_CASE("rain thins a pond, and takes salt back from its floor") {
    double s = br::parse_strength("28");
    mx::Rained bare = mx::rain_on(s, 0.25, 0.02);
    CHECK_THAT(bare.baume_before, WithinAbs(28, 1e-6));
    CHECK(bare.baume_after < bare.baume_before);
    CHECK(bare.dissolved == 0);
    CHECK_THAT(bare.depth, WithinAbs(0.25 * 1 + 0.02, 0.01));
    mx::Rained floored = mx::rain_on(s, 0.25, 0.02, 0.05);
    CHECK(floored.dissolved > 0);
    CHECK(floored.crust < 0.05);
    // it stays a stronger brine, held at saturation by the salt it took back
    CHECK(floored.baume_after > bare.baume_after);
    // a heavy storm on a thin crust takes all of it
    mx::Rained storm = mx::rain_on(s, 0.1, 0.15, 0.002);
    CHECK_THAT(storm.crust, WithinAbs(0, 1e-12));
}

TEST_CASE("what cannot be mixed or rained on") {
    CHECK_THROWS_WITH(mx::mix({}), ContainsSubstring("at least one brine"));
    CHECK_THROWS_WITH(mx::mix({{35, 0}}), ContainsSubstring("more than nothing"));
    CHECK_THROWS_AS(mx::rain_on(35, 0, 0.01), bl::DesignError);
    CHECK_THROWS_AS(mx::rain_on(35, 0.2, -0.01), bl::DesignError);
}

TEST_CASE("bittern mixed back into the sea") {
    double b = br::from_baume(30);
    mx::Outfall o = mx::outfall(b, 2);
    CHECK_THAT((b + o.dilution * 35.16504) / (1 + o.dilution), WithinAbs(37.16504, 1e-9));
    CHECK_THAT(o.salinity, WithinAbs(37.16504, 1e-12));
    // a bittern of 30 Be wants some 140 parts of sea to come within 2 g/kg
    CHECK(o.dilution > 100);
    CHECK(o.dilution < 200);
    // what is left still sinks, a kilogram and a half a cubic metre heavier
    CHECK(o.heavier > 1);
    CHECK(o.heavier < 2);
    CHECK(mx::outfall(b, 5).dilution < o.dilution);
    CHECK_THROWS_WITH(mx::outfall(36, 2), ContainsSubstring("needs no mixing"));
    CHECK_THROWS_AS(mx::outfall(b, 0), bl::DesignError);
}
