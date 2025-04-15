#include "bitternline/sensitivity.hpp"

#include <map>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "run.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::StartsWith;
namespace sn = bl::sensitivity;

TEST_CASE("the example works under each change") {
    bl::works::Works w = bl::works::load(testing::example("south-lagoon.ini"));
    bl::climate::Climate c = bl::climate::load(w.climate);
    auto cases = sn::cases(w, c);
    REQUIRE(cases.size() == 14);
    CHECK(cases[0].change == "as it stands");
    CHECK(cases[0].against == 0);
    std::map<std::string, double> by;
    for (const sn::Case& x : cases) {
        by[x.change] = x.against;
    }
    CHECK(by["rain halved"] > 0);
    CHECK(by["rain half again"] < 0);
    CHECK(by["wind a fifth more"] > 0);
    CHECK(by["sun a tenth more"] > 0);
    CHECK(by["five points damper"] < 0);
    CHECK(by["no seepage"] > 0);
    CHECK(by["twice the seepage"] < 0);
    CHECK(by["an intake a tenth weaker"] < 0);
}

TEST_CASE("sensitivity tabulates the changes") {
    testing::Ran r = testing::run({"sensitivity", testing::example("south-lagoon.ini")});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("south lagoon saltworks, the salt it can make under each "
                                 "change\n\nchange                    salt t  against it %\n"
                                 "as it stands               33665"));
    CHECK_THAT(r.out, ContainsSubstring("twice the seepage"));
    testing::Ran j = testing::run({"sensitivity", testing::example("south-lagoon.ini"), "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"change\": \"rain halved\""));
}
