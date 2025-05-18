#include "bitternline/cost.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bitternline/error.hpp"
#include "run.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::StartsWith;
using Catch::Matchers::WithinRel;
namespace co = bl::cost;

TEST_CASE("a year's running costs for the example works") {
    bl::works::Works w = bl::works::load(testing::example("south-lagoon.ini"));
    bl::climate::Climate c = bl::climate::load(w.climate);
    auto items = co::year(w, c);
    REQUIRE(items.size() == 5);
    for (const co::Item& i : items) {
        INFO(i.what);
        CHECK(i.cost > 0);
    }
    // twice the price of power doubles the pumping and nothing else
    co::Prices dear;
    dear.energy = 0.3;
    auto more = co::year(w, c, dear);
    CHECK_THAT(more[0].cost, WithinRel(2 * items[0].cost, 1e-9));
    CHECK_THAT(more[2].cost, WithinRel(items[2].cost, 1e-9));
    // with the sea's level in the works file the intake's lift is the works' own, not the price's
    co::Prices high;
    high.intake_lift = 10;
    CHECK_THAT(co::year(w, c, high)[0].cost, WithinRel(items[0].cost, 1e-9));
    co::Prices bad;
    bad.harvest_rate = 0;
    CHECK_THROWS_AS(co::year(w, c, bad), bl::DesignError);
    bad = {};
    bad.wash = -1;
    CHECK_THROWS_AS(co::year(w, c, bad), bl::DesignError);
}

TEST_CASE("cost lists the year's costs and the cost of a tonne") {
    testing::Ran r = testing::run({"cost", testing::example("south-lagoon.ini")});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("south lagoon saltworks at its capacity, "));
    CHECK_THAT(r.out, ContainsSubstring("pumping the seawater in"));
    CHECK_THAT(r.out, ContainsSubstring("a tonne"));
    testing::Ran j =
        testing::run({"cost", testing::example("south-lagoon.ini"), "--energy", "0.2", "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"per_tonne\": "));
    CHECK(
        testing::run({"cost", testing::example("south-lagoon.ini"), "--harvest-rate", "0"}).code ==
        bl::cli::failed);
}

TEST_CASE("what a works uses in a year") {
    bl::works::Works w = bl::works::load(testing::example("south-lagoon.ini"));
    bl::climate::Climate c = bl::climate::load(w.climate);
    co::Use u = co::use(w, c);
    CHECK(u.intake_kwh > u.lift_kwh);
    CHECK(u.salt > 20000);
    CHECK_THAT(u.harvest_hours, WithinRel(u.salt / 150, 1e-12));
    CHECK(u.dike_km > 5);
    auto items = co::year(w, c);
    CHECK_THAT(items[0].cost, WithinRel(u.intake_kwh * 0.15, 1e-12));
}

TEST_CASE("carbon from pumping and harvesting") {
    testing::Ran r = testing::run({"carbon", testing::example("south-lagoon.ini")});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("south lagoon saltworks at its capacity, "));
    CHECK_THAT(r.out, ContainsSubstring("kg a tonne of salt"));
    testing::Ran green =
        testing::run({"carbon", testing::example("south-lagoon.ini"), "--grid", "0", "--json"});
    CHECK_THAT(green.out, ContainsSubstring("\"pumping_t\": 0.0"));
    CHECK(testing::run({"carbon", testing::example("south-lagoon.ini"), "--grid", "-1"}).code ==
          bl::cli::usage);
}
