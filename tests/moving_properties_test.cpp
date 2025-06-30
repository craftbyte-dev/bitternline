// Properties the tide, haulage, belt and ship figures must keep for any inputs, checked over
// inputs made at random.
#include <random>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "bitternline/conveyor.hpp"
#include "bitternline/haul.hpp"
#include "bitternline/ship.hpp"
#include "bitternline/tide.hpp"

using Catch::Matchers::WithinRel;

namespace {

double draw(std::mt19937& g, double lo, double hi) {
    return std::uniform_real_distribution<double>(lo, hi)(g);
}

}  // namespace

TEST_CASE("a higher sill is open fewer hours and lets in less") {
    std::mt19937 g(4491);
    for (int i = 0; i < 25; ++i) {
        bl::tide::Tide t =
            bl::tide::of(draw(g, -0.5, 0.5), draw(g, 0.2, 1.5), draw(g, 0, 0.5), draw(g, 0, 0.2));
        double sill = draw(g, -1.0, 0.5);
        double pond = sill - draw(g, 0, 0.5);
        double area = draw(g, 0.1, 3);
        auto low = bl::tide::intake(t, sill, pond, area, 3);
        auto high = bl::tide::intake(t, sill + 0.2, pond, area, 3);
        CHECK(high.hours_mean <= low.hours_mean + 1e-9);
        CHECK(high.volume_mean <= low.volume_mean + 1e-9);
        CHECK(low.hours_least <= low.hours_mean + 1e-9);
        CHECK(low.hours_mean <= low.hours_most + 1e-9);
        CHECK(low.hours_most <= 24 + 1e-9);
        CHECK(low.highest <= t.mean + t.reach() + 1e-9);
        CHECK(low.lowest >= t.mean - t.reach() - 1e-9);
        // the flow is a gate's, and goes as its opening
        CHECK_THAT(bl::tide::intake(t, sill, pond, 2 * area, 3).volume_mean,
                   WithinRel(2 * low.volume_mean, 1e-9));
    }
}

TEST_CASE("a longer haul never needs fewer trucks or less diesel") {
    std::mt19937 g(4492);
    for (int i = 0; i < 50; ++i) {
        double mass = draw(g, 1e6, 2e8);
        double near = draw(g, 1000, 40000);
        bl::haul::Fleet f;
        f.payload = draw(g, 8000, 40000);
        f.days = draw(g, 60, 300);
        f.hours = draw(g, 8, 20);
        auto a = bl::haul::of(mass, near, f);
        auto b = bl::haul::of(mass, near * 1.5, f);
        CHECK(b.trucks >= a.trucks);
        CHECK(b.litres > a.litres);
        CHECK(a.trucks * a.trips_a_day * f.days >= a.loads);
        CHECK(a.used > 0);
        CHECK(a.used <= 1 + 1e-12);
        CHECK(a.loads * f.payload >= mass - 1e-6);
    }
}

TEST_CASE("a wider or faster belt carries more, and a steeper one less") {
    std::mt19937 g(4493);
    for (int i = 0; i < 50; ++i) {
        bl::conveyor::Belt b{draw(g, 0.4, 1.6), draw(g, 1, 5), draw(g, 50, 1000)};
        b.lift = b.length * draw(g, 0, 0.2);
        auto c = bl::conveyor::of(b);
        bl::conveyor::Belt wider = b;
        wider.width += 0.2;
        bl::conveyor::Belt faster = b;
        faster.speed *= 1.25;
        bl::conveyor::Belt flat = b;
        flat.lift = 0;
        CHECK(bl::conveyor::of(wider).rate > c.rate);
        CHECK_THAT(bl::conveyor::of(faster).rate, WithinRel(1.25 * c.rate, 1e-9));
        CHECK(bl::conveyor::of(flat).rate >= c.rate);
        CHECK(bl::conveyor::of(flat).power <= c.power);
        auto w = bl::conveyor::width_for(c.rate, b);
        if (w) {
            b.width = *w;
            CHECK(bl::conveyor::of(b).rate >= c.rate);
        }
    }
}

TEST_CASE("larger ships mean fewer of them and longer at the berth") {
    std::mt19937 g(4494);
    for (int i = 0; i < 50; ++i) {
        double mass = draw(g, 1e7, 3e8);
        bl::ship::Berth small{draw(g, 2e6, 1e7), draw(g, 100, 600)};
        bl::ship::Berth large = small;
        large.cargo *= 2;
        auto a = bl::ship::of(mass, small);
        auto b = bl::ship::of(mass, large);
        CHECK(b.ships <= a.ships);
        CHECK(b.berth_days > a.berth_days);
        // the warping is counted once a ship, so fewer ships take the berth no longer
        CHECK(b.occupancy <= a.occupancy + 1e-12);
        CHECK(a.ready <= small.cargo);
        CHECK(a.ships * small.cargo >= mass - 1e-6);
    }
}
