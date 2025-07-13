#include "bitternline/ship.hpp"

#include <cmath>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bitternline/error.hpp"
#include "run.hpp"

using Catch::Approx;
using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::StartsWith;
namespace sh = bl::ship;

TEST_CASE("a year's salt in coasters") {
    // 5000 t ships under a 500 t/h loader running 70 per cent of the time
    sh::Berth b{5e6, 500 / 3.6};
    sh::Year y = sh::of(30e6, b);
    CHECK(y.ships == 6);
    CHECK(y.berth_days == Approx((5000 / 350.0 + 4) / 24));
    CHECK(y.occupancy == Approx(6 * y.berth_days / 365));
    CHECK(y.laytime == 0);
    CHECK(y.demurrage == 0);
    // what the works makes in the hours a ship loads is little beside its cargo
    CHECK(y.ready < 5e6);
    CHECK(y.ready > 0.99 * 5e6);
    // a part load is a ship all the same
    CHECK(sh::of(30e6 + 1, b).ships == 7);
}

TEST_CASE("demurrage over the laytime, despatch under it") {
    sh::Berth b{5e6, 500 / 3.6};
    b.demurrage = 8000;
    b.despatch = 4000;
    // 6000 t a day allows 0.833 days; loading takes 0.595
    b.terms = 6e6;
    sh::Year quick = sh::of(30e6, b);
    CHECK(quick.laytime == Approx(5.0 / 6));
    CHECK(quick.demurrage == Approx(6 * (5000 / 350.0 / 24 - 5.0 / 6) * 4000));
    CHECK(quick.demurrage < 0);
    // 10000 t a day allows half a day, so every ship runs over
    b.terms = 10e6;
    sh::Year slow = sh::of(30e6, b);
    CHECK(slow.demurrage == Approx(6 * (5000 / 350.0 / 24 - 0.5) * 8000));
    CHECK(slow.demurrage > 0);
}

TEST_CASE("what a berth cannot take") {
    CHECK_THROWS_AS(sh::of(0, {5e6, 100}), bl::DesignError);
    CHECK_THROWS_AS(sh::of(1e6, {0, 100}), bl::DesignError);
    sh::Berth b{5e6, 100};
    b.running = 1.5;
    CHECK_THROWS_AS(sh::of(1e6, b), bl::DesignError);
    b = {5e6, 100};
    b.terms = -1;
    CHECK_THROWS_AS(sh::of(1e6, b), bl::DesignError);
    CHECK_THROWS_WITH(sh::of(1e9, {1, 100}), ContainsSubstring("a million ships"));
    CHECK_THROWS_AS(sh::of(std::nan(""), {5e6, 100}), bl::DesignError);
    CHECK(sh::of(1e-12, {5e6, 100}).ships == 1);
    // a slow loader cannot load a large crop in a year
    CHECK_THROWS_WITH(sh::of(2e9, {5e6, 20}), ContainsSubstring("per cent of the year"));
}

TEST_CASE("ship gives the year's ships for a works or a mass") {
    testing::Ran r = testing::run({"ship", "--mass", "30000", "--cargo", "5000t", "--rate", "500"});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("salt   30000 t a year in ships of 5000 t"));
    CHECK_THAT(r.out, ContainsSubstring("ships  6 a year"));
    testing::Ran w =
        testing::run({"ship", testing::example("delta-flats.ini"), "--cargo", "8000t", "--rate",
                      "600", "--terms", "8000", "--demurrage", "9000", "--json"});
    CHECK(w.code == bl::cli::ok);
    CHECK_THAT(w.out, ContainsSubstring("\"laytime_d\": 1.0"));
    CHECK_THAT(w.out, ContainsSubstring("\"demurrage\": -"));
    CHECK(testing::run({"ship", "--mass", "30000", "--cargo", "5000t"}).code == bl::cli::usage);
    CHECK_THAT(testing::run({"ship", "--cargo", "5000t", "--rate", "500"}).err,
               ContainsSubstring("the --mass of salt shipped a year"));
    CHECK_THAT(testing::run({"ship", testing::example("south-lagoon.ini"), "--mass", "1", "--cargo",
                             "5000t", "--rate", "500"})
                   .err,
               ContainsSubstring("not both"));
    CHECK(testing::run({"ship", "--mass", "30000", "--cargo", "5000t", "--rate", "500",
                        "--demurrage", "9000"})
              .code == bl::cli::usage);
}
