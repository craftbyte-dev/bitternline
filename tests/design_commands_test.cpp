#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "run.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::StartsWith;
using testing::example;
using testing::Ran;
using testing::run;

TEST_CASE("design lays out a works for a year's salt") {
    Ran r = run({"design", example("south-lagoon.csv"), "--production", "40000"});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("40000 t of salt a year at south lagoon\n\n"));
    CHECK_THAT(r.out, ContainsSubstring(
                          "concentrator      3.5    7.0            0.514           0.970          "
                          "      1298    103.7     48.2\n"));
    CHECK_THAT(r.out, ContainsSubstring(
                          "crystallizer     25.7   29.0            0.047           0.688          "
                          "       601     20.6      9.6\n"));
    CHECK_THAT(r.out, ContainsSubstring(
                          "total                                                                 "
                          "               215.0    100.0\n"));
    CHECK_THAT(r.out,
               ContainsSubstring(
                   "salt             15.29 kg a m3 of seawater, 186.0 t a hectare of ponds\n"));
    CHECK_THAT(r.out, ContainsSubstring("they leave out dikes and channels, seepage and salt lost "
                                        "at harvest.\n"));
}

TEST_CASE("design with its own marks and crystallizer window") {
    Ran r = run({"design", example("south-lagoon.csv"), "--production", "40kt", "--marks", "10,20",
                 "--crystallize", "26-30", "--csv"});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("stage,from Be,to Be,water off m3/m3,water activity,net "
                                 "evaporation mm,area ha,share %\nconcentrator,3.5,10.0,"));
    CHECK_THAT(r.out, ContainsSubstring("\ncrystallizer,26.0,30.0,"));
    Ran none = run({"design", example("south-lagoon.csv"), "--production", "1000", "--marks",
                    "none", "--json"});
    CHECK_THAT(none.out, ContainsSubstring("\"from_baume\": 25.7"));
    CHECK_THAT(none.out, ContainsSubstring("\"kind\": \"design\""));
    CHECK_THAT(none.out, ContainsSubstring("\"production_t\": 1000.0"));
}

TEST_CASE("design with seepage through the floors and land for the dikes") {
    Ran r = run({"design", example("south-lagoon.csv"), "--production", "40000", "--seepage",
                 "1mm/d", "--dikes", "15"});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, ContainsSubstring("seeps away       the salts of 5.41 million m3 of seawater "
                                        "a year\n"
                                        "land             527.0 ha with its dikes and channels\n"));
    CHECK_THAT(r.out, ContainsSubstring("they leave out salt lost at harvest.\n"));
    Ran j = run({"design", example("south-lagoon.csv"), "--production", "40000", "--seepage", "1",
                 "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"seeped_m3\": 54"));
    CHECK(run({"design", example("south-lagoon.csv"), "--production", "40000", "--seepage", "lots"})
              .code == bl::cli::usage);
    CHECK(run({"design", example("south-lagoon.csv"), "--production", "40000", "--dikes", "200"})
              .code == bl::cli::usage);
}

TEST_CASE("design refuses what it cannot lay out") {
    CHECK(run({"design", example("south-lagoon.csv")}).code == bl::cli::usage);
    CHECK(run({"design", example("south-lagoon.csv"), "--production", "40000", "--marks", "7,x"})
              .code == bl::cli::usage);
    CHECK(
        run({"design", example("south-lagoon.csv"), "--production", "40000", "--crystallize", "26"})
            .code == bl::cli::usage);
    CHECK(run({"design", example("south-lagoon.csv"), "--production", "40000", "--albedo", "2"})
              .code == bl::cli::usage);
    Ran r =
        run({"design", example("south-lagoon.csv"), "--production", "40000", "--marks", "12,7"});
    CHECK(r.code == bl::cli::failed);
    CHECK_THAT(r.err, ContainsSubstring("7.0 comes after 12.0"));
}
