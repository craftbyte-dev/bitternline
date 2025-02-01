#include "bitternline/ini.hpp"

#include <catch2/catch_test_macros.hpp>

#include "bitternline/error.hpp"

namespace {

std::string message(std::string_view text) {
    try {
        bl::ini::parse(text);
    } catch (const bl::InputError& e) {
        return e.what();
    }
    return "";
}

}  // namespace

TEST_CASE("sections and keys") {
    auto s = bl::ini::parse(
        "# the north works\n[Works]\nName = north flats\nintake = 3.6\n\n[pond P1]\narea = 120 "
        "ha\n");
    REQUIRE(s.size() == 2);
    CHECK(s[0].name() == "works");
    CHECK(s[0].written() == "Works");
    CHECK(s[1].written() == "pond P1");
    CHECK(s[0].get("name") == "north flats");
    CHECK(s[0].line("intake") == 4);
    CHECK(s[0].line("missing") == 2);
    CHECK(s[0].keys() == std::vector<std::string>{"name", "intake"});
    CHECK(s[1].get("area") == "120 ha");
    CHECK(s[1].get("depth", "0.5") == "0.5");
    CHECK(s[0].has("name"));
    CHECK_FALSE(s[0].has("depth"));
}

TEST_CASE("comments after a value, and a hash that belongs to it") {
    auto s = bl::ini::parse("[works]   # the order\nname = flats ; old name\npump = Pump #2\n");
    CHECK(s[0].get("name") == "flats");
    CHECK(s[0].get("pump") == "Pump #2");
    CHECK(bl::ini::uncomment("a #") == "a ");
}

TEST_CASE("a byte order mark and Windows line ends") {
    auto s = bl::ini::parse("\xEF\xBB\xBF[pond C1]\r\narea = 8\r\n");
    REQUIRE(s.size() == 1);
    CHECK(s[0].get("area") == "8");
}

TEST_CASE("only the keys a section takes") {
    auto s = bl::ini::parse("[pond C1]\narea = 8\ncolour = pink\ndepht = 0.3\n");
    try {
        s[0].only({"area", "depth", "colour"});
        FAIL("no throw");
    } catch (const bl::InputError& e) {
        CHECK(std::string(e.what()) == "line 4: [pond c1] has no key depht; did you mean depth?");
    }
    try {
        s[0].only({"area", "feeds"});
        FAIL("no throw");
    } catch (const bl::InputError& e) {
        CHECK(std::string(e.what()) == "line 3: [pond c1] has no key colour; it takes area, feeds");
    }
}

TEST_CASE("mistakes say where they are") {
    CHECK(message("area = 8\n") == "line 1: a key before any [section]");
    CHECK(message("[pond\n") == "line 1: a section is written [name], not [pond");
    CHECK(message("[pond C1]\narea 8\n") == "line 2: a line is written key = value, not area 8");
    CHECK(message("[pond C1]\narea = 8\narea = 9\n") == "line 3: area is given twice in [pond c1]");
    CHECK(message("[pond C1]\n= 8\n") == "line 2: a line is written key = value, not = 8");
}
