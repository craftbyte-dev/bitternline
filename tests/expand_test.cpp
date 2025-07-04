#include "bitternline/expand.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bitternline/capacity.hpp"
#include "bitternline/error.hpp"
#include "run.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::StartsWith;
namespace ex = bl::expand;

TEST_CASE("the example works grown to make half again its salt") {
    bl::works::Works w = bl::works::load(testing::example("south-lagoon.ini"));
    bl::climate::Climate c = bl::climate::load(w.climate);
    double now = bl::capacity::of(w, c).salt;
    ex::Plan p = ex::to(w, c, 1.5 * now);
    CHECK(p.salt >= 1.5 * now);
    CHECK_FALSE(p.added.empty());
    // the leaking intake holds the example back, so it grows first
    CHECK(p.added.count("I1") == 1);
    // a crop it already makes needs nothing added
    ex::Plan same = ex::to(w, c, 0.5 * now);
    CHECK(same.added.empty());
    CHECK_THROWS_AS(ex::to(w, c, 0), bl::DesignError);
    CHECK_THROWS_AS(ex::to(w, c, now, 0), bl::DesignError);
    CHECK_THROWS_AS(ex::to(w, c, now, 1.5), bl::DesignError);
    // a finer step grows the works no further than the target needs, nor less than it
    ex::Plan fine = ex::to(w, c, 1.5 * now, 0.02);
    CHECK(fine.salt >= 1.5 * now);
    CHECK(fine.grown.total_area() <= p.grown.total_area() + 1e-6);
    CHECK_THROWS_WITH(ex::to(w, c, 1e12), ContainsSubstring("a hundred steps"));
}

TEST_CASE("lining a leaking pond, the most gained first") {
    bl::works::Works w = bl::works::load(testing::example("south-lagoon.ini"));
    bl::climate::Climate c = bl::climate::load(w.climate);
    double now = bl::capacity::of(w, c).salt;
    std::vector<ex::Lining> l = ex::linings(w, c);
    // only the example's intake and first concentrator are given a seepage, 1 mm a day
    REQUIRE(l.size() == 2);
    CHECK(l[0].pond == "P1");
    CHECK(l[1].pond == "I1");
    for (std::size_t i = 0; i < l.size(); ++i) {
        CHECK(l[i].pond != "B1");
        CHECK(l[i].salt >= now - 1e-6);
        if (i > 0) {
            CHECK(l[i].salt <= l[i - 1].salt);
        }
    }
    CHECK(l.front().salt > now);
    // a pond already as tight as the lining is left out
    CHECK(ex::linings(w, c, 0.01).empty());
    CHECK_THROWS_AS(ex::linings(w, c, -1), bl::DesignError);
}

TEST_CASE("expand lists what each pond gains") {
    testing::Ran r =
        testing::run({"expand", testing::example("south-lagoon.ini"), "--to", "45000"});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("south lagoon saltworks grown from "));
    CHECK_THAT(r.out, ContainsSubstring("I1"));
    testing::Ran j =
        testing::run({"expand", testing::example("south-lagoon.ini"), "--to", "45000", "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"added_ha\": "));
    CHECK(testing::run({"expand", testing::example("south-lagoon.ini")}).code == bl::cli::usage);
    CHECK_THAT(r.out, ContainsSubstring("or line one pond's floor instead"));
    CHECK_THAT(r.out, ContainsSubstring("held back  from 3.5 to 4.2 Be, once grown "));
    CHECK_THAT(j.out, ContainsSubstring("\"held_back_after_be\": ["));
    CHECK_THAT(j.out, ContainsSubstring("\"lining\": ["));
    // finer steps overshoot the target by less
    testing::Ran fine = testing::run(
        {"expand", testing::example("south-lagoon.ini"), "--to", "45000", "--step", "2", "--json"});
    CHECK(fine.code == bl::cli::ok);
    CHECK(testing::run(
              {"expand", testing::example("south-lagoon.ini"), "--to", "45000", "--step", "0"})
              .code == bl::cli::usage);
    // with the floors lined tighter than they leak, there is nothing to line
    testing::Ran tight = testing::run(
        {"expand", testing::example("south-lagoon.ini"), "--to", "45000", "--lined", "2mm"});
    CHECK_THAT(tight.out, !ContainsSubstring("line one pond"));
}
