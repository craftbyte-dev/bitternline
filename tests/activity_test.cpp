#include "bitternline/activity.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bitternline/error.hpp"
#include "bitternline/path.hpp"

using bl::Brine;
using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;
namespace ac = bl::activity;

TEST_CASE("seawater holds its water a little harder than fresh water") {
    Brine sea = Brine::seawater();
    CHECK_THAT(ac::total_molality(sea), WithinAbs(1.15, 0.02));
    CHECK_THAT(ac::osmotic_coefficient(sea), WithinAbs(0.91, 0.02));
    CHECK_THAT(ac::water_activity(sea), WithinAbs(0.981, 0.002));
}

TEST_CASE("water activity falls along the path into the bittern") {
    auto s = bl::path::evaporate({16, 25.7, 30, 34});
    double last = 1;
    for (const auto& stage : s) {
        double aw = ac::water_activity(stage.brine);
        INFO(stage.baume);
        CHECK(aw < last);
        last = aw;
    }
    // saturated with salt, about three quarters
    CHECK_THAT(ac::water_activity(s[2].brine), WithinAbs(0.74, 0.03));
    // a bittern far on holds its water much harder
    CHECK(ac::water_activity(s[4].brine) < 0.65);
}

TEST_CASE("a pure salt solution follows sodium chloride's osmotic coefficient") {
    std::array<double, bl::ion_count> m{};
    m[static_cast<std::size_t>(bl::Ion::Na)] = 1;
    m[static_cast<std::size_t>(bl::Ion::Cl)] = 1;
    CHECK_THAT(ac::osmotic_coefficient(Brine(1, m)), WithinAbs(0.936, 0.01));
    m[static_cast<std::size_t>(bl::Ion::Na)] = 6;
    m[static_cast<std::size_t>(bl::Ion::Cl)] = 6;
    CHECK_THAT(ac::osmotic_coefficient(Brine(1, m)), WithinAbs(1.27, 0.01));
    CHECK_THAT(ac::water_activity(Brine(1, m)), WithinAbs(0.76, 0.01));
}

TEST_CASE("vapour pressures over water and brine") {
    CHECK_THAT(ac::saturation_pressure(20), WithinAbs(2.338, 0.005));
    CHECK_THAT(ac::saturation_pressure(30), WithinAbs(4.243, 0.005));
    Brine sea = Brine::seawater();
    CHECK_THAT(ac::vapour_pressure(sea, 30),
               WithinRel(ac::water_activity(sea) * ac::saturation_pressure(30), 1e-12));
    CHECK_THROWS_WITH(ac::saturation_pressure(120), ContainsSubstring("between -40 and 100 C"));
}

TEST_CASE("a strong brine stops drying when the air is as damp as its water activity") {
    Brine sea = Brine::seawater();
    CHECK_THAT(ac::evaporation_ratio(sea, 0), WithinAbs(ac::water_activity(sea), 1e-12));
    auto s = bl::path::evaporate({30});
    const Brine& bittern = s[1].brine;
    double aw = ac::water_activity(bittern);
    CHECK_THAT(ac::evaporation_ratio(bittern, aw), WithinAbs(0, 1e-12));
    // in damper air it takes water back
    CHECK(ac::evaporation_ratio(bittern, aw + 0.05) < 0);
    // the same air dries seawater nearly as fast as fresh water
    CHECK(ac::evaporation_ratio(sea, 0.6) > 0.95);
    CHECK_THROWS_AS(ac::evaporation_ratio(sea, 1), bl::DesignError);
    CHECK_THROWS_AS(ac::evaporation_ratio(sea, -0.1), bl::DesignError);
}
