#include "bitternline/path.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bitternline/brine.hpp"
#include "bitternline/error.hpp"

using bl::Mineral;
using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;
namespace pa = bl::path;

namespace {

double kg_of(const bl::Deposit& d, Mineral m) {
    return d[static_cast<std::size_t>(m)] * bl::molar_mass(m) / 1000;
}

}  // namespace

TEST_CASE("a cubic metre of seawater shrinks as Usiglio measured it") {
    auto s = pa::evaporate({7, 16, 25.7, 29});
    REQUIRE(s.size() == 5);
    CHECK_THAT(s[0].baume, WithinAbs(3.5, 0.05));
    CHECK_THAT(s[0].volume, WithinAbs(1, 1e-9));
    CHECK_THAT(s[0].evaporated, WithinAbs(0, 1e-9));
    for (std::size_t i = 1; i < s.size(); ++i) {
        INFO(i);
        CHECK(s[i].volume < s[i - 1].volume);
        CHECK(s[i].concentration > s[i - 1].concentration);
    }
    CHECK_THAT(s[1].baume, WithinAbs(7, 1e-6));
    CHECK_THAT(s[3].baume, WithinAbs(25.7, 1e-6));
    // about a tenth of the seawater is left when salt starts, and under a twentieth at 29 Be
    CHECK_THAT(s[3].volume, WithinAbs(0.094, 0.006));
    CHECK_THAT(s[4].volume, WithinAbs(0.040, 0.005));
    // what the sun took is the water that is gone, less what went into the gypsum
    double water0 = s[0].brine.water();
    CHECK_THAT(s[4].evaporated, WithinRel(water0 - s[4].brine.water(), 0.002));
    CHECK(s[4].evaporated < water0 - s[4].brine.water());
}

TEST_CASE("the minerals come out in their order along the path") {
    auto s = pa::evaporate({10, 20, 25, 29, 33});
    CHECK(kg_of(s[1].laid, Mineral::calcite) > 0);
    CHECK(kg_of(s[1].laid, Mineral::gypsum) == 0);
    CHECK(kg_of(s[2].laid, Mineral::gypsum) > 0);
    CHECK(kg_of(s[3].laid, Mineral::halite) == 0);
    CHECK(kg_of(s[4].laid, Mineral::halite) > 10);
    CHECK(kg_of(s[5].laid, Mineral::halite) > 0);
    CHECK_THAT(
        kg_of(s[5].total, Mineral::halite),
        WithinRel(kg_of(s[4].laid, Mineral::halite) + kg_of(s[5].laid, Mineral::halite), 1e-12));
}

TEST_CASE("where each mineral starts") {
    CHECK_THAT(*pa::onset(Mineral::calcite), WithinAbs(6.2, 0.2));
    CHECK_THAT(*pa::onset(Mineral::gypsum), WithinAbs(11.8, 0.2));
    CHECK_THAT(*pa::onset(Mineral::halite), WithinAbs(25.4, 0.1));
    double epsomite = pa::onset(Mineral::epsomite).value();
    CHECK(epsomite > 34);
    CHECK(epsomite < 37);
    // warm brine holds more salt before it gives it up
    CHECK(*pa::onset(Mineral::halite, {40, 35.16504}) > *pa::onset(Mineral::halite));
    // and keeps its sylvite to the end
    CHECK(pa::onset(Mineral::sylvite).has_value());
    CHECK_FALSE(pa::onset(Mineral::sylvite, {40, 35.16504}).has_value());
}

TEST_CASE("the salt a crystallizer gets between 25.7 and 29 Be") {
    pa::Between b = pa::between(25.7, 29);
    double salt = kg_of(b.laid, Mineral::halite);
    CHECK(salt > 14);
    CHECK(salt < 17);
    // the gypsum still coming out is a small part of it, and no bittern salt yet
    CHECK(kg_of(b.laid, Mineral::gypsum) < 0.02 * salt);
    CHECK(kg_of(b.laid, Mineral::epsomite) == 0);
    CHECK(b.brine_out < b.brine_in);
    CHECK(b.evaporated > 40);
    // run on into the bittern, more salt comes, but with magnesium salts in it
    pa::Between late = pa::between(29, 36);
    CHECK(kg_of(late.laid, Mineral::epsomite) > 0);
}

TEST_CASE("a weaker intake makes the same brine later") {
    auto lagoon = pa::evaporate({25.7}, {25, 30});
    auto sea = pa::evaporate({25.7});
    CHECK(lagoon[0].baume < sea[0].baume);
    CHECK(lagoon[1].volume < sea[1].volume);
    CHECK_THAT(lagoon[1].baume, WithinAbs(25.7, 1e-6));
}

TEST_CASE("a kilogram of brine at any strength") {
    bl::Brine sea = pa::brine_at(35.16504);
    CHECK_THAT(sea.mass(), WithinAbs(1, 1e-12));
    CHECK_THAT(sea.salinity(), WithinAbs(35.16504, 1e-9));
    bl::Brine thin = pa::brine_at(20);
    CHECK_THAT(thin.salinity(), WithinAbs(20, 1e-9));
    CHECK_THAT(thin.concentration(), WithinRel(20 * (1 - 0.03516504) / 35.16504 / 0.98, 0.001));
    bl::Brine strong = pa::brine_at(bl::brine::parse_strength("27"));
    CHECK_THAT(strong.mass(), WithinAbs(1, 1e-12));
    CHECK_THAT(bl::brine::baume(bl::brine::gravity20(strong.salinity())), WithinAbs(27, 1e-6));
    // past the salt's start, the brine has lost most of its calcium to gypsum
    CHECK(strong.molality(bl::Ion::Ca) < 0.3 * sea.molality(bl::Ion::Ca) * strong.concentration());
    CHECK_THROWS_AS(pa::brine_at(0), bl::DesignError);
}

TEST_CASE("asked again, the path gives the same answers") {
    double s = bl::brine::parse_strength("27.3");
    bl::Brine first = pa::brine_at(s);
    bl::Brine again = pa::brine_at(s);
    CHECK(first.water() == again.water());
    for (std::size_t i = 0; i < bl::ion_count; ++i) {
        CHECK(first.moles(static_cast<bl::Ion>(i)) == again.moles(static_cast<bl::Ion>(i)));
    }
    // a different temperature is a different question
    bl::Brine warm = pa::brine_at(s, {40, 35.16504});
    CHECK(warm.moles(bl::Ion::Na) != first.moles(bl::Ion::Na));
    CHECK(pa::onset(Mineral::gypsum) == pa::onset(Mineral::gypsum));
    CHECK(pa::onset(Mineral::sylvite, {40, 35.16504}) == std::nullopt);
    CHECK(pa::onset(Mineral::sylvite, {40, 35.16504}) == std::nullopt);
    // many questions in turn are all answered, the memory clearing itself as it fills
    for (int i = 0; i < 600; ++i) {
        CHECK(pa::brine_at(5 + i * 0.01).salinity() > 4.9);
    }
}

TEST_CASE("strengths a path cannot take") {
    CHECK_THROWS_WITH(pa::evaporate({10, 7}), ContainsSubstring("7.0 comes after 10.0"));
    CHECK_THROWS_WITH(pa::evaporate({2}), ContainsSubstring("rise from the seawater"));
    CHECK_THROWS_WITH(pa::evaporate({45}), ContainsSubstring("never reaches 45.0 Be"));
    CHECK_THROWS_WITH(pa::between(29, 25.7), ContainsSubstring("stronger than it came in"));
}
