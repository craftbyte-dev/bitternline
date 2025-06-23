#include "bitternline/works.hpp"

#include <string>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bitternline/brine.hpp"
#include "bitternline/error.hpp"

using bl::works::Stage;
using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;
namespace wk = bl::works;

namespace {

const char* flats =
    "[works]\n"
    "name = east flats\n"
    "climate = coast.csv\n"
    "intake = 36ppt\n"
    "production = 12000t\n"
    "\n"
    "[pond C2]\n"
    "stage = crystallizer\n"
    "area = 6 ha\n"
    "depth = 0.25\n"
    "in = 25.5\n"
    "out = 29\n"
    "\n"
    "[pond P1]\n"
    "stage = concentrator\n"
    "area = 80 ha\n"
    "depth = 0.6\n"
    "in = 3.6\n"
    "out = 12\n"
    "feeds = P2\n"
    "seepage = 1.5mm/d\n"
    "\n"
    "[pond P2]\n"
    "stage = concentrator\n"
    "area = 40 ha\n"
    "depth = 40cm\n"
    "in = 12\n"
    "out = 25.5\n"
    "feeds = C1, C2\n"
    "\n"
    "[pond C1]\n"
    "stage = crystallizer\n"
    "area = 6 ha\n"
    "depth = 0.25\n"
    "in = 25.5\n"
    "out = 29\n";

std::string with(const std::string& line, const std::string& by) {
    std::string t = flats;
    auto at = t.find(line);
    REQUIRE(at != std::string::npos);
    t.replace(at, line.size(), by);
    return t;
}

std::string message(const std::string& text) {
    try {
        wk::parse(text);
    } catch (const bl::InputError& e) {
        return e.what();
    }
    return "";
}

}  // namespace

TEST_CASE("a works file with its ponds") {
    wk::Works w = wk::parse(flats, "sites/east");
    CHECK(w.name == "east flats");
    CHECK(w.climate == "sites/east/coast.csv");
    CHECK_THAT(w.intake, WithinAbs(36, 1e-12));
    CHECK_THAT(w.production, WithinAbs(1.2e7, 1e-6));
    REQUIRE(w.ponds.size() == 4);
    const wk::Pond& p1 = w.pond("p1");
    CHECK(p1.stage == Stage::concentrator);
    CHECK_THAT(p1.area, WithinAbs(800000, 1e-6));
    CHECK_THAT(p1.depth, WithinAbs(0.6, 1e-12));
    CHECK_THAT(p1.in, WithinAbs(3.6, 1e-9));
    CHECK_THAT(p1.out, WithinAbs(12, 1e-9));
    CHECK_THAT(p1.seepage, WithinAbs(0.0015, 1e-12));
    CHECK(p1.feeds == std::vector<std::string>{"P2"});
    CHECK(w.pond("P2").feeds == std::vector<std::string>{"C1", "C2"});
    CHECK_THAT(w.pond("P2").depth, WithinAbs(0.4, 1e-12));
    CHECK(w.pond("C1").line == 31);
    CHECK_THROWS_WITH(w.pond("P9"), ContainsSubstring("no pond P9"));
}

TEST_CASE("the train runs in the order brine flows") {
    wk::Works w = wk::parse(flats);
    std::vector<std::string> order;
    for (const wk::Pond* p : w.train()) {
        order.push_back(p->name);
    }
    CHECK(order == std::vector<std::string>{"P1", "P2", "C2", "C1"});
    CHECK_THAT(w.area(Stage::crystallizer), WithinAbs(120000, 1e-6));
    CHECK_THAT(w.area(Stage::intake), WithinAbs(0, 1e-12));
    CHECK_THAT(w.total_area(), WithinAbs(1320000, 1e-6));
    CHECK(wk::stage_named("Bittern") == Stage::bittern);
    CHECK(wk::stage_name(Stage::intake) == "intake");
    CHECK_FALSE(wk::stage_named("reservoir").has_value());
}

