#include "bitternline/harvest.hpp"

#include <cmath>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bitternline/error.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;
namespace hv = bl::harvest;

TEST_CASE("a season's crust on a crystallizer") {
    // 2000 t on 16 ha with 30 per cent brine between the crystals
    double t = hv::crust(2e6, 160000, 0.3);
    CHECK_THAT(t, WithinRel(2e6 / (2165 * 0.7 * 160000), 1e-12));
    CHECK_THAT(t, WithinAbs(0.00825, 0.0001));
    // a solid crust is thinner
    CHECK(hv::crust(2e6, 160000, 0) < t);
    CHECK_THROWS_AS(hv::crust(1, 0), bl::DesignError);
    CHECK_THROWS_AS(hv::crust(1, 1, 1), bl::DesignError);
}

TEST_CASE("from what is laid down to what is stacked") {
    hv::Harvest h = hv::season(3.1e7, 160000);
    CHECK(h.into_floor == 0);
    CHECK_THAT(h.lifted, WithinRel(3.1e7, 1e-12));
    CHECK_THAT(h.lost, WithinRel(0.12 * 3.1e7, 1e-12));
    CHECK_THAT(h.washed_away, WithinRel(0.06 * 0.88 * 3.1e7, 1e-12));
    CHECK_THAT(h.dry, WithinRel(0.88 * 0.94 * 3.1e7, 1e-12));
    CHECK_THAT(h.wet, WithinRel(h.dry / 0.97, 1e-12));
    CHECK_THAT(h.lifted, WithinRel(h.lost + h.washed_away + h.dry, 1e-12));
    // some 13 cm of crust in a season
    CHECK_THAT(h.crust, WithinAbs(0.128, 0.001));
}

TEST_CASE("the first season lays the floor first") {
    hv::Options first;
    first.first = true;
    hv::Harvest h = hv::season(3.1e7, 160000, first);
    double floor = 0.08 * 160000 * 2165 * 0.7;
    CHECK_THAT(h.into_floor, WithinRel(floor, 1e-12));
    CHECK_THAT(h.lifted, WithinRel(3.1e7 - floor, 1e-12));
    // a thin season goes all into the floor
    hv::Harvest thin = hv::season(1e6, 160000, first);
    CHECK_THAT(thin.into_floor, WithinRel(1e6, 1e-12));
    CHECK(thin.dry == 0);
}

TEST_CASE("what a harvest cannot be") {
    CHECK_THROWS_WITH(hv::season(0, 1), ContainsSubstring("more than no salt"));
    hv::Options bad;
    bad.loss = 1;
    CHECK_THROWS_WITH(hv::season(1, 1, bad), ContainsSubstring("harvest loss is a share"));
    bad = {};
    bad.floor = 0.6;
    CHECK_THROWS_WITH(hv::season(1, 1, bad), ContainsSubstring("salt floor"));
}

TEST_CASE("a stockpile as a long ridge with cone ends") {
    hv::Stockpile s = hv::stack(2.5e7, 1250, 37, 20);
    CHECK_THAT(s.volume, WithinRel(20000, 1e-12));
    CHECK_THAT(s.height, WithinRel(10 * std::tan(37 * 3.14159265358979323846 / 180), 1e-12));
    // the ridge and the cone it ends in hold the volume between them
    double t = std::tan(37 * 3.14159265358979323846 / 180);
    double cone = 3.14159265358979323846 * 100 * s.height / 3;
    CHECK_THAT(s.length * 400 * t / 4 + cone, WithinRel(s.volume, 1e-12));
    // a small heap is a cone lower than the base allows
    // a full cone on a 20 m base holds 789 m3, so 400 m3 stands as a lower cone
    hv::Stockpile small = hv::stack(5e5, 1250, 37, 20);
    CHECK(small.length == 0);
    CHECK(small.height < s.height);
    CHECK_THAT(3.14159265358979323846 * std::pow(small.height / t, 2) * small.height / 3,
               WithinRel(small.volume, 1e-9));
    CHECK_THROWS_AS(hv::stack(1, 3000), bl::DesignError);
    CHECK_THROWS_AS(hv::stack(1, 1250, 60), bl::DesignError);
    CHECK_THROWS_AS(hv::stack(1, 1250, 37, 0.5), bl::DesignError);
}

TEST_CASE("a year's harvests as the crust builds") {
    // 1000 t a month on 2 ha builds about 3.3 cm a month, lifted at 8 cm
    std::vector<double> salt(12, 1e6);
    salt[11] = -2e6;
    auto cal = hv::calendar(salt, 20000, 0.08);
    REQUIRE(cal.size() == 12);
    CHECK(cal[0].lifted == 0);
    CHECK(cal[1].lifted == 0);
    CHECK(cal[2].lifted > 0);
    CHECK(cal[2].crust == 0);
    double per_metre = 2165 * 0.7 * 20000;
    CHECK_THAT(cal[0].crust, WithinRel(1e6 / per_metre, 1e-12));
    CHECK_THAT(cal[2].lifted, WithinRel(3e6, 1e-12));
    // rain takes the crust back, never below nothing
    CHECK(cal[11].crust == 0);
    CHECK_THROWS_AS(hv::calendar(salt, 20000, 0), bl::DesignError);
    CHECK_THROWS_AS(hv::calendar(salt, 0, 0.08), bl::DesignError);
}

TEST_CASE("the ground a stockpile takes and the salt the rain carries off it") {
    hv::Stockpile s = hv::stack(2.5e7, 1250, 37, 20);
    double ground = hv::footprint(s);
    CHECK_THAT(ground, WithinRel(s.length * 20 + 3.14159265358979323846 * 100, 1e-12));
    // half a metre of rain on it, a quarter of what it could dissolve
    double lost = hv::rain_loss(s, 0.5);
    CHECK_THAT(lost, WithinRel(0.5 * ground * 1000 * 0.36 * 0.25, 1e-12));
    // about one per cent of an uncovered pile in a year, as piles left open are seen to lose
    CHECK(lost / 2.5e7 > 0.005);
    CHECK(lost / 2.5e7 < 0.05);
    hv::Stockpile heap = hv::stack(5e5);
    CHECK(heap.length == 0);
    CHECK(hv::footprint(heap) > 0);
    CHECK(hv::rain_loss(s, 0) == 0);
    CHECK_THROWS_AS(hv::rain_loss(s, -1), bl::DesignError);
    CHECK_THROWS_AS(hv::rain_loss(s, 0.5, 20, 37, 2), bl::DesignError);
}

TEST_CASE("crystallizers lifted in turn") {
    auto turns = hv::rotation({3e6, 1.5e6, 3e6}, 1e6);
    REQUIRE(turns.size() == 3);
    CHECK(turns[0].from == 0);
    CHECK_THAT(turns[0].to, WithinAbs(3, 1e-12));
    CHECK_THAT(turns[1].from, WithinAbs(3, 1e-12));
    CHECK_THAT(turns[2].to, WithinAbs(7.5, 1e-12));
    CHECK(hv::rotation({}, 1).empty());
    CHECK_THROWS_AS(hv::rotation({1}, 0), bl::DesignError);
}

TEST_CASE("a calendar that starts in July") {
    std::vector<double> salt(12, 1e6);
    auto cal = hv::calendar(salt, 20000, 0.08, 0.3, 7);
    CHECK(cal.front().month == 7);
    CHECK(cal[6].month == 1);
    CHECK(cal.back().month == 6);
}
