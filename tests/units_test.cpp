#include "bitternline/units.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bitternline/error.hpp"

using bl::units::Kind;
using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;
namespace u = bl::units;

TEST_CASE("bare numbers are in the units a saltworks quotes") {
    CHECK_THAT(u::parse("12", Kind::length), WithinAbs(12, 1e-12));
    CHECK_THAT(u::parse("12", Kind::depth), WithinAbs(0.012, 1e-12));
    CHECK_THAT(u::parse("41.5", Kind::area), WithinAbs(415000, 1e-9));
    CHECK_THAT(u::parse("300", Kind::volume), WithinAbs(300, 1e-12));
    CHECK_THAT(u::parse("28", Kind::temperature), WithinAbs(28, 1e-12));
    CHECK_THAT(u::parse("6", Kind::time), WithinAbs(21600, 1e-9));
    CHECK_THAT(u::parse("1250", Kind::mass), WithinAbs(1.25e6, 1e-6));
    CHECK_THAT(u::parse("900", Kind::flow), WithinAbs(0.25, 1e-12));
    CHECK_THAT(u::parse("4.5", Kind::speed), WithinAbs(4.5, 1e-12));
    CHECK_THAT(u::parse("101.325", Kind::pressure), WithinAbs(101325, 1e-9));
    CHECK_THAT(u::parse("55", Kind::power), WithinAbs(55000, 1e-9));
}

TEST_CASE("units written with the number") {
    CHECK_THAT(u::parse("35 cm", Kind::depth), WithinAbs(0.35, 1e-12));
    CHECK_THAT(u::parse("2.5 acres", Kind::area), WithinRel(10117.141056, 1e-12));
    CHECK_THAT(u::parse("1.2km2", Kind::area), WithinAbs(1.2e6, 1e-6));
    CHECK_THAT(u::parse("3 megalitres", Kind::volume), WithinAbs(3000, 1e-9));
    // millilitres are not read at all, so they cannot be taken for megalitres
    CHECK_THROWS_AS(u::parse("3 mL", Kind::volume), bl::InputError);
    CHECK_THAT(u::parse("86F", Kind::temperature), WithinAbs(30, 1e-12));
    CHECK_THAT(u::parse("300K", Kind::temperature), WithinAbs(26.85, 1e-12));
    CHECK_THAT(u::parse("9F", Kind::difference), WithinAbs(5, 1e-12));
    CHECK_THAT(u::parse("3 weeks", Kind::time), WithinAbs(21 * u::day, 1e-6));
    CHECK_THAT(u::parse("120 l/s", Kind::flow), WithinAbs(0.12, 1e-12));
    CHECK_THAT(u::parse("10 kn", Kind::speed), WithinRel(5.144444, 1e-6));
    CHECK_THAT(u::parse("1013 hPa", Kind::pressure), WithinAbs(101300, 1e-9));
    CHECK_THAT(u::parse("2 hp", Kind::power), WithinRel(1491.39974, 1e-9));
    CHECK_THAT(u::parse("40 t", Kind::mass), WithinAbs(40000, 1e-9));
}

TEST_CASE("what is not a quantity of its kind") {
    CHECK_THROWS_WITH(u::parse("ha", Kind::area), ContainsSubstring("area needs a number"));
    CHECK_THROWS_WITH(u::parse("5 kg", Kind::area), ContainsSubstring("kg is not a unit of area"));
    CHECK_THROWS_WITH(u::parse("-300C", Kind::temperature),
                      ContainsSubstring("colder than absolute zero"));
    CHECK_THROWS_AS(u::parse("12 ha", Kind::depth), bl::InputError);
    CHECK(u::knows("acre", Kind::area));
    CHECK_FALSE(u::knows("acre", Kind::volume));
}

TEST_CASE("quantities expressed and shown") {
    CHECK_THAT(u::express(415000, "ha", Kind::area), WithinAbs(41.5, 1e-12));
    CHECK_THAT(u::express(30, "F", Kind::temperature), WithinAbs(86, 1e-12));
    CHECK(u::show(415000, Kind::area) == "41.50 ha");
    CHECK(u::show(0.0123, Kind::depth) == "12.3 mm");
    CHECK(u::show(1.25e6, Kind::mass) == "1250.0 t");
    CHECK(u::show(0.25, Kind::flow) == "900.0 m3/h");
    CHECK(u::figure(28.04, Kind::temperature) == "28.0");
    CHECK(std::string(u::name(Kind::depth)) == "depth of water");
    CHECK_THROWS_AS(u::express(1, "m3", Kind::area), bl::InputError);
}

TEST_CASE("times read best in their own unit") {
    CHECK(u::duration(45) == "45 s");
    CHECK(u::duration(4.25) == "4.2 s");
    CHECK(u::duration(1080) == "18 min");
    CHECK(u::duration(6.5 * 3600) == "6.5 h");
    CHECK(u::duration(12 * u::day) == "12.0 d");
    CHECK(u::show(3 * u::day, Kind::time) == "3.0 d");
}

TEST_CASE("every kind's units, each of which it reads") {
    for (Kind k : u::kinds) {
        INFO(u::name(k));
        auto names = u::spellings(k);
        CHECK_FALSE(names.empty());
        for (const std::string& n : names) {
            CHECK(u::knows(n, k));
            CHECK_NOTHROW(u::parse("1 " + n, k));
        }
        CHECK(u::knows(u::bare_unit(k), k));
    }
    CHECK(u::spellings(Kind::area) ==
          std::vector<std::string>{"m2", "ha", "km2", "acre", "acres", "ft2"});
    CHECK(u::bare_unit(Kind::depth) == "mm");
    CHECK(u::bare_unit(Kind::temperature) == "C");
    CHECK(u::bare_unit(Kind::pressure) == "kPa");
}

TEST_CASE("a value in a unit taken to its held unit") {
    CHECK_THAT(u::held(86, "F", Kind::temperature), WithinAbs(30, 1e-12));
    CHECK_THAT(u::held(2.5, "ha", Kind::area), WithinAbs(25000, 1e-9));
    CHECK_THROWS_AS(u::held(1, "kg", Kind::area), bl::InputError);
}
