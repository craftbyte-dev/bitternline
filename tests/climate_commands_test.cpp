#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "run.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::StartsWith;
using testing::example;
using testing::Ran;
using testing::run;

TEST_CASE("climate shows a site's months and its year") {
    Ran r = run({"climate", example("south-lagoon.csv")});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("south lagoon, latitude 37.5, wind measured at 10 m\n\n"
                                 "month  air C  humidity %  wind m/s  sun h  rain mm  pan mm\n"
                                 "Jan     11.5          77       4.6    5.1       62      68\n"));
    CHECK_THAT(r.out,
               ContainsSubstring("year    18.9                                   438    2329\n"));
    Ran j = run({"climate", example("south-lagoon.csv"), "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"annual_rain_mm\": 438.0"));
    CHECK_THAT(j.out, ContainsSubstring("\"sunshine_h\": 11.9"));
}

TEST_CASE("penman over the year, fresh and for a brine") {
    Ran r = run({"penman", example("south-lagoon.csv"), "--strength", "25.7"});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out,
               StartsWith("evaporation at south lagoon; the brine's water activity is 0.726\n"));
    CHECK_THAT(r.out, ContainsSubstring(
                          "month  solar MJ/m2  net MJ/m2  fresh mm/d  fresh mm  brine mm  "
                          "pan x0.7 mm  rain mm  net mm\n"
                          "Jan            8.5        4.2         2.0        61        19           "
                          "48       62     -43\n"));
    CHECK_THAT(r.out, ContainsSubstring(
                          "Jul           27.1       20.7         8.7       270       203          "
                          "264        1     202\n"));
    CHECK_THAT(r.out, ContainsSubstring(
                          "year                                           1795      1154         "
                          "1630      438     716\n"));
}

TEST_CASE("penman as a spreadsheet and a document") {
    Ran c = run({"penman", example("south-lagoon.csv"), "--csv"});
    CHECK_THAT(c.out, StartsWith("month,solar MJ/m2,net MJ/m2,fresh mm/d,fresh mm,pan x0.7 mm,"
                                 "rain mm,net mm\nJan,8.5,4.2,2.0,61,48,62,-1\n"));
    Ran j = run({"penman", example("south-lagoon.csv"), "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"fresh_mm\": 1794.677599"));
    CHECK_THAT(j.out, ContainsSubstring("\"net_mm\": 1356.677599"));
    // a pond with a white salt floor showing through reflects more and dries slower
    Ran white = run({"penman", example("south-lagoon.csv"), "--albedo", "0.2", "--json"});
    CHECK_THAT(white.out, ContainsSubstring("\"albedo\": 0.2"));
    CHECK(white.out != j.out);
}

TEST_CASE("weather commands refuse what they cannot use") {
    CHECK(run({"climate"}).code == bl::cli::usage);
    Ran r = run({"climate", "no-such-site.csv"});
    CHECK(r.code == bl::cli::failed);
    CHECK_THAT(r.err, ContainsSubstring("cannot read no-such-site.csv"));
    CHECK(run({"penman", example("south-lagoon.csv"), "--albedo", "1.5"}).code == bl::cli::usage);
    CHECK(run({"penman", example("south-lagoon.csv"), "--strength", "x"}).code == bl::cli::usage);
}
