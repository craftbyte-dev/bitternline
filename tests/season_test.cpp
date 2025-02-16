#include "bitternline/season.hpp"

#include <cmath>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "run.hpp"

using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;
namespace se = bl::season;
namespace cl = bl::climate;

TEST_CASE("a Mediterranean season runs through the summer") {
    se::Season s = se::of(cl::load(testing::example("south-lagoon.csv")));
    CHECK(s.first == 2);
    // November's 74 mm from a fresh pond just beats its 70 mm of rain
    CHECK(s.last == 11);
    CHECK(s.months == 10);
    CHECK(se::within(s, 7));
    CHECK_FALSE(se::within(s, 12));
    double net = 0;
    for (int m = 2; m <= 11; ++m) {
        net += s.evaporation[static_cast<std::size_t>(m - 1)] -
               s.rain[static_cast<std::size_t>(m - 1)];
    }
    CHECK_THAT(s.net, WithinRel(net, 1e-12));
    CHECK(s.year < s.net);
}

TEST_CASE("a monsoon season crosses the new year") {
    se::Season s = se::of(cl::load(testing::example("monsoon-flats.csv")));
    CHECK(s.first == 10);
    CHECK(s.last == 5);
    CHECK(s.months == 8);
    CHECK(se::within(s, 1));
    CHECK(se::within(s, 10));
    CHECK_FALSE(se::within(s, 7));
    // the rains take back much of what the dry months gave
    CHECK(s.year < 0.6 * s.net);
}

TEST_CASE("a strong brine has a shorter season than fresh water") {
    cl::Climate c = cl::load(testing::example("south-lagoon.csv"));
    se::Season fresh = se::of(c);
    se::Season brine = se::of(c, 0.7);
    CHECK(brine.months <= fresh.months);
    CHECK(brine.net < fresh.net);
}

TEST_CASE("a site that never dries, and one that always does") {
    cl::Climate wet;
    cl::Climate dry;
    for (std::size_t i = 0; i < 12; ++i) {
        wet.months[i] = cl::Month{12, 0.9, 1, 3, std::nan(""), 0.3, std::nan("")};
        dry.months[i] = cl::Month{28, 0.4, 4, 11, std::nan(""), 0, std::nan("")};
    }
    se::Season never = se::of(wet);
    CHECK(never.months == 0);
    CHECK(never.first == 0);
    CHECK_FALSE(se::within(never, 6));
    se::Season always = se::of(dry);
    CHECK(always.months == 12);
    CHECK(se::within(always, 3));
    CHECK_THAT(always.net, WithinRel(always.year, 1e-12));
}
