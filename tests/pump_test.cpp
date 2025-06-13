#include "bitternline/pump.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bitternline/error.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;
namespace pm = bl::pump;

TEST_CASE("the friction factor, laminar and turbulent") {
    CHECK_THAT(pm::friction_factor(1000, 0), WithinRel(0.064, 1e-12));
    // Moody's chart: a smooth pipe at a Reynolds number of 100000 is about 0.018
    CHECK_THAT(pm::friction_factor(1e5, 0), WithinAbs(0.018, 0.0005));
    // a rough one in full turbulence follows its roughness alone, 0.038 at 0.01
    CHECK_THAT(pm::friction_factor(1e8, 0.01), WithinAbs(0.038, 0.001));
    CHECK_THROWS_AS(pm::friction_factor(0, 0), bl::DesignError);
}

TEST_CASE("seawater lifted into the intake pond") {
    pm::Duty d{0.25, 2.5, 300, 0.4};
    pm::Result r = pm::work(d);
    CHECK_THAT(r.velocity, WithinRel(0.25 / (3.14159265358979323846 * 0.04), 1e-12));
    CHECK(r.reynolds > 1e5);
    // two metres a second along 300 m of a 400 mm pipe loses about two metres of head
    CHECK(r.wall_loss > 1.5);
    CHECK(r.wall_loss < 3);
    CHECK_THAT(r.head, WithinRel(2.5 + r.wall_loss + r.fitting_loss, 1e-12));
    CHECK_THAT(r.drawn, WithinRel(r.hydraulic / 0.7, 1e-12));
    // a quarter of a cubic metre a second against some five and a half metres takes some twenty
    // kilowatts at the motor
    CHECK(r.drawn > 15000);
    CHECK(r.drawn < 25000);
}

TEST_CASE("brine is heavier and thicker than seawater through the same pipe") {
    pm::Duty sea{0.05, 1, 200, 0.2};
    pm::Duty strong = sea;
    strong.salinity = 270;
    CHECK(pm::work(strong).reynolds < pm::work(sea).reynolds);
    CHECK(pm::work(strong).hydraulic > pm::work(sea).hydraulic);
}

TEST_CASE("the energy to pump a year's seawater") {
    pm::Duty d{0.25, 2.5, 300, 0.4};
    double joules = pm::energy(d, 3.3e6);
    CHECK_THAT(joules, WithinRel(pm::work(d).drawn * 3.3e6 / 0.25, 1e-12));
}

TEST_CASE("duties a pump cannot have") {
    CHECK_THROWS_WITH(pm::work({0, 1, 100, 0.2}), ContainsSubstring("more than nothing"));
    CHECK_THROWS_WITH(pm::work({0.1, -1, 100, 0.2}), ContainsSubstring("never lowers"));
    pm::Duty d{0.1, 1, 100, 0.2};
    d.efficiency = 1.2;
    CHECK_THROWS_WITH(pm::work(d), ContainsSubstring("efficiency"));
    d = {0.1, 1, 100, 0.2};
    d.roughness = -1;
    CHECK_THROWS_AS(pm::work(d), bl::DesignError);
}

TEST_CASE("where a pump's curve meets its pipe's") {
    pm::Curve c{9, 0.25, 6};
    CHECK_THAT(c.head(0), WithinAbs(9, 1e-12));
    CHECK_THAT(c.head(0.25), WithinAbs(6, 1e-12));
    pm::Duty pipe{0, 2.5, 300, 0.4};
    double q = 0;
    pm::Result r = pm::operating_point(pipe, c, q);
    // the pump gives what the pipe asks at that flow
    CHECK_THAT(r.head, WithinAbs(c.head(q), 1e-6));
    CHECK(q > 0.2);
    CHECK(q < 0.35);
    // a longer pipe passes less
    pm::Duty longer = pipe;
    longer.length = 900;
    double q2 = 0;
    pm::operating_point(longer, c, q2);
    CHECK(q2 < q);
    CHECK_THROWS_WITH(pm::operating_point(pipe, {2, 0.25, 1}, q),
                      ContainsSubstring("moves nothing"));
    CHECK_THROWS_AS(pm::operating_point(pipe, {5, 0.25, 6}, q), bl::DesignError);
}
