#include "bitternline/sluice.hpp"

#include <cmath>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bitternline/error.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;
namespace sl = bl::sluice;

TEST_CASE("brine over a broad crested weir") {
    // a metre of crest under 0.2 m of brine with no loss: 1.705 x 0.2^1.5, some 0.15 m3/s
    CHECK_THAT(sl::weir(1, 0.2, 0, 1), WithinRel(1.7049 * std::pow(0.2, 1.5), 0.001));
    CHECK_THAT(sl::weir(2, 0.2), WithinRel(2 * sl::weir(1, 0.2), 1e-12));
    // drowned from below it passes less
    CHECK(sl::weir(1, 0.2, 0.1) < sl::weir(1, 0.2));
    CHECK(sl::weir(1, 0.2, 0.19) < 0.5 * sl::weir(1, 0.2));
    CHECK_THROWS_WITH(sl::weir(1, 0.2, 0.2), ContainsSubstring("stands lower"));
    CHECK_THROWS_AS(sl::weir(0, 0.2), bl::DesignError);
}

TEST_CASE("brine through a gate") {
    // an opening of a quarter square metre under a drop of 0.1 m: 0.6 x 0.25 x sqrt(2g 0.1)
    CHECK_THAT(sl::gate(0.25, 0.1), WithinRel(0.6 * 0.25 * std::sqrt(2 * 9.80665 * 0.1), 1e-12));
    CHECK(sl::gate(0.25, 0) == 0);
    CHECK_THROWS_WITH(sl::gate(0.25, -0.1), ContainsSubstring("higher side"));
}

TEST_CASE("two ponds come level through a gate") {
    double t = sl::level_out(0.25, 0.2, 400000, 200000);
    double k = 0.6 * 0.25 * std::sqrt(2 * 9.80665) * (1.0 / 400000 + 1.0 / 200000);
    CHECK_THAT(t, WithinRel(2 * std::sqrt(0.2) / k, 1e-12));
    // most of the drop goes quickly and the last of it slowly
    double half = sl::partly(0.25, 0.2, 0.1, 400000, 200000);
    CHECK(half < 0.5 * t);
    CHECK_THAT(sl::partly(0.25, 0.2, 0, 400000, 200000), WithinRel(t, 1e-12));
    CHECK_THROWS_WITH(sl::partly(0.25, 0.2, 0.3, 4e5, 2e5), ContainsSubstring("drop left"));
    CHECK_THROWS_AS(sl::level_out(0.25, 0, 4e5, 2e5), bl::DesignError);
    CHECK_THROWS_AS(sl::level_out(0.25, 0.2, 0, 2e5), bl::DesignError);
}
