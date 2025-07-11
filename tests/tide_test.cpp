#include "bitternline/tide.hpp"

#include <cmath>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bitternline/error.hpp"
#include "run.hpp"

using Catch::Approx;
using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::StartsWith;
namespace td = bl::tide;

TEST_CASE("a tide is a mean and its harmonic parts") {
    td::Tide t = td::of(0.2, 0.8, 0.3);
    REQUIRE(t.parts.size() == 2);
    CHECK(t.at(0) == Approx(1.3));
    CHECK(t.reach() == Approx(1.1));
    // half an M2 period on, the lunar part is at its low and the solar nearly so
    CHECK(t.at(6.2103) < -0.5);
    CHECK_THROWS_AS(td::of(0, -0.1, 0), bl::DesignError);
}

TEST_CASE("a sill at the mean lets the sea in half the time") {
    td::Tide t = td::of(0, 1.0, 0);
    td::Intake r = td::intake(t, 0, -2, 1.0);
    CHECK(r.hours_mean == Approx(12).margin(0.1));
    CHECK(r.highest == Approx(1).margin(1e-3));
    CHECK(r.lowest == Approx(-1).margin(1e-3));
    CHECK(r.days == 29);
    // a pond held higher than the sill is what the sea must pass
    td::Intake held = td::intake(t, 0, 0.5, 1.0);
    CHECK(held.hours_mean < r.hours_mean);
    CHECK(held.volume_mean < r.volume_mean);
    // the flow goes as the opening
    CHECK(td::intake(t, 0, -2, 2.0).volume_mean == Approx(2 * r.volume_mean));
}

TEST_CASE("a high sill lets the sea in only at springs") {
    td::Tide t = td::of(0, 0.8, 0.3);
    td::Intake r = td::intake(t, 0.9, -1, 1.0);
    CHECK(r.hours_least == 0);
    CHECK(r.hours_most > 2);
    CHECK(r.volume_least == 0);
    CHECK_THROWS_WITH(td::gate_for(t, 0.9, -1, 1000), ContainsSubstring("neap"));
    CHECK_THROWS_WITH(td::gate_for(t, 2.0, -1, 1000), ContainsSubstring("never"));
    // a sill above every tide lets nothing in, and one below every tide is always open
    CHECK(td::intake(t, 1.2, -1, 1.0).volume_most == 0);
    CHECK(td::intake(t, -1.2, -2, 1.0).hours_least == Approx(24));
    CHECK_THROWS_AS(td::intake(t, 0, 0, 0), bl::DesignError);
    CHECK_THROWS_AS(td::intake(t, 0, 0, 1, 0.5), bl::DesignError);
    CHECK_THROWS_AS(td::intake(t, 0, 0, 1, HUGE_VAL), bl::DesignError);
    CHECK_THROWS_AS(td::intake(t, std::nan(""), 0, 1), bl::DesignError);
    CHECK_THROWS_AS(td::of(0, std::nan(""), 0), bl::DesignError);
}

TEST_CASE("the spells a gate stands open in a day") {
    td::Tide t = td::of(0, 1.0, 0);
    // a sill at the mean opens on two half day tides, the first already open at midnight
    auto w = td::windows(t, 0, -2, 1.0, 0);
    REQUIRE(w.size() == 3);
    CHECK(w[0].opens == 0);
    CHECK(w[0].closes == Approx(12.4206 / 4).margin(1.0 / 60));
    CHECK(w[1].opens == Approx(3 * 12.4206 / 4).margin(1.0 / 60));
    CHECK(w[1].closes - w[1].opens == Approx(12.4206 / 2).margin(1.0 / 60));
    CHECK(w[2].closes == Approx(24));
    // the spells hold the day's seawater, and day two starts where day one ends
    double sum = 0;
    for (const td::Window& one : w) {
        sum += one.volume;
    }
    CHECK(sum == Approx(td::intake(t, 0, -2, 1.0, 1).volume_mean).epsilon(1e-9));
    CHECK(td::windows(t, 0, -2, 1.0, 1).front().opens >= 24);
    CHECK(td::windows(t, 2, -2, 1.0, 0).empty());
    CHECK_THROWS_AS(td::windows(t, 0, 0, 0, 0), bl::DesignError);
    CHECK_THROWS_AS(td::windows(t, 0, 0, 1, -1), bl::DesignError);
}

TEST_CASE("a gate sized for the least day lets that day's water in") {
    td::Tide t = td::of(0, 0.8, 0.3, 0.1, 0.05);
    double area = td::gate_for(t, -0.2, -0.4, 20000);
    CHECK(td::intake(t, -0.2, -0.4, area).volume_least == Approx(20000).epsilon(1e-9));
    CHECK_THROWS_AS(td::gate_for(t, -0.2, -0.4, 0), bl::DesignError);
}

TEST_CASE("tide tells the hours and water a gate lets in") {
    testing::Ran r = testing::run({"tide", "--m2", "0.8", "--s2", "0.3", "--sill", "-0.2", "--pond",
                                   "-0.3", "--gate", "2m2"});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("tide"));
    CHECK_THAT(r.out, ContainsSubstring("hours open"));
    testing::Ran need = testing::run({"tide", "--m2", "0.8", "--s2", "0.3", "--sill", "-0.2",
                                      "--pond", "-0.3", "--need", "20000", "--json"});
    CHECK(need.code == bl::cli::ok);
    CHECK_THAT(need.out, ContainsSubstring("\"gate_m2\": "));
    testing::Ran short_of = testing::run({"tide", "--m2", "0.8", "--sill", "-0.2", "--pond", "-0.3",
                                          "--gate", "0.1m2", "--need", "1000000"});
    CHECK(short_of.code == bl::cli::findings);
    CHECK_THAT(short_of.out, ContainsSubstring("short"));
    CHECK(testing::run({"tide", "--sill", "0"}).code == bl::cli::usage);
    testing::Ran spells = testing::run(
        {"tide", "--m2", "1", "--sill", "0", "--pond", "-2", "--gate", "1m2", "--day", "1"});
    CHECK_THAT(spells.out, ContainsSubstring("on day 1    open 00:00 to 03:06, 09:19 to 15:32, "));
    CHECK_THAT(spells.out, ContainsSubstring(" to 24:00\n"));
    testing::Ran shut = testing::run({"tide", "--m2", "1", "--sill", "2", "--pond", "-2", "--gate",
                                      "1m2", "--day", "3", "--json"});
    CHECK_THAT(shut.out, ContainsSubstring("\"open\": []"));
}
