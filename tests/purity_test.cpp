#include "bitternline/purity.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bitternline/error.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;
namespace pu = bl::purity;

TEST_CASE("salt from a crystallizer worked from 25.7 to 29 Be") {
    pu::Salt s = pu::of_crust(25.7, 29);
    // solar salt as lifted, unwashed, is some 96 to 99 per cent sodium chloride
    CHECK(s.sodium_chloride > 0.96);
    CHECK(s.sodium_chloride < 0.995);
    CHECK(s.magnesium > 0);
    CHECK(s.calcium > 0);
    CHECK(s.sulphate > s.calcium);
    CHECK_THAT(s.insoluble, WithinAbs(0.002, 1e-12));
    double sum =
        s.sodium_chloride + s.calcium + s.magnesium + s.sulphate + s.potassium + s.insoluble;
    CHECK(sum < 1);
    CHECK(sum > 0.99);
    CHECK(s.held_brine > 0.01);
}

TEST_CASE("running a crystallizer further fouls its salt with magnesium") {
    pu::Salt short_run = pu::of_crust(25.7, 28);
    pu::Salt long_run = pu::of_crust(25.7, 31);
    CHECK(long_run.magnesium > short_run.magnesium);
    CHECK(long_run.sodium_chloride < short_run.sodium_chloride);
}

TEST_CASE("a crust that drains well gives cleaner salt") {
    pu::Options dry;
    dry.retained = 0.1;
    pu::Options wet;
    wet.retained = 0.6;
    CHECK(pu::of_crust(25.7, 29, dry).sodium_chloride >
          pu::of_crust(25.7, 29, wet).sodium_chloride);
    CHECK(pu::of_crust(25.7, 29, dry).held_brine < pu::of_crust(25.7, 29, wet).held_brine);
}

TEST_CASE("what a crust cannot be") {
    pu::Options bad;
    bad.porosity = 1;
    CHECK_THROWS_WITH(pu::of_crust(25.7, 29, bad), ContainsSubstring("porosity"));
    bad = {};
    bad.insoluble = -0.1;
    CHECK_THROWS_WITH(pu::of_crust(25.7, 29, bad), ContainsSubstring("insoluble"));
    CHECK_THROWS_AS(pu::of_crust(29, 25.7), bl::DesignError);
}
