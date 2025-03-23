#include "bitternline/grade.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bitternline/wash.hpp"

using Catch::Matchers::ContainsSubstring;
namespace gr = bl::grade;

namespace {

const gr::Grade& named(std::string_view name) {
    for (const gr::Grade& g : gr::all()) {
        if (g.name == name) {
            return g;
        }
    }
    FAIL("no grade " << name);
    return gr::all().front();
}

}  // namespace

TEST_CASE("raw solar salt is food and road salt but not plant feed") {
    bl::purity::Salt raw = bl::purity::of_crust(25.7, 29);
    CHECK(gr::short_of(raw, named("road de-icing")).empty());
    CHECK(gr::short_of(raw, named("food")).empty());
    auto feed = gr::short_of(raw, named("chlor-alkali feed"));
    REQUIRE_FALSE(feed.empty());
    CHECK_THAT(feed.front(), ContainsSubstring("sodium chloride 97.38 % under 99.0 %"));
    CHECK(feed.size() >= 3);
}

TEST_CASE("washing lifts salt into the better grades") {
    bl::purity::Salt washed = bl::wash::wash(bl::purity::of_crust(25.7, 29)).salt;
    CHECK(gr::short_of(washed, named("food")).empty());
    auto softener = gr::short_of(washed, named("water softener"));
    // still a little short of what softener salt asks
    CHECK_FALSE(softener.empty());
}

TEST_CASE("grades run from the least asked to the most") {
    const auto& g = gr::all();
    REQUIRE(g.size() == 5);
    CHECK(g.front().least_sodium_chloride < g[2].least_sodium_chloride);
    bl::purity::Salt pure{1, 0, 0, 0, 0, 0, 0};
    for (const gr::Grade& x : g) {
        CHECK(gr::short_of(pure, x).empty());
    }
}