TEST_CASE("an absolute climate path is kept, and the defaults when unsaid") {
    wk::Works w = wk::parse(with("climate = coast.csv\n", "climate = /data/coast.csv\n"), "sites");
    CHECK(w.climate == "/data/coast.csv");
    wk::Works bare = wk::parse(with("intake = 36ppt\nproduction = 12000t\n", ""));
    CHECK_THAT(bare.intake, WithinAbs(bl::brine::seawater_salinity, 1e-12));
    CHECK(bare.production == 0);
    CHECK(bare.pond("C1").seepage == 0);
}

TEST_CASE("what a works file cannot say") {
    CHECK_THAT(
        message(with("stage = concentrator\narea = 80", "stage = reservoir\narea = 80")),
        ContainsSubstring("line 15: stage is intake, concentrator, crystallizer or bittern"));
    CHECK_THAT(message(with("area = 80 ha", "area = 80 kg")),
               ContainsSubstring("line 16: area: kg is not a unit of area"));
    CHECK_THAT(message(with("area = 80 ha", "area = 0")), ContainsSubstring("more than nothing"));
    CHECK_THAT(message(with("depth = 0.6", "depth = 5")), ContainsSubstring("at most 3 m"));
    CHECK_THAT(message(with("out = 12\n", "out = 3\n")),
               ContainsSubstring("line 19: brine leaves a pond stronger than it came in"));
    CHECK_THAT(message(with("in = 12\n", "in = 14\n")),
               ContainsSubstring(
                   "line 23: pond P2 takes brine in at 14.0 Be but P1 passes it on at 12.0"));
    // P9 is as near P1 as P2, so nothing is offered rather than a guess
    CHECK(message(with("feeds = P2\n", "feeds = P9\n")) ==
          "line 14: pond P1 feeds P9, which is not a pond");
    CHECK_THAT(message(with("feeds = P2\n", "feeds = P22\n")),
               ContainsSubstring("feeds P22, which is not a pond; did you mean P2?"));
    CHECK_THAT(message(with("feeds = C1, C2\n", "feeds = C1, , C2\n")),
               ContainsSubstring("feeds is a list of pond names"));
    CHECK_THAT(message(with("seepage = 1.5mm/d", "seepage = 80mm")),
               ContainsSubstring("seepage is a depth a day from nothing to 50 mm"));
    CHECK_THAT(message(with("seepage = 1.5mm/d", "seepage = lots")),
               ContainsSubstring("seepage: depth of water needs a number"));
    CHECK_THAT(message(with("[pond C1]\nstage", "[pond P1]\nstage")),
               ContainsSubstring("line 31: pond P1 is given twice"));
    CHECK_THAT(message(with("[pond C1]\nstage = crystallizer\n", "[pond C1]\n")),
               ContainsSubstring("[pond C1] needs stage"));
    CHECK_THAT(message(with("depth = 0.6\n", "depth = 0.6\ncolour = red\n")),
               ContainsSubstring("[pond p1] has no key colour"));
    CHECK_THAT(message(with("[works]", "[shed]")),
               ContainsSubstring("[works] and [pond NAME] sections, not [shed]"));
    CHECK_THAT(message("[works]\nname = empty\n"), ContainsSubstring("at least one [pond NAME]"));
    CHECK_THAT(message(std::string(flats) + "[works]\nname = again\n"),
               ContainsSubstring("[works] is given twice"));
    CHECK_THAT(message(with("production = 12000t", "production = 0")),
               ContainsSubstring("production is more than nothing"));
    CHECK_THAT(message(with("intake = 36ppt", "intake = strong")),
               ContainsSubstring("intake: a brine's strength needs a number"));
}

TEST_CASE("a pond's floor above the works' datum") {
    wk::Works w = wk::parse(with("seepage = 1.5mm/d\n", "seepage = 1.5mm/d\nfloor = 1.2\n"));
    REQUIRE(w.pond("P1").floor.has_value());
    CHECK_THAT(*w.pond("P1").floor, WithinAbs(1.2, 1e-12));
    CHECK_FALSE(w.pond("P2").floor.has_value());
    CHECK_THAT(message(with("seepage = 1.5mm/d\n", "seepage = 1.5mm/d\nfloor = 80\n")),
               ContainsSubstring("floor is a height from -50 to 50 m"));
}

