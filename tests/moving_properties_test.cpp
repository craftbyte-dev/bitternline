// Properties the tide, haulage, belt and ship figures must keep for any inputs, checked over
// inputs made at random.
#include <cmath>
#include <limits>
#include <random>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "bitternline/climate.hpp"
#include "bitternline/conveyor.hpp"
#include "bitternline/error.hpp"
#include "bitternline/haul.hpp"
#include "bitternline/ship.hpp"
#include "bitternline/tide.hpp"
#include "bitternline/winter.hpp"
#include "run.hpp"

using Catch::Matchers::WithinRel;

namespace {

double draw(std::mt19937& g, double lo, double hi) {
    return std::uniform_real_distribution<double>(lo, hi)(g);
}

// a value from the awkward ones a caller might pass, or one in a sane range
double odd(std::mt19937& g, double lo, double hi) {
    const double awkward[] = {0,
                              -1,
                              1e-12,
                              1e12,
                              std::numeric_limits<double>::quiet_NaN(),
                              std::numeric_limits<double>::infinity(),
                              -std::numeric_limits<double>::infinity()};
    if (std::uniform_int_distribution<int>(0, 3)(g) == 0) {
        return awkward[std::uniform_int_distribution<std::size_t>(0, 6)(g)];
    }
    return draw(g, lo, hi);
}

// runs a sum and reports anything but finite figures or a DesignError
template <typename F>
bool figures_or_refuses(F&& sum) {
    try {
        return std::isfinite(sum());
    } catch (const bl::DesignError&) {
        return true;
    } catch (const std::exception& e) {
        UNSCOPED_INFO("threw " << e.what());
        return false;
    }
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

TEST_CASE("odd inputs give finite figures or a DesignError") {
    std::mt19937 g(4495);
    bl::climate::Climate c = bl::climate::load(testing::example("south-lagoon.csv"));
    for (int i = 0; i < 200; ++i) {
        CHECK(figures_or_refuses([&] {
            bl::tide::Tide t = bl::tide::of(odd(g, -1, 1), odd(g, 0, 2), odd(g, 0, 1));
            auto in =
                bl::tide::intake(t, odd(g, -1, 1), odd(g, -1, 1), odd(g, 0.1, 3), odd(g, 1, 4));
            return in.volume_mean + in.hours_mean;
        }));
        CHECK(figures_or_refuses([&] {
            bl::haul::Fleet f;
            f.payload = odd(g, 5000, 40000);
            f.hours = odd(g, 4, 20);
            auto h = bl::haul::of(odd(g, 1e5, 1e8), odd(g, 100, 50000), f);
            return h.litres + h.used;
        }));
        CHECK(figures_or_refuses([&] {
            bl::conveyor::Belt b{odd(g, 0.3, 2), odd(g, 0.5, 6), odd(g, 10, 2000)};
            b.lift = odd(g, -50, 50);
            auto k = bl::conveyor::of(b);
            return k.rate + k.power;
        }));
        CHECK(figures_or_refuses([&] {
            bl::ship::Berth b{odd(g, 1e6, 5e7), odd(g, 50, 1000)};
            b.running = odd(g, 0.2, 1);
            b.terms = odd(g, 0, 2e7);
            b.demurrage = odd(g, 0, 20000);
            auto y = bl::ship::of(odd(g, 1e6, 1e9), b);
            return y.occupancy + y.demurrage;
        }));
        if (i % 10 == 0) {
            CHECK(figures_or_refuses([&] {
                int from = std::uniform_int_distribution<int>(-1, 13)(g);
                int to = std::uniform_int_distribution<int>(-1, 13)(g);
                return bl::winter::over(c, odd(g, 1, 30), odd(g, 0.05, 5), from, to).baume_to;
            }));
        }
    }
}
