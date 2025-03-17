#include "bitternline/heat.hpp"

#include <cmath>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bitternline/error.hpp"
#include "run.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;
namespace ht = bl::heat;

TEST_CASE("a summer pond balances a few degrees above the air") {
    bl::climate::Climate c = bl::climate::load(testing::example("south-lagoon.csv"));
    ht::Balance b = ht::equilibrium(c, 7);
    double air = c.months[6].temperature;
    CHECK(b.celsius > air - 3);
    CHECK(b.celsius < air + 8);
    // what comes in goes out
    CHECK_THAT(b.solar + b.sky, WithinAbs(b.emitted + b.latent + b.sensible, 1e-6));
    CHECK(b.latent > b.sensible);
}

TEST_CASE("a strong brine runs warmer than fresh water in the same sun") {
    bl::climate::Climate c = bl::climate::load(testing::example("south-lagoon.csv"));
    double fresh = ht::equilibrium(c, 7, 1).celsius;
    double crystallizer = ht::equilibrium(c, 7, 0.72).celsius;
    double bittern = ht::equilibrium(c, 7, 0.55).celsius;
    CHECK(crystallizer > fresh + 1);
    CHECK(bittern > crystallizer);
    // a pale salt floor showing through keeps it cooler
    CHECK(ht::equilibrium(c, 7, 0.72, 0.25).celsius < crystallizer);
}

TEST_CASE("a winter pond is cooler than a summer one") {
    bl::climate::Climate c = bl::climate::load(testing::example("south-lagoon.csv"));
    CHECK(ht::equilibrium(c, 1).celsius < ht::equilibrium(c, 7).celsius);
    CHECK_THROWS_WITH(ht::equilibrium(c, 7, 0), ContainsSubstring("water activity"));
}
