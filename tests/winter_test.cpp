#include "bitternline/winter.hpp"

#include <filesystem>
#include <fstream>
#include <iterator>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bitternline/error.hpp"
#include "run.hpp"

using Catch::Approx;
using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::StartsWith;
namespace wn = bl::winter;

namespace {

bl::climate::Climate site(const char* name) {
    return bl::climate::load(testing::example(name));
}

}  // namespace

TEST_CASE("brine stored through the lagoon's wet months") {
    wn::Store s = wn::over(site("south-lagoon.csv"), 28, 1.5);
    REQUIRE(s.months.size() == 4);
    CHECK(s.months.front().month == 11);
    CHECK(s.months.back().month == 2);
    // the rain outweighs the sun each month, so the store thins and deepens
    for (std::size_t i = 0; i < s.months.size(); ++i) {
        CHECK(s.months[i].rain > s.months[i].evaporation);
        double before = i == 0 ? s.baume_from : s.months[i - 1].baume;
        CHECK(s.months[i].baume < before);
    }
    CHECK(s.depth_to > s.depth_from);
    CHECK(s.baume_to == Approx(25.74).margin(0.01));
    CHECK(s.laid == 0);
}

TEST_CASE("a store through the dry months lays salt down and stays saturated") {
    wn::Store s = wn::over(site("south-lagoon.csv"), 28, 1.5, 5, 8);
    CHECK(s.baume_to == Approx(wn::saturated).margin(1e-6));
    CHECK(s.depth_to < s.depth_from);
    CHECK(s.laid > 100);
    // a shallow store the summer dries out
    CHECK_THROWS_WITH(wn::over(site("south-lagoon.csv"), 28, 0.2, 5, 8),
                      ContainsSubstring("dries the store out"));
}

TEST_CASE("deeper stores thin less, and the depth that keeps a strength") {
    bl::climate::Climate c = site("monsoon-flats.csv");
    double shallow = wn::over(c, 28, 1.0, 6, 9).baume_to;
    double deep = wn::over(c, 28, 3.0, 6, 9).baume_to;
    CHECK(deep > shallow);
    double d = wn::depth_for(c, 28, 25, 6, 9);
    CHECK(wn::over(c, 28, d, 6, 9).baume_to >= 25);
    CHECK(wn::over(c, 28, d - 0.01, 6, 9).baume_to < 25);
    CHECK_THROWS_WITH(wn::depth_for(c, 28, 27.9, 6, 9), ContainsSubstring("ten metres"));
    CHECK_THROWS_AS(wn::depth_for(c, 28, 29, 6, 9), bl::DesignError);
}

TEST_CASE("what a store cannot be") {
    bl::climate::Climate c = site("south-lagoon.csv");
    CHECK_THROWS_AS(wn::over(c, 0.5, 1, 1, 2), bl::DesignError);
    CHECK_THROWS_AS(wn::over(c, 30, 1, 1, 2), bl::DesignError);
    CHECK_THROWS_AS(wn::over(c, 25, 0.01, 1, 2), bl::DesignError);
    CHECK_THROWS_AS(wn::over(c, 25, 1, 0, 2), bl::DesignError);
    CHECK_THROWS_AS(wn::over(c, 25, 1, 1, 13), bl::DesignError);
    // a run within one month is that month alone
    CHECK(wn::over(c, 25, 1, 3, 3).months.size() == 1);
}

TEST_CASE("winter gives the store month by month and reports one that weakens") {
    testing::Ran r = testing::run({"winter", testing::example("south-lagoon.csv")});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("brine of 28.0 Be stored 1.50 m deep from Nov to Feb\n"));
    CHECK_THAT(r.out, ContainsSubstring("to keep 25.0 Be  store it 1.06 m deep"));
    testing::Ran wet =
        testing::run({"winter", testing::example("monsoon-flats.csv"), "--area", "5ha"});
    CHECK(wet.code == bl::cli::findings);
    CHECK_THAT(wet.out, ContainsSubstring("75000 m3 stored"));
    CHECK_THAT(wet.out, ContainsSubstring("weakened"));
    testing::Ran j = testing::run(
        {"winter", testing::example("south-lagoon.csv"), "--from", "5", "--to", "8", "--json"});
    CHECK(j.code == bl::cli::ok);
    CHECK_THAT(j.out, ContainsSubstring("\"laid_kg_per_m2\": "));
    auto drawn = std::filesystem::temp_directory_path() / "bitternline-winter.svg";
    CHECK(testing::run({"winter", testing::example("monsoon-flats.csv"), "--svg", drawn.string()})
              .code == bl::cli::findings);
    std::ifstream in(drawn);
    std::string svg((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    in.close();
    std::filesystem::remove(drawn);
    CHECK_THAT(svg, ContainsSubstring("<svg"));
    CHECK_THAT(svg, ContainsSubstring("the least to draw it at"));
    CHECK_THAT(svg, ContainsSubstring(">Jul<"));
    // the example's three crystallizers of 9 ha worked 0.25 m deep take 67500 m3 to fill
    testing::Ran sized = testing::run({"winter", testing::example("south-lagoon.csv"), "--works",
                                       testing::example("south-lagoon.ini")});
    CHECK(sized.code == bl::cli::ok);
    CHECK_THAT(sized.out, ContainsSubstring("ha fills its crystallizers once, 67500 m3"));
    CHECK_THAT(sized.out, ContainsSubstring("m3 drawn"));
    testing::Ran sized_json =
        testing::run({"winter", testing::example("south-lagoon.csv"), "--works",
                      testing::example("south-lagoon.ini"), "--json"});
    CHECK_THAT(sized_json.out, ContainsSubstring("\"fill_m3\": 67500.0"));
    CHECK(testing::run({"winter", testing::example("south-lagoon.csv"), "--works",
                        testing::example("south-lagoon.ini"), "--area", "2ha"})
              .code == bl::cli::usage);
    testing::Ran table = testing::run({"winter", testing::example("south-lagoon.csv"), "--csv"});
    CHECK(table.code == bl::cli::ok);
    CHECK_THAT(table.out, StartsWith("month,rain mm,evaporation mm,depth m,Be\nNov,70,17,1.552,"));
    CHECK(table.out.find("drawn") == std::string::npos);
    CHECK(testing::run({"winter", testing::example("south-lagoon.csv"), "--from", "5"}).code ==
          bl::cli::usage);
}
