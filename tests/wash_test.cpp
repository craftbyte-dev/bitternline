#include "bitternline/wash.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bitternline/error.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;
namespace ws = bl::wash;

TEST_CASE("washing with saturated brine cleans the salt and loses none of it") {
    bl::purity::Salt raw = bl::purity::of_crust(25.7, 29);
    ws::Washed w = ws::wash(raw);
    CHECK(w.salt.sodium_chloride > raw.sodium_chloride);
    CHECK(w.salt.magnesium < 0.3 * raw.magnesium);
    CHECK(w.salt.calcium < raw.calcium);
    CHECK(w.dissolved == 0);
    CHECK_THAT(w.liquor, WithinAbs(0.5, 1e-12));
    // washed solar salt reaches 99 per cent and more
    CHECK(w.salt.sodium_chloride > 0.985);
}

TEST_CASE("seawater dissolves salt and leaves its own magnesium behind") {
    bl::purity::Salt raw = bl::purity::of_crust(25.7, 29);
    ws::Options sea;
    sea.liquor = ws::Liquor::seawater;
    ws::Washed w = ws::wash(raw, sea);
    CHECK(w.dissolved > 50);
    CHECK(w.salt.magnesium > ws::wash(raw).salt.magnesium);
    ws::Options fresh;
    fresh.liquor = ws::Liquor::fresh;
    CHECK(ws::wash(raw, fresh).dissolved > w.dissolved);
}

TEST_CASE("liquors by name, and what a washer cannot do") {
    CHECK(ws::liquor_named("Seawater") == ws::Liquor::seawater);
    CHECK(ws::liquor_named("fresh") == ws::Liquor::fresh);
    CHECK_FALSE(ws::liquor_named("milk").has_value());
    bl::purity::Salt raw = bl::purity::of_crust(25.7, 29);
    ws::Options bad;
    bad.ratio = 0;
    CHECK_THROWS_WITH(ws::wash(raw, bad), ContainsSubstring("more than no liquor"));
    bad = {};
    bad.efficiency = 1.5;
    CHECK_THROWS_WITH(ws::wash(raw, bad), ContainsSubstring("efficiency"));
}
