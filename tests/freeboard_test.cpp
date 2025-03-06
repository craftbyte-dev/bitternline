#include "bitternline/freeboard.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bitternline/error.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;
namespace fb = bl::freeboard;

TEST_CASE("wind piles shallow brine against the far dike") {
    // 20 m/s across a kilometre of brine half a metre deep: some sixteen centimetres
    CHECK_THAT(fb::setup(20, 1000, 0.5), WithinAbs(0.165, 0.002));
    // the Zuider Zee formula in its own units: 50 mph over 2 miles of 3 feet gives 1.19 feet
    double mph = 50 * 0.44704;
    double s = fb::setup(mph, 2 * 1609.344, 3 * 0.3048) / 0.3048;
    CHECK_THAT(s, WithinRel(50.0 * 50 * 2 / (1400 * 3), 0.001));
    CHECK(fb::setup(20, 1000, 1) < fb::setup(20, 1000, 0.5));
}

TEST_CASE("waves in a shallow pond are held down by its depth") {
    fb::Waves shallow = fb::waves(15, 1500, 0.5);
    fb::Waves deep = fb::waves(15, 1500, 5);
    CHECK(shallow.height < deep.height);
    CHECK(shallow.height > 0.1);
    CHECK(shallow.height < 0.4);
    CHECK(shallow.period > 1);
    CHECK(shallow.period < 3);
    // a longer fetch raises taller waves
    CHECK(fb::waves(15, 3000, 0.5).height > shallow.height);
}

TEST_CASE("run up a dike's face") {
    fb::Waves w{0.25, 2};
    double gentle = fb::runup(w, 4);
    double steep = fb::runup(w, 2);
    CHECK(steep > gentle);
    CHECK_THAT(fb::runup(w, 2, 0.5), WithinRel(steep * 0.5, 1e-12));
    // a vertical face is capped at two and a half heights
    CHECK_THAT(fb::runup(w, 0.01), WithinRel(2.5 * 0.25, 1e-12));
    CHECK(fb::runup({0, 2}, 3) == 0);
}

TEST_CASE("the freeboard a crystallizer dike needs") {
    fb::Freeboard f = fb::needed({15, 400, 0.25, 3, 0.8});
    CHECK_THAT(f.total, WithinRel(f.setup + f.runup + 0.15, 1e-12));
    CHECK(f.total > 0.2);
    CHECK(f.total < 0.6);
    CHECK_THROWS_WITH(fb::needed({0, 400, 0.25}), ContainsSubstring("more than nothing"));
    CHECK_THROWS_WITH(fb::needed({15, 400, 0.25, 3, 1.5}), ContainsSubstring("roughness"));
    CHECK_THROWS_AS(fb::needed({15, 400, 0.25}, -1), bl::DesignError);
}
