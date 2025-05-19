#include "bitternline/survey.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bitternline/error.hpp"
#include "run.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::StartsWith;
using Catch::Matchers::WithinAbs;
namespace sv = bl::survey;

TEST_CASE("a level floor needs no work") {
    std::vector<sv::Point> flat{{0, 0, 0.4}, {10, 0, 0.4}, {0, 10, 0.4}, {10, 10, 0.4}};
    sv::Floor f = sv::of(flat, 400, 0.25);
    CHECK_THAT(f.mean, WithinAbs(0.4, 1e-12));
    CHECK_THAT(f.spread, WithinAbs(0, 1e-12));
    CHECK(f.dry == 0);
    CHECK(f.cut == 0);
    CHECK(f.fill == 0);
}

TEST_CASE("a floor with a high corner and a low patch") {
    std::vector<sv::Point> rough{{0, 0, 0.30}, {10, 0, 0.40}, {0, 10, 0.40}, {10, 10, 0.70}};
    sv::Floor f = sv::of(rough, 400, 0.25, 0.02);
    CHECK_THAT(f.mean, WithinAbs(0.45, 1e-12));
    // the high corner stands out of brine worked a quarter of a metre over the mean
    CHECK_THAT(f.dry, WithinAbs(0.25, 1e-12));
    CHECK_THAT(f.pockets, WithinAbs(0.75, 1e-12));
    CHECK_THAT(f.cut, WithinAbs((0.25 - 0.02) * 100, 1e-9));
    CHECK_THAT(f.fill, WithinAbs((0.13 + 0.03 + 0.03) * 100, 1e-9));
    CHECK_THROWS_AS(sv::of(rough, 0, 0.25), bl::DesignError);
}

TEST_CASE("the example crystallizer's survey") {
    auto points = sv::load(testing::example("c1-survey.csv"));
    REQUIRE(points.size() == 100);
    sv::Floor f = sv::of(points, 9e4, 0.25);
    CHECK(f.spread > 0.01);
    CHECK(f.spread < 0.08);
    CHECK(f.lowest < f.mean - 0.04);
    CHECK(f.dry == 0);
    CHECK(f.cut > 0);
    CHECK(f.fill > 0);
    CHECK_THROWS_WITH(sv::parse("x m,y m,floor m\n0,0,1\n"), ContainsSubstring("at least four"));
    CHECK_THROWS_WITH(sv::load("no-such-survey.csv"), ContainsSubstring("cannot read"));
}

TEST_CASE("survey reads a pond's floor") {
    testing::Ran r = testing::run(
        {"survey", testing::example("c1-survey.csv"), "--area", "9ha", "--depth", "0.25"});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("100 points over 9.0 ha\n\n"));
    CHECK_THAT(r.out, ContainsSubstring("dry at 25 cm"));
    testing::Ran j = testing::run({"survey", testing::example("c1-survey.csv"), "--area", "9ha",
                                   "--depth", "0.25", "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"cut_m3\": "));
    CHECK(testing::run({"survey", testing::example("c1-survey.csv")}).code == bl::cli::usage);
}
