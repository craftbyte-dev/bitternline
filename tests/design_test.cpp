#include "bitternline/design.hpp"

#include <cmath>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bitternline/error.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;
namespace ds = bl::design;
namespace cl = bl::climate;

namespace {

cl::Climate steady(double temperature, double humidity, double wind, double sunshine,
                   double rain_mm) {
    cl::Climate c;
    c.latitude = 30;
    for (cl::Month& m : c.months) {
        m = cl::Month{temperature,  humidity,       wind,        sunshine,
                      std::nan(""), rain_mm / 1000, std::nan("")};
    }
    return c;
}

}  // namespace

TEST_CASE("a brine pond dries less than a fresh one over the year") {
    cl::Climate c = steady(24, 0.65, 3.5, 9, 30);
    double fresh = ds::net_evaporation(c, 1);
    double salt = ds::net_evaporation(c, 0.75);
    CHECK(fresh > salt);
    CHECK(salt > 0);
    CHECK_THAT(fresh + c.annual_rain(), WithinRel(fresh + 0.36, 1e-12));
}

TEST_CASE("a works laid out for a year's salt") {
    cl::Climate c = steady(24, 0.65, 3.5, 9, 30);
    ds::Plan p = ds::plan(c, 1e7);
    REQUIRE(p.stages.size() == 5);
    CHECK(p.stages.front().from < 3.6);
    CHECK_THAT(p.stages.back().from, WithinAbs(25.7, 1e-9));
    CHECK(p.stages.back().crystallizer);
    CHECK_FALSE(p.stages.front().crystallizer);
    // the salt between 25.7 and 29 Be from a cubic metre, and the seawater to make 10000 t of it
    CHECK(p.salt_per_m3 > 14);
    CHECK(p.salt_per_m3 < 17);
    CHECK_THAT(p.seawater, WithinRel(1e7 / p.salt_per_m3, 1e-12));
    // the first stage takes off most of the water, so it is the largest
    for (std::size_t i = 1; i < p.stages.size(); ++i) {
        CHECK(p.stages[i].area < p.stages[0].area);
        CHECK(p.stages[i].activity < p.stages[i - 1].activity);
    }
    // crystallizers are a small part of a works, about a tenth
    double share = p.crystallizer_area() / p.total_area();
    CHECK(share > 0.04);
    CHECK(share < 0.15);
    CHECK(p.bittern > 0);
    CHECK(p.with_salt[static_cast<std::size_t>(bl::Mineral::halite)] == 0);
    CHECK(p.with_salt[static_cast<std::size_t>(bl::Mineral::gypsum)] > 0);
    // the water each stage takes off adds up to the water gone by 29 Be
    double water = 0;
    for (const ds::Stage& s : p.stages) {
        water += s.water;
        CHECK_THAT(s.area, WithinRel(s.water * p.seawater / s.evaporation, 1e-12));
    }
    CHECK(water > 0.9);
    CHECK(water < 1);
}

TEST_CASE("twice the salt wants twice the ponds, and a wet site more of them") {
    cl::Climate c = steady(24, 0.65, 3.5, 9, 30);
    ds::Plan one = ds::plan(c, 1e7);
    ds::Plan two = ds::plan(c, 2e7);
    CHECK_THAT(two.total_area(), WithinRel(2 * one.total_area(), 1e-9));
    ds::Plan wet = ds::plan(steady(24, 0.65, 3.5, 9, 80), 1e7);
    CHECK(wet.total_area() > one.total_area());
}

TEST_CASE("a crystallizer run further gives more salt from the same seawater") {
    cl::Climate c = steady(24, 0.65, 3.5, 9, 30);
    ds::Options far;
    far.crystallize_out = 30.5;
    CHECK(ds::plan(c, 1e7, far).salt_per_m3 > ds::plan(c, 1e7).salt_per_m3);
}

TEST_CASE("seepage calls for more seawater and more ponds, and dikes for more land") {
    cl::Climate c = steady(24, 0.65, 3.5, 9, 30);
    ds::Plan tight = ds::plan(c, 1e7);
    CHECK(tight.lost == 0);
    CHECK_THAT(tight.gross_area, WithinRel(tight.total_area(), 1e-12));
    ds::Options leaky;
    leaky.seepage = 0.001;
    leaky.dikes = 0.15;
    ds::Plan wet = ds::plan(c, 1e7, leaky);
    CHECK(wet.lost > 0);
    CHECK(wet.seawater > tight.seawater);
    CHECK(wet.total_area() > tight.total_area());
    CHECK_THAT(wet.gross_area, WithinRel(wet.total_area() / 0.85, 1e-12));
    // the seawater taken in is what the crop needs and what seeps away
    CHECK_THAT(wet.seawater,
               WithinRel(1e7 / wet.salt_per_m3 + wet.lost - wet.stages.back().lost / 2, 1e-9));
    // the first stage passes the most brine, the crystallizers just the crop's
    CHECK(wet.stages.front().through > wet.stages.back().through);
    CHECK_THAT(wet.stages.back().through, WithinRel(1e7 / wet.salt_per_m3, 1e-12));
    ds::Options sieve;
    sieve.seepage = 0.04;
    CHECK_THROWS_WITH(ds::plan(c, 1e7, sieve), ContainsSubstring("as fast as the sun"));
    sieve.seepage = 0.1;
    CHECK_THROWS_WITH(ds::plan(c, 1e7, sieve), ContainsSubstring("50 mm"));
    ds::Options crowded;
    crowded.dikes = 0.7;
    CHECK_THROWS_AS(ds::plan(c, 1e7, crowded), bl::DesignError);
}

TEST_CASE("concentrator stages that each take off an equal share of the water") {
    cl::Climate c = steady(24, 0.65, 3.5, 9, 30);
    std::vector<double> marks = ds::even_marks(4);
    REQUIRE(marks.size() == 3);
    CHECK(marks[0] < marks[1]);
    CHECK(marks[1] < marks[2]);
    // most of the water goes early, so the first marks come close together near the intake
    CHECK(marks[0] < 6);
    CHECK(marks[2] < 12);
    ds::Options o;
    o.marks = marks;
    ds::Plan p = ds::plan(c, 1e7, o);
    for (std::size_t i = 1; i + 1 < p.stages.size(); ++i) {
        CHECK_THAT(p.stages[i].water, WithinRel(p.stages[0].water, 0.02));
    }
    CHECK(ds::even_marks(1).empty());
    CHECK_THROWS_AS(ds::even_marks(0), bl::DesignError);
    CHECK_THROWS_AS(ds::even_marks(20), bl::DesignError);
}

TEST_CASE("what cannot be laid out") {
    cl::Climate c = steady(24, 0.65, 3.5, 9, 30);
    CHECK_THROWS_WITH(ds::plan(c, 0), ContainsSubstring("more than no salt"));
    ds::Options backwards;
    backwards.marks = {12, 7};
    CHECK_THROWS_WITH(ds::plan(c, 1e7, backwards), ContainsSubstring("7.0 comes after 12.0"));
    ds::Options early;
    early.marks = {};
    early.crystallize_in = 18;
    early.crystallize_out = 22;
    CHECK_THROWS_WITH(ds::plan(c, 1e7, early), ContainsSubstring("no salt comes out between 18.0"));
    CHECK_THROWS_WITH(ds::plan(steady(14, 0.85, 1, 3, 200), 1e7),
                      ContainsSubstring("outweighs what the sun takes"));
}