TEST_CASE("the sea's level above the works' datum") {
    wk::Works w = wk::parse(with("production = 12000t\n", "production = 12000t\nsea = -0.5\n"));
    REQUIRE(w.sea.has_value());
    CHECK_THAT(*w.sea, WithinAbs(-0.5, 1e-12));
    CHECK_FALSE(wk::parse(flats).sea.has_value());
    CHECK_THAT(message(with("production = 12000t\n", "production = 12000t\nsea = 99\n")),
               ContainsSubstring("sea is a level from -50 to 50 m"));
}

TEST_CASE("the train drawn as a tree, with its notes") {
    wk::Works w =
        wk::parse(with("seepage = 1.5mm/d\n", "seepage = 1.5mm/d\nnote = relined 2024\n"));
    CHECK(w.pond("P1").note == "relined 2024");
    CHECK(wk::tree(w) ==
          "P1  concentrator 3.6-12.0 Be  (relined 2024)\n"
          "  `-- P2  concentrator 12.0-25.5 Be\n"
          "      |-- C1  crystallizer 25.5-29.0 Be\n"
          "      `-- C2  crystallizer 25.5-29.0 Be\n");
}

TEST_CASE("brine that goes round in a loop") {
    // a ring whose strengths do not meet is caught on its strengths
    std::string ring =
        "[pond A]\nstage = concentrator\narea = 1\ndepth = 0.5\nin = 5\nout = 8\nfeeds = B\n"
        "[pond B]\nstage = concentrator\narea = 1\ndepth = 0.5\nin = 8\nout = 8.4\nfeeds = A\n";
    CHECK_THAT(message(ring), ContainsSubstring("pond A takes brine in at 5.0 Be"));
    std::string close =
        "[pond A]\nstage = concentrator\narea = 1\ndepth = 0.5\nin = 5\nout = 5.3\nfeeds = B\n"
        "[pond B]\nstage = concentrator\narea = 1\ndepth = 0.5\nin = 5.3\nout = 5.4\nfeeds = A\n";
    // and one whose strengths meet, on the loop itself
    CHECK_THAT(message(close), ContainsSubstring("loop through pond A"));
}

TEST_CASE("a works file that is not there") {
    CHECK_THROWS_WITH(wk::load("no-such-works.ini"),
                      ContainsSubstring("cannot read no-such-works.ini"));
}

TEST_CASE("a misspelt stage is offered the nearest") {
    CHECK_THAT(message(with("stage = concentrator\narea = 80", "stage = concentrater\narea = 80")),
               ContainsSubstring("not concentrater; did you mean concentrator?"));
}

TEST_CASE("a tidal gate given in the works section") {
    std::string gated =
        "production = 12000t\nsea = 0.1\ntide = 0.8, 0.3, 10cm\nsill = -0.2\n"
        "gate = 0.5 m2\n";
    wk::Works w = wk::parse(with("production = 12000t\n", gated));
    REQUIRE(w.gate.has_value());
    CHECK(w.gate->tide.size() == 3);
    CHECK_THAT(w.gate->tide[2], WithinAbs(0.1, 1e-12));
    CHECK_THAT(w.gate->sill, WithinAbs(-0.2, 1e-12));
    CHECK_THAT(w.gate->area, WithinAbs(0.5, 1e-12));
    CHECK_FALSE(wk::parse(flats).gate.has_value());
    CHECK_THAT(message(with("production = 12000t\n", "production = 12000t\nsill = 0\n")),
               ContainsSubstring("tide, sill and gate together"));
    auto swap = [&](const std::string& from, const std::string& to) {
        std::string g = gated;
        g.replace(g.find(from), from.size(), to);
        return message(with("production = 12000t\n", g));
    };
    CHECK_THAT(swap("0.8, 0.3, 10cm", "0.8, high"), ContainsSubstring("list of amplitudes"));
    CHECK_THAT(swap("0.8, 0.3, 10cm", "0.8, -0.3"), ContainsSubstring("list of amplitudes"));
    CHECK_THAT(swap("0.8, 0.3, 10cm", "1, 1, 1, 1, 1"), ContainsSubstring("M2 amplitude"));
    CHECK_THAT(swap("sill = -0.2", "sill = 80"), ContainsSubstring("sill is a level"));
    CHECK_THAT(swap("gate = 0.5 m2", "gate = 0 m2"), ContainsSubstring("more than nothing"));
}
