#include "bitternline/bittern.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bitternline/error.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;
namespace bt = bl::bittern;

TEST_CASE("what a cubic metre of 29 Be bittern holds") {
    bt::Contents c = bt::of(29);
    // some thirty times seawater's magnesium, at 1.3 kg a cubic metre of seawater; works report
    // 40 to 50 kg, and this model, whose halite takes no account of the magnesium, a little less
    CHECK(c.magnesium > 30);
    CHECK(c.magnesium < 50);
    CHECK(c.potassium > 10);
    CHECK(c.bromide > 1.5);
    // and for the same reason keeps a little more salt in solution than the 150 to 200 kg seen
    CHECK(c.sodium_chloride < 250);
    // the equivalents carry the same magnesium as the ions
    double mg = c.magnesium_sulphate / 120.37 + c.magnesium_chloride / 95.21;
    CHECK_THAT(mg, WithinRel(c.magnesium / 24.305, 1e-9));
    CHECK_THAT(c.bromine, WithinRel(c.bromide, 1e-12));
}

TEST_CASE("a stronger bittern holds more of everything but salt") {
    bt::Contents weak = bt::of(29);
    bt::Contents strong = bt::of(33);
    CHECK(strong.magnesium > weak.magnesium);
    CHECK(strong.potassium > weak.potassium);
    CHECK(strong.sodium_chloride < weak.sodium_chloride);
}

TEST_CASE("bittern evaporated further lays down salt, then the magnesium salts") {
    bt::Further f = bt::evaporate(29, 33);
    CHECK(f.laid[static_cast<std::size_t>(bl::Mineral::halite)] > 0);
    CHECK(f.left < 1);
    CHECK(f.left > 0.2);
    bt::Further far = bt::evaporate(29, 36.5);
    CHECK(far.laid[static_cast<std::size_t>(bl::Mineral::epsomite)] > 0);
    CHECK(far.left < f.left);
    CHECK_THROWS_WITH(bt::evaporate(33, 29), ContainsSubstring("stronger than it came in"));
}
