#include "bitternline/evaporation.hpp"

#include <cmath>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bitternline/error.hpp"
#include "run.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;
namespace ev = bl::evaporation;
namespace cl = bl::climate;

namespace {

cl::Climate july_everywhere(double latitude, double temperature, double humidity, double wind,
                            double sunshine) {
    cl::Climate c;
    c.latitude = latitude;
    c.wind_height = 2;
    for (cl::Month& m : c.months) {
        m = cl::Month{temperature, humidity, wind, sunshine, std::nan(""), 0, std::nan("")};
    }
    return c;
}

}  // namespace

TEST_CASE("the sun's radiation and the day's length, as FAO 56 works them") {
    // FAO 56 example 8: 20 degrees south on 3 September, day 246, gives 32.2 MJ/m2
    CHECK_THAT(ev::extraterrestrial(-20, 246), WithinAbs(32.2, 0.1));
    // example 9: 13 degrees 44 minutes north on 15 May, day 135, 12.7 hours
    CHECK_THAT(ev::daylength(13.73, 135), WithinAbs(12.7, 0.1));
    CHECK_THAT(ev::daylength(0, 80), WithinAbs(12, 0.05));
    // the polar night has no sun at all
    CHECK_THAT(ev::extraterrestrial(70, 355), WithinAbs(0, 1e-9));
    CHECK(ev::mid_month_day(1) == 15);
    CHECK(ev::mid_month_day(7) == 196);
}

TEST_CASE("wind and pressure") {
    // FAO 56 example 14: 3.2 m/s at 10 m is 2.4 m/s at 2 m
    CHECK_THAT(ev::wind_at_two_metres(3.2, 10), WithinAbs(2.4, 0.01));
    CHECK_THAT(ev::wind_at_two_metres(3.2, 2), WithinAbs(3.2, 0.01));
    CHECK_THAT(ev::air_pressure(0), WithinAbs(101.3, 1e-9));
    CHECK_THAT(ev::air_pressure(1800), WithinAbs(81.8, 0.1));
    CHECK_THROWS_AS(ev::wind_at_two_metres(3, 0.2), bl::DesignError);
}

TEST_CASE("a hot dry windy month evaporates more than a mild damp one") {
    cl::Climate hot = july_everywhere(37.5, 28, 0.55, 4, 11.5);
    cl::Climate mild = july_everywhere(37.5, 16, 0.80, 2, 6);
    ev::Day h = ev::penman(hot, 7);
    ev::Day m = ev::penman(mild, 7);
    CHECK(h.total > m.total);
    CHECK_THAT(h.total, WithinRel(h.radiative + h.aerodynamic, 1e-12));
    // a summer's day on a Mediterranean pond, some eight to ten millimetres
    CHECK(h.total > 0.008);
    CHECK(h.total < 0.011);
    CHECK(h.net < h.solar);
}

TEST_CASE("brine evaporates slower than fresh water, and a reflecting floor slower still") {
    cl::Climate c = july_everywhere(37.5, 26, 0.65, 3.5, 11);
    double fresh = ev::penman(c, 7).total;
    double sea = ev::penman(c, 7, 0.98).total;
    double saturated = ev::penman(c, 7, 0.75).total;
    CHECK(sea < fresh);
    CHECK(sea > 0.97 * fresh);
    CHECK(saturated < sea);
    // Penman's form keeps the sun's share, so salt brine still dries at well over half the rate
    CHECK(saturated > 0.55 * fresh);
    CHECK(ev::penman(c, 7, 1, 0.2).total < fresh);
}

TEST_CASE("measured radiation stands in for sunshine") {
    cl::Climate c = july_everywhere(30, 26, 0.6, 3, std::nan(""));
    for (cl::Month& m : c.months) {
        m.radiation = 25;
    }
    CHECK_THAT(ev::penman(c, 6).solar, WithinAbs(25, 1e-12));
}

TEST_CASE("what penman refuses") {
    cl::Climate c = july_everywhere(30, 26, 0.6, 3, 10);
    CHECK_THROWS_WITH(ev::penman(c, 7, 0), ContainsSubstring("water activity"));
    CHECK_THROWS_WITH(ev::penman(c, 7, 1, 1), ContainsSubstring("albedo"));
}

TEST_CASE("a pan coefficient fitted to the site's readings") {
    cl::Climate c = cl::load(testing::example("south-lagoon.csv"));
    ev::PanFit f = ev::fit_pan(c);
    double penman = 0;
    double pan = 0;
    for (std::size_t i = 0; i < 12; ++i) {
        penman += f.penman[i];
        pan += f.pan[i];
    }
    CHECK_THAT(f.coefficient, WithinRel(penman / pan, 1e-12));
    // the example's pan was laid out near the usual 0.7 to 0.8
    CHECK(f.coefficient > 0.65);
    CHECK(f.coefficient < 0.85);
    CHECK(f.scatter > 0);
    CHECK(f.scatter < 0.03);
    CHECK_THROWS_WITH(ev::fit_pan(cl::load(testing::example("monsoon-flats.csv"))),
                      ContainsSubstring("no pan readings"));
}
