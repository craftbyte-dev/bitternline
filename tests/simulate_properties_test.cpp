// The day by day run must keep every ion it takes in, whatever the works: trains of ponds made at
// random are each run for a year, and what came in is checked against what is in the ponds, on
// their floors and let out.
#include <cmath>
#include <random>
#include <string>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "bitternline/simulate.hpp"
#include "bitternline/works.hpp"

using Catch::Matchers::WithinRel;
namespace sm = bl::simulate;

namespace {

bl::climate::Climate mild() {
    bl::climate::Climate c;
    c.latitude = 35;
    for (int m = 1; m <= 12; ++m) {
        double warm = std::cos((m - 7) * 3.14159265358979323846 / 6);
        c.months[static_cast<std::size_t>(m - 1)] =
            bl::climate::Month{18 + 8 * warm,           0.66,        4, 8 + 3 * warm, std::nan(""),
                               (35 - 30 * warm) / 1000, std::nan("")};
    }
    return c;
}

// a train of two to four concentrators and a crystallizer, at random areas and strengths
std::string random_works(std::mt19937& g) {
    std::uniform_int_distribution<int> stages(2, 4);
    std::uniform_real_distribution<double> ha(2, 40);
    std::uniform_real_distribution<double> deep(0.3, 0.8);
    std::uniform_real_distribution<double> leak(0, 1.5);
    int n = stages(g);
    std::string text = "[works]\nintake = 3.5\n";
    double from = 3.5;
    for (int i = 0; i < n; ++i) {
        double to =
            from + (24.8 - from) / (n - i) * std::uniform_real_distribution<double>(0.6, 1)(g);
        if (i + 1 == n) {
            to = 24.8;
        }
        text += "[pond P" + std::to_string(i) +
                "]\nstage = concentrator\narea = " + std::to_string(ha(g)) +
                "\ndepth = " + std::to_string(deep(g)) + "\nin = " + std::to_string(from) +
                "\nout = " + std::to_string(to) +
                "\nfeeds = " + (i + 1 == n ? std::string("K") : "P" + std::to_string(i + 1)) +
                "\nseepage = " + std::to_string(leak(g)) + "mm\n";
        from = to;
    }
    text += "[pond K]\nstage = crystallizer\narea = " + std::to_string(ha(g) / 8) +
            "\ndepth = 0.25\nin = 24.8\nout = 29\n";
    return text;
}

std::array<double, bl::ion_count> held(const std::vector<sm::Pond>& ponds) {
    std::array<double, bl::ion_count> out{};
    for (const sm::Pond& p : ponds) {
        for (std::size_t i = 0; i < bl::ion_count; ++i) {
            out[i] += p.brine.moles(static_cast<bl::Ion>(i));
        }
        for (std::size_t k = 0; k < bl::mineral_count; ++k) {
            auto r = bl::recipe(static_cast<bl::Mineral>(k));
            for (std::size_t i = 0; i < bl::ion_count; ++i) {
                out[i] += p.floor[k] * r[i];
            }
        }
    }
    return out;
}

}  // namespace

TEST_CASE("any train of ponds keeps every ion it takes in") {
    std::mt19937 g(4489);
    bl::climate::Climate c = mild();
    for (int k = 0; k < 6; ++k) {
        std::string text = random_works(g);
        INFO(text);
        bl::works::Works w = bl::works::parse(text);
        sm::Options o;
        o.years = 1;
        o.warm = k % 2 == 0;
        sm::Result r = sm::run(w, c, o);
        auto before = held(r.start);
        auto after = held(r.ponds);
        for (std::size_t i = 0; i < bl::ion_count; ++i) {
            if (static_cast<bl::Ion>(i) == bl::Ion::HCO3) {
                continue;
            }
            CHECK_THAT(after[i], WithinRel(before[i] + r.taken_in[i] - r.let_out[i], 1e-8));
        }
        for (const sm::Month& m : r.months) {
            for (double d : m.depth) {
                CHECK(d >= 0);
            }
            CHECK(m.intake >= 0);
        }
    }
}
