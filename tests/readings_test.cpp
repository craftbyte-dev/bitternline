#include "bitternline/readings.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bitternline/brine.hpp"
#include "bitternline/error.hpp"
#include "run.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;
namespace rd = bl::readings;

namespace {

const char* log_text =
    "date,pond,reading,temperature c\n"
    "2025-06-02,A,10.0,20\n"
    "2025-06-01,A,9.5,20\n"
    "2025-06-03,A,1.0781sg,20\n"
    "2025-06-01,K,27.0,30\n"
    "2025-06-02,K,27.4,30\n"
    "2025-06-03,K,26.8,30\n"
    "2025-06-04,K,25.6,30\n"
    "2025-06-04,Z,5.0,25\n";

const char* small_works =
    "[pond A]\nstage = concentrator\narea = 10\ndepth = 0.5\nin = 3.5\nout = 12\nfeeds = K\n"
    "[pond K]\nstage = crystallizer\narea = 1\ndepth = 0.25\nin = 12\nout = 25\n";

}  // namespace

TEST_CASE("a log read, sorted by date and corrected to 20 C") {
    auto log = rd::parse(log_text);
    REQUIRE(log.size() == 8);
    CHECK(log[0].date.str() == "2025-06-01");
    CHECK(log[0].pond == "A");
    CHECK_THAT(log[0].baume, WithinAbs(9.5, 1e-9));
    CHECK(log[0].line == 3);
    // read at 30 C, a brine is corrected up by about half a degree
    const rd::Reading& k = log[1];
    CHECK(k.pond == "K");
    CHECK_THAT(k.baume - 27.0, WithinAbs(0.52, 0.05));
    // the strength written to six places reads back within a ten thousandth of a gram
    CHECK_THAT(k.salinity, WithinAbs(bl::brine::parse_strength(std::to_string(k.baume)), 1e-4));
}

TEST_CASE("pond by pond, with the rate each is strengthening") {
    auto log = rd::parse(log_text);
    auto ponds = rd::review(log);
    REQUIRE(ponds.size() == 3);
    CHECK(ponds[0].name == "A");
    CHECK(ponds[0].count == 3);
    CHECK_THAT(ponds[0].rate, WithinAbs(0.5, 0.02));
    CHECK(ponds[0].last.date.str() == "2025-06-03");
    CHECK(ponds[1].name == "K");
    CHECK(ponds[1].rate < -0.2);
    CHECK(ponds[0].findings.empty());
    CHECK_FALSE(ponds[0].in.has_value());
}

TEST_CASE("against the works, the ponds out of their strengths are named") {
    auto log = rd::parse(log_text);
    bl::works::Works w = bl::works::parse(small_works);
    auto ponds = rd::review(log, &w, 7, 0.3);
    REQUIRE(ponds.size() == 3);
    CHECK(ponds[0].name == "A");
    CHECK(ponds[1].name == "K");
    CHECK(ponds[2].name == "Z");
    CHECK_THAT(*ponds[1].out, WithinAbs(25, 1e-9));
    REQUIRE(ponds[1].findings.size() == 2);
    CHECK_THAT(ponds[1].findings[0], ContainsSubstring("over the 25.0: let its bittern out"));
    CHECK_THAT(ponds[1].findings[1], ContainsSubstring("weakening by"));
    REQUIRE(ponds[2].findings.size() == 1);
    CHECK_THAT(ponds[2].findings[0], ContainsSubstring("the works has no pond Z"));
}

TEST_CASE("the example log finds the leaking pond and the full crystallizer") {
    auto log = rd::load(testing::example("south-lagoon-readings.csv"));
    bl::works::Works w = bl::works::load(testing::example("south-lagoon.ini"));
    auto ponds = rd::review(log, &w);
    REQUIRE(ponds.size() == 8);
    CHECK(ponds[0].name == "I1");
    for (const rd::Pond& p : ponds) {
        INFO(p.name);
        if (p.name == "P3") {
            REQUIRE_FALSE(p.findings.empty());
            CHECK_THAT(p.findings.back(), ContainsSubstring("weakening"));
        } else if (p.name == "C2") {
            REQUIRE_FALSE(p.findings.empty());
            CHECK_THAT(p.findings[0], ContainsSubstring("let its bittern out"));
        } else {
            CHECK(p.findings.empty());
        }
    }
}

TEST_CASE("what a log cannot hold") {
    CHECK_THROWS_WITH(rd::parse("date,pond,reading,temperature c\n2025-06-31,A,10,20\n"),
                      ContainsSubstring("line 2: a date is written"));
    CHECK_THROWS_WITH(rd::parse("date,pond,reading,temperature c\n2025-06-01,A,ten,20\n"),
                      ContainsSubstring("line 2: a reading is degrees Baume"));
    CHECK_THROWS_WITH(rd::parse("date,pond,reading,temperature c\n2025-06-01,,10,20\n"),
                      ContainsSubstring("names its pond"));
    CHECK_THROWS_WITH(rd::parse("date,pond,reading,temperature c\n2025-06-01,A,10,80\n"),
                      ContainsSubstring("line 2: a brine is read between"));
    CHECK_THROWS_WITH(rd::parse("date,pond,reading\n"),
                      ContainsSubstring("no column temperature c"));
    CHECK_THROWS_WITH(rd::load("no-such-log.csv"),
                      ContainsSubstring("cannot read no-such-log.csv"));
}
