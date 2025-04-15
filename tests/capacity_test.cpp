#include "bitternline/capacity.hpp"

#include <cmath>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bitternline/design.hpp"
#include "bitternline/error.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;
namespace cp = bl::capacity;
namespace cl = bl::climate;
namespace wk = bl::works;

namespace {

cl::Climate steady() {
    cl::Climate c;
    c.latitude = 30;
    for (cl::Month& m : c.months) {
        m = cl::Month{24, 0.65, 3.5, 9, std::nan(""), 0.03, std::nan("")};
    }
    return c;
}

std::string pond(const std::string& name, const std::string& stage, double ha, double in,
                 double out, const std::string& feeds) {
    return "[pond " + name + "]\nstage = " + stage + "\narea = " + std::to_string(ha) +
           "\ndepth = 0.4\nin = " + std::to_string(in) + "\nout = " + std::to_string(out) +
           (feeds.empty() ? "" : "\nfeeds = " + feeds) + "\n";
}

}  // namespace

TEST_CASE("a works laid out by design can make what it was laid out for") {
    cl::Climate c = steady();
    bl::design::Options o;
    o.marks = {12};
    bl::design::Plan p = bl::design::plan(c, 1e7, o);
    double a = p.stages[0].area / 1e4;
    double b = p.stages[1].area / 1e4;
    double k = p.stages[2].area / 1e4;
    wk::Works w = wk::parse(pond("A", "concentrator", a, 3.5115, 12, "B") +
                            pond("B", "concentrator", b, 12, 25.7, "K") +
                            pond("K", "crystallizer", k, 25.7, 29, ""));
    cp::Capacity cap = cp::of(w, c);
    CHECK_THAT(cap.seawater, WithinRel(p.seawater, 0.01));
    CHECK_THAT(cap.salt, WithinRel(1e7, 0.01));
    // the same window walked through other marks, so alike to the stepping's last figures
    CHECK_THAT(cap.salt_per_m3, WithinRel(p.salt_per_m3, 1e-5));
    // every stage is just big enough, so each works near all it can
    for (const cp::PondLoad& l : cap.ponds) {
        CHECK_THAT(l.used, WithinAbs(1, 0.02));
    }
}

TEST_CASE("the narrowest stage sets what the works makes") {
    cl::Climate c = steady();
    wk::Works w = wk::parse(pond("A", "concentrator", 100, 3.5, 12, "B") +
                            pond("B", "concentrator", 30, 12, 25.7, "K1, K2") +
                            pond("K1", "crystallizer", 3, 25.7, 29, "") +
                            pond("K2", "crystallizer", 3, 25.7, 29, ""));
    cp::Capacity cap = cp::of(w, c);
    // with six hectares of crystallizers the works is held back at the salt
    CHECK_THAT(cap.narrow_from, WithinAbs(25.7, 1e-6));
    CHECK_THAT(cap.narrow_to, WithinAbs(27.35, 1e-6));
    CHECK(cap.ponds[0].used < 1);
    CHECK_THAT(cap.ponds[2].used, WithinAbs(1, 1e-9));
    // the two crystallizers share the band, so each serves half
    CHECK_THAT(cap.ponds[2].seawater, WithinRel(cap.seawater / 2, 1e-9));
    CHECK_THAT(cap.salt, WithinRel(cap.seawater * cap.salt_per_m3, 1e-12));
}

TEST_CASE("a small bittern pond holds back no salt") {
    cl::Climate c = steady();
    std::string base =
        pond("A", "concentrator", 100, 3.5, 25.7, "K") + pond("K", "crystallizer", 8, 25.7, 29, "");
    cp::Capacity without = cp::of(wk::parse(base), c);
    std::string with_bittern = pond("A", "concentrator", 100, 3.5, 25.7, "K") +
                               pond("K", "crystallizer", 8, 25.7, 29, "B") +
                               pond("B", "bittern", 0.5, 29, 32, "");
    cp::Capacity with = cp::of(wk::parse(with_bittern), c);
    CHECK_THAT(with.salt, WithinRel(without.salt, 1e-9));
    // the bittern pond is asked for more than it can take
    CHECK(with.ponds[2].used > 1);
}

TEST_CASE("brine seeping out of a pond is lost to the ponds after it") {
    cl::Climate c = steady();
    // the concentrator has room to spare, so the crystallizers hold the works back
    std::string tight =
        pond("A", "concentrator", 200, 3.5, 25.7, "K") + pond("K", "crystallizer", 8, 25.7, 29, "");
    cp::Capacity sealed = cp::of(wk::parse(tight), c);
    CHECK(sealed.lost == 0);
    std::string leaky = tight;
    leaky.insert(leaky.find("feeds = K"), "seepage = 0.2mm\n");
    cp::Capacity wet = cp::of(wk::parse(leaky), c);
    CHECK(wet.lost > 0);
    CHECK_THAT(wet.ponds[0].lost, WithinRel(wet.lost, 1e-12));
    // the crystallizers still hold the works back, so it takes in what they need and what leaks
    CHECK_THAT(wet.seawater, WithinRel(sealed.seawater + wet.lost, 1e-9));
    CHECK_THAT(wet.salt, WithinRel(sealed.salt, 1e-9));
    // a leaking crystallizer loses salt the concentrators cannot make up
    std::string drip = tight;
    drip.insert(drip.rfind("\n") + 1, "seepage = 2mm\n");
    cp::Capacity dripping = cp::of(wk::parse(drip), c);
    CHECK(dripping.salt < sealed.salt);
}

TEST_CASE("a works with a gap in its strengths") {
    wk::Works w = wk::parse(pond("A", "concentrator", 100, 3.5, 12, "") +
                            pond("K", "crystallizer", 5, 25.7, 29, ""));
    CHECK_THROWS_WITH(cp::of(w, steady()), ContainsSubstring("no pond takes brine from 12.0 to"));
}

TEST_CASE("an intake pond takes the sea as it comes, however weak") {
    std::string text =
        pond("A", "intake", 100, 3.5, 25.7, "K") + pond("K", "crystallizer", 8, 25.7, 29, "");
    wk::Works w = wk::parse(text);
    w.intake = 30;
    cp::Capacity cap = cp::of(w, steady());
    CHECK(cap.salt > 0);
    CHECK(cap.narrow_from < 3.5);
}

TEST_CASE("a works that never crystallizes makes no salt") {
    wk::Works w = wk::parse(pond("A", "concentrator", 100, 3.5, 12, ""));
    cp::Capacity cap = cp::of(w, steady());
    CHECK(cap.seawater > 0);
    CHECK(cap.salt == 0);
}
