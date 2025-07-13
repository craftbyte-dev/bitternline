#include "bitternline/haul.hpp"

#include <cmath>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bitternline/error.hpp"
#include "run.hpp"

using Catch::Approx;
using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::StartsWith;
namespace hl = bl::haul;

TEST_CASE("a year's salt carried twenty kilometres") {
    hl::Haul h = hl::of(30e6, 20000);
    // 30 min loaded, 24 min back, 10 to load and 8 to tip
    CHECK(h.trip == Approx(72 * 60.0));
    CHECK(h.trips_a_day == 8);
    CHECK(h.loads == 1200);
    // a truck makes 2000 trips a year, so one carries it with room to spare
    CHECK(h.trucks == 1);
    CHECK(h.used == Approx(0.6));
    CHECK(h.kilometres == Approx(48000));
    CHECK(h.litres == Approx(20 * 1200 * 0.66));
    CHECK(h.carbon == Approx(h.litres * hl::diesel_carbon));
    CHECK(h.carbon_a_tonne == Approx(h.carbon / 30000));
}

TEST_CASE("the trucks a short season needs, and a part load") {
    hl::Fleet f;
    f.days = 60;
    hl::Haul h = hl::of(30e6 + 1, 20000, f);
    CHECK(h.loads == 1201);
    CHECK(h.trucks == 3);
    CHECK(h.used < 1);
    CHECK(h.used > 0.8);
    // a smaller truck needs more loads and more trucks
    f.payload = 12000;
    CHECK(hl::of(30e6, 20000, f).trucks > h.trucks);
}

TEST_CASE("what a haul cannot be") {
    CHECK_THROWS_AS(hl::of(0, 1000), bl::DesignError);
    CHECK_THROWS_AS(hl::of(1e6, 0), bl::DesignError);
    hl::Fleet f;
    f.payload = 0;
    CHECK_THROWS_AS(hl::of(1e6, 1000, f), bl::DesignError);
    f = {};
    f.load = -1;
    CHECK_THROWS_AS(hl::of(1e6, 1000, f), bl::DesignError);
    f = {};
    f.hours = 25;
    CHECK_THROWS_AS(hl::of(1e6, 1000, f), bl::DesignError);
    f = {};
    f.hours = 2;
    CHECK_THROWS_WITH(hl::of(1e6, 200000, f),
                      ContainsSubstring("longer than a truck's working day"));
    f = {};
    f.payload = 1e-3;
    CHECK_THROWS_WITH(hl::of(1e6, 1000, f), ContainsSubstring("ten million loads"));
    CHECK_THROWS_AS(hl::of(std::nan(""), 1000), bl::DesignError);
    // a crumb of salt is still a load for one truck
    CHECK(hl::of(1e-12, 1000).loads == 1);
    CHECK(hl::of(1e-12, 1000).trucks == 1);
    CHECK_THROWS_AS(hl::of(1e6, HUGE_VAL), bl::DesignError);
}

TEST_CASE("haul gives the trucks for a works or a mass") {
    testing::Ran r = testing::run({"haul", "--mass", "30000", "--distance", "20km"});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("salt        30000 t a year, 20.0 km each way"));
    CHECK_THAT(r.out, ContainsSubstring("trucks      1 of 25 t"));
    testing::Ran w = testing::run({"haul", testing::example("south-lagoon.ini"), "--distance",
                                   "35km", "--days", "120", "--json"});
    CHECK(w.code == bl::cli::ok);
    CHECK_THAT(w.out, ContainsSubstring("\"trucks\": "));
    CHECK_THAT(w.out, ContainsSubstring("\"carbon_kg_per_t\": "));
    CHECK(testing::run({"haul", "--mass", "30000"}).code == bl::cli::usage);
    // 1200 loads, 8 trips a truck a day: two trucks clear it in 75 days
    testing::Ran fleet =
        testing::run({"haul", "--mass", "30000", "--distance", "20km", "--trucks", "2"});
    CHECK_THAT(fleet.out, ContainsSubstring("with 2 trucks  75 working days to clear"));
    testing::Ran fleet_json =
        testing::run({"haul", "--mass", "30000", "--distance", "20km", "--trucks", "3", "--json"});
    CHECK_THAT(fleet_json.out, ContainsSubstring("\"days_to_clear\": 50.0"));
    CHECK(testing::run({"haul", "--mass", "30000", "--distance", "20km", "--trucks", "0"}).code ==
          bl::cli::usage);
    CHECK_THAT(testing::run({"haul", "--distance", "20km"}).err,
               ContainsSubstring("the --mass of salt carried a year"));
    CHECK(testing::run(
              {"haul", testing::example("south-lagoon.ini"), "--mass", "1000", "--distance", "1km"})
              .code == bl::cli::usage);
}
