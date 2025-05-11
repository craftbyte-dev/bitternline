#include "bitternline/levels.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bitternline/error.hpp"
#include "run.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::StartsWith;
using Catch::Matchers::WithinAbs;
namespace lv = bl::levels;

TEST_CASE("the example's June levels against Penman's evaporation") {
    auto log = lv::load(testing::example("south-lagoon-levels.csv"));
    REQUIRE(log.size() == 30);
    CHECK_THAT(log[0].depth, WithinAbs(0.6, 0.002));
    bl::works::Works w = bl::works::load(testing::example("south-lagoon.ini"));
    auto ponds = lv::compare(log, w, bl::climate::load(w.climate));
    REQUIRE(ponds.size() == 3);
    CHECK(ponds[0].pond->name == "P1");
    // P1 falls a millimetre a day faster for its seepage, which the prediction counts
    CHECK_THAT(ponds[0].measured, WithinAbs(0.0089, 0.0004));
    CHECK(ponds[0].predicted > ponds[1].predicted);
    for (const lv::Pond& p : ponds) {
        INFO(p.pond->name);
        CHECK(p.ratio > 0.7);
        CHECK(p.ratio < 1.3);
    }
}

TEST_CASE("what a log of levels cannot hold") {
    CHECK_THROWS_WITH(lv::parse("date,pond,level mm\n2025-06-01,A,-5\n"),
                      ContainsSubstring("line 2: level mm is from 0 to 3000"));
    CHECK_THROWS_WITH(lv::parse("date,pond,level mm\n2025-13-01,A,5\n"),
                      ContainsSubstring("line 2: a date is written"));
    CHECK_THROWS_WITH(lv::parse("date,pond,level mm\n2025-06-01,,5\n"),
                      ContainsSubstring("names its pond"));
    CHECK_THROWS_WITH(lv::load("no-such-levels.csv"), ContainsSubstring("cannot read"));
}

TEST_CASE("levels sets each pond's fall beside Penman's") {
    testing::Ran r = testing::run({"levels", testing::example("south-lagoon-levels.csv"), "--works",
                                   testing::example("south-lagoon.ini")});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("pond  readings  measured mm/d  predicted mm/d  ratio\nP1"));
    testing::Ran j = testing::run({"levels", testing::example("south-lagoon-levels.csv"), "--works",
                                   testing::example("south-lagoon.ini"), "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"ratio\": "));
    CHECK(testing::run({"levels", testing::example("south-lagoon-levels.csv")}).code ==
          bl::cli::usage);
}
