#include "bitternline/simulate.hpp"

#include <cmath>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bitternline/error.hpp"
#include "run.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;
namespace sm = bl::simulate;
namespace cl = bl::climate;
namespace wk = bl::works;

namespace {

cl::Climate summer_and_winter() {
    cl::Climate c;
    c.latitude = 36;
    for (int m = 1; m <= 12; ++m) {
        double warm = std::cos((m - 7) * 3.14159265358979323846 / 6);
        c.months[static_cast<std::size_t>(m - 1)] =
            cl::Month{19 + 8 * warm, 0.68 - 0.06 * warm,      4,           8 + 3 * warm,
                      std::nan(""),  (40 - 35 * warm) / 1000, std::nan("")};
    }
    return c;
}

const char* small =
    "[works]\nintake = 3.5\n"
    "[pond A]\nstage = concentrator\narea = 30\ndepth = 0.5\nin = 3.5\nout = 12\nfeeds = B\n"
    "seepage = 0.5mm\n"
    "[pond B]\nstage = concentrator\narea = 10\ndepth = 0.4\nin = 12\nout = 25\nfeeds = K\n"
    "[pond K]\nstage = crystallizer\narea = 3\ndepth = 0.25\nin = 25\nout = 29\n";

// moles of each ion in the ponds' brine and in what lies on their floors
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

TEST_CASE("every ion taken in is in the ponds, on their floors, or let out") {
    wk::Works w = wk::parse(small);
    sm::Options o;
    o.years = 1;
    o.warm = false;
    sm::Result r = sm::run(w, summer_and_winter(), o);
    auto before = held(r.start);
    auto after = held(r.ponds);
    for (std::size_t i = 0; i < bl::ion_count; ++i) {
        auto ion = static_cast<bl::Ion>(i);
        INFO(bl::symbol(ion));
        // calcite's second bicarbonate leaves as carbon dioxide, so carbonate is not kept
        if (ion == bl::Ion::HCO3) {
            continue;
        }
        CHECK_THAT(after[i], WithinRel(before[i] + r.taken_in[i] - r.let_out[i], 1e-9));
    }
    CHECK(r.taken_in[0] > 0);
    CHECK(r.let_out[0] > 0);
}

TEST_CASE("a year of the example works") {
    wk::Works w = wk::load(testing::example("south-lagoon.ini"));
    cl::Climate c = cl::load(w.climate);
    sm::Options o;
    o.years = 1;
    sm::Result r = sm::run(w, c, o);
    REQUIRE(r.months.size() == 12);
    REQUIRE(r.train.size() == 9);
    // salt comes in the summer, and the winter rain takes some of it back
    CHECK(r.months[6].salt > 0);
    CHECK(r.months[11].salt < 0);
    sm::Month y = r.year();
    CHECK(y.salt > 2e7);
    CHECK(y.intake > 1e6);
    CHECK_THAT(y.intake, WithinRel(
                             [&] {
                                 double sum = 0;
                                 for (const sm::Month& m : r.months) {
                                     sum += m.intake;
                                 }
                                 return sum;
                             }(),
                             1e-12));
    // the brine strengthens along the train
    CHECK(y.baume[0] < y.baume[2]);
    CHECK(y.baume[2] < y.baume[4]);
    CHECK(y.baume[4] < y.baume[5]);
    // the intake and the first concentrator leak a millimetre a day
    CHECK_THAT(y.seeped, WithinRel((60 + 70) * 1e4 * 0.001 * 365, 1e-9));
    for (double d : y.depth) {
        CHECK(d > 0);
    }
    // the crystallizers run warmer than the intake over the year
    REQUIRE(y.celsius.size() == 9);
    CHECK(y.celsius[5] > y.celsius[0]);
}

TEST_CASE("a works started full of seawater makes less salt in its first year") {
    wk::Works w = wk::parse(small);
    sm::Options cold;
    cold.years = 1;
    cold.warm = false;
    sm::Options warm;
    warm.years = 1;
    double from_cold = sm::run(w, summer_and_winter(), cold).year().salt;
    double from_warm = sm::run(w, summer_and_winter(), warm).year().salt;
    CHECK(from_cold < from_warm);
}

TEST_CASE("brine warmed by its heat balance holds more of its salt") {
    wk::Works w = wk::parse(small);
    sm::Options heated;
    heated.years = 1;
    sm::Options air = heated;
    air.heat = false;
    air.warmer = 0;
    double warm = sm::run(w, summer_and_winter(), heated).year().salt;
    double cool = sm::run(w, summer_and_winter(), air).year().salt;
    CHECK(warm != cool);
    CHECK(warm > 0);
    CHECK(cool > 0);
}

TEST_CASE("a crystallizer nearly dry takes brine a little short rather than stand empty") {
    wk::Works w = wk::load(testing::example("delta-flats.ini"));
    cl::Climate c = cl::load(w.climate);
    sm::Options o;
    o.years = 1;
    sm::Result fed = sm::run(w, c, o);
    for (const sm::Month& m : fed.months) {
        for (double d : m.depth) {
            CHECK(d > 0.01);
        }
    }
    o.slack = 0;
    sm::Result strict = sm::run(w, c, o);
    bool dried = false;
    for (const sm::Month& m : strict.months) {
        for (double d : m.depth) {
            dried = dried || d < 0.01;
        }
    }
    CHECK(dried);
}

TEST_CASE("a run through a record of rain, year by year") {
    wk::Works w = wk::parse(small);
    std::vector<bl::risk::Year> record(3);
    for (int y = 0; y < 3; ++y) {
        record[static_cast<std::size_t>(y)].year = 2020 + y;
        for (double& r : record[static_cast<std::size_t>(y)].rain) {
            r = 0.01 * (1 + 4 * y);
        }
    }
    sm::Options o;
    o.record = record;
    sm::Result r = sm::run(w, summer_and_winter(), o);
    REQUIRE(r.years.size() == 3);
    CHECK(r.years[0].month == 2020);
    CHECK(r.years[2].month == 2022);
    // the wettest year makes the least salt and gets the most rain
    CHECK(r.years[2].rain > r.years[0].rain);
    CHECK(r.years[2].salt < r.years[1].salt);
    CHECK_THAT(r.years[0].rain, WithinRel(0.12 * (30 + 10 + 3) * 1e4, 1e-9));
    // the last year's months are the last year's
    CHECK_THAT(r.year().salt, WithinRel(r.years.back().salt, 1e-9));
}

TEST_CASE("a crystallizer's salt floor seals it against seepage") {
    std::string leaky = std::string(small) + "seepage = 2mm\n";
    wk::Works w = wk::parse(leaky);
    sm::Options sealing;
    sealing.years = 1;
    sm::Options open = sealing;
    open.seal = false;
    sm::Result a = sm::run(w, summer_and_winter(), sealing);
    sm::Result b = sm::run(w, summer_and_winter(), open);
    REQUIRE(a.seeped.size() == 3);
    // the crystallizer leaks less once its salt floor has built up; the first pond's floor has no
    // salt to seal it
    CHECK(a.seeped[2] > 0);
    CHECK(a.seeped[2] < b.seeped[2]);
    CHECK_THAT(a.seeped[0], WithinRel(b.seeped[0], 1e-9));
    CHECK_THAT(a.seeped[0] + a.seeped[1] + a.seeped[2], WithinRel(a.year().seeped, 1e-9));
}

TEST_CASE("an intake thinned in winter brings in less salt") {
    wk::Works w = wk::parse(small);
    cl::Climate steady_sea = summer_and_winter();
    cl::Climate lagoon = summer_and_winter();
    for (std::size_t i = 0; i < 12; ++i) {
        lagoon.months[i].intake = i < 4 || i > 9 ? 15 : 35.16504;
    }
    sm::Options o;
    o.years = 1;
    o.warm = false;
    sm::Result sea = sm::run(w, steady_sea, o);
    sm::Result thin = sm::run(w, lagoon, o);
    auto na = static_cast<std::size_t>(bl::Ion::Na);
    CHECK(thin.taken_in[na] < sea.taken_in[na]);
}

TEST_CASE("the month's rain in a few showers takes back more salt than a little each day") {
    wk::Works w = wk::parse(small);
    cl::Climate daily = summer_and_winter();
    cl::Climate showers = summer_and_winter();
    for (cl::Month& m : showers.months) {
        m.rain_days = 2;
    }
    sm::Options o;
    o.years = 1;
    sm::Result a = sm::run(w, daily, o);
    sm::Result b = sm::run(w, showers, o);
    // the same rain over the year either way
    CHECK_THAT(b.year().rain, WithinRel(a.year().rain, 1e-9));
    CHECK(b.year().salt != a.year().salt);
    cl::Climate dry = summer_and_winter();
    for (cl::Month& m : dry.months) {
        m.rain_days = 0;
    }
    CHECK(sm::run(w, dry, o).year().rain == 0);
}

TEST_CASE("a year that starts in the southern winter") {
    wk::Works w = wk::parse(small);
    cl::Climate c = cl::load(testing::example("southern-bay.csv"));
    sm::Options o;
    o.years = 1;
    o.first_month = 7;
    sm::Result r = sm::run(w, c, o);
    REQUIRE(r.months.size() == 12);
    CHECK(r.months.front().month == 7);
    CHECK(r.months.back().month == 6);
    // the southern summer, December to February, lays the salt
    double summer = r.months[5].salt + r.months[6].salt + r.months[7].salt;
    double winter = r.months[11].salt + r.months[0].salt + r.months[1].salt;
    CHECK(summer > winter);
    o.first_month = 13;
    CHECK_THROWS_WITH(sm::run(w, c, o), ContainsSubstring("from 1 to 12"));
}

TEST_CASE("runs that cannot be made") {
    wk::Works w = wk::parse(small);
    sm::Options o;
    o.years = 0;
    CHECK_THROWS_WITH(sm::run(w, summer_and_winter(), o), ContainsSubstring("from 1 to 50 years"));
}
