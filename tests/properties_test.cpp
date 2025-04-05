// Properties the chemistry must keep for any brine, checked over brines made at random.
#include <random>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "bitternline/brine.hpp"
#include "bitternline/minerals.hpp"
#include "bitternline/mixing.hpp"
#include "bitternline/path.hpp"
#include "bitternline/seawater.hpp"

using bl::Brine;
using bl::Ion;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;

namespace {

// moles of each ion in a brine and on a floor together
std::array<double, bl::ion_count> held(const Brine& b, const bl::Deposit& floor) {
    std::array<double, bl::ion_count> out{};
    for (std::size_t i = 0; i < bl::ion_count; ++i) {
        out[i] = b.moles(static_cast<Ion>(i));
    }
    for (std::size_t k = 0; k < bl::mineral_count; ++k) {
        auto r = bl::recipe(static_cast<bl::Mineral>(k));
        for (std::size_t i = 0; i < bl::ion_count; ++i) {
            out[i] += floor[k] * r[i];
        }
    }
    return out;
}

// seawater taken to a random strength and temperature, crystals not yet out of it
Brine random_brine(std::mt19937& g, double& celsius) {
    std::uniform_real_distribution<double> times(0.3, 120);
    std::uniform_real_distribution<double> warm(5, 45);
    celsius = warm(g);
    Brine b = Brine::seawater(35.16504, 1);
    double cf = times(g);
    if (cf < 1) {
        b.dilute(b.water() * (1 / cf - 1));
    } else {
        b.evaporate(b.water() * (1 - 1 / cf));
    }
    return b;
}

}  // namespace

TEST_CASE("precipitating keeps every ion and leaves nothing oversaturated") {
    std::mt19937 g(4481);
    for (int i = 0; i < 60; ++i) {
        double t = 25;
        Brine b = random_brine(g, t);
        INFO("case " << i << " at " << t << " C, " << b.concentration() << " times seawater");
        auto before = held(b, {});
        bl::Deposit laid = bl::precipitate(b, t);
        auto after = held(b, laid);
        for (std::size_t k = 0; k < bl::ion_count; ++k) {
            // calcite's second bicarbonate leaves as carbon dioxide
            if (static_cast<Ion>(k) == Ion::HCO3) {
                continue;
            }
            CHECK_THAT(after[k], WithinRel(before[k], 1e-9));
        }
        for (std::size_t k = 0; k < bl::mineral_count; ++k) {
            CHECK(bl::saturation(b, static_cast<bl::Mineral>(k), t) < 1 + 1e-6);
            CHECK(laid[k] >= 0);
        }
    }
}

TEST_CASE("settling a settled brine changes nothing") {
    std::mt19937 g(4482);
    for (int i = 0; i < 40; ++i) {
        double t = 25;
        Brine b = random_brine(g, t);
        bl::Deposit floor{};
        bl::settle(b, floor, t);
        Brine again = b;
        bl::Deposit floor_again = floor;
        bl::settle(again, floor_again, t);
        INFO("case " << i);
        CHECK_THAT(again.water(), WithinRel(b.water(), 1e-9));
        for (std::size_t k = 0; k < bl::mineral_count; ++k) {
            CHECK_THAT(floor_again[k], WithinAbs(floor[k], 1e-9 * (1 + floor[k])));
        }
    }
}

TEST_CASE("brines poured together in either order make the same mixture") {
    std::mt19937 g(4483);
    std::uniform_real_distribution<double> be(4, 33);
    std::uniform_real_distribution<double> m3(1, 500);
    for (int i = 0; i < 20; ++i) {
        bl::mixing::Parcel a{bl::brine::from_baume(be(g)), m3(g)};
        bl::mixing::Parcel b{bl::brine::from_baume(be(g)), m3(g)};
        auto one = bl::mixing::mix({a, b});
        auto two = bl::mixing::mix({b, a});
        INFO("case " << i);
        CHECK_THAT(one.baume, WithinAbs(two.baume, 1e-9));
        CHECK_THAT(one.volume, WithinRel(two.volume, 1e-9));
    }
}

TEST_CASE("strength only rises along the evaporation path") {
    std::mt19937 g(4484);
    std::uniform_real_distribution<double> step(0.3, 3);
    std::vector<double> marks;
    for (double be = 4; be < 34; be += step(g)) {
        marks.push_back(be);
    }
    auto stages = bl::path::evaporate(marks);
    for (std::size_t i = 1; i < stages.size(); ++i) {
        INFO(stages[i].baume);
        CHECK(stages[i].baume > stages[i - 1].baume - 1e-9);
        CHECK(stages[i].volume < stages[i - 1].volume);
        CHECK(stages[i].evaporated > stages[i - 1].evaporated);
    }
}
