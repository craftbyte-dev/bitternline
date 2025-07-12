#include <filesystem>
#include <fstream>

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

TEST_CASE("compare three sites for making salt") {
    Ran r = run({"compare", example("south-lagoon.csv"), example("monsoon-flats.csv"),
                 example("delta-flats.csv")});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("sites for 10000 t of salt a year; the brine net is for a "
                                 "crystallizer at 27 Be, and store m\nis the depth that keeps "
                                 "28 Be brine at 25 Be through the wet months\n\n"));
    CHECK_THAT(r.out, ContainsSubstring("south lagoon       438      1795           627  Feb-Nov  "
                                        "1.06     53.8                   5.2   186.0\n"));
    // the monsoon's rain outweighs what the sun takes from a crystallizer over the year, but a
    // deep store still carries brine through its wet months
    CHECK_THAT(r.out, ContainsSubstring("monsoon flats     1466      2291           -67  Oct-May  "
                                        "6.62     none\n"));
    // a site dry the year round needs no store
    CHECK_THAT(r.out, ContainsSubstring("delta flats         33      2902          2024  Jan-Dec  "
                                        "none     23.3"));
    CHECK_THAT(r.out, ContainsSubstring("delta flats         33      2902          2024  Jan-Dec"));
    Ran j = run({"compare", example("south-lagoon.csv"), example("delta-flats.csv"), "--production",
                 "60kt", "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"production_t\": 60000.0"));
    CHECK_THAT(j.out, ContainsSubstring("\"site\": \"delta flats\""));
    CHECK_THAT(j.out, ContainsSubstring("\"store_m\": 1.06"));
    CHECK(run({"compare", example("south-lagoon.csv")}).code == bl::cli::usage);
}

TEST_CASE("the delta works, its weak intake and its larger first ponds") {
    Ran r = run({"capacity", example("delta-flats.ini")});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, ContainsSubstring("salt       67940 t a year, 11.34 kg a m3\n"
                                        "held back  between 2.2 and 3.4 Be\n"));
    CHECK(run({"check", example("delta-flats.ini")}).code == bl::cli::ok);
}

TEST_CASE("design and capacity draw their stages and ponds") {
    auto dpath = (std::filesystem::temp_directory_path() / "bitternline-design.svg").string();
    Ran d = run({"design", example("south-lagoon.csv"), "--production", "40000", "--svg", dpath});
    CHECK(d.code == bl::cli::ok);
    std::ifstream din(dpath);
    std::string ds((std::istreambuf_iterator<char>(din)), std::istreambuf_iterator<char>());
    CHECK_THAT(ds, ContainsSubstring("the area each stage needs for 40000 t a year"));
    CHECK_THAT(ds, ContainsSubstring(">26-29 Be</text>"));
    din.close();
    std::filesystem::remove(dpath);
    auto cpath = (std::filesystem::temp_directory_path() / "bitternline-capacity.svg").string();
    Ran c = run({"capacity", example("south-lagoon.ini"), "--svg", cpath});
    CHECK(c.code == bl::cli::ok);
    std::ifstream cin(cpath);
    std::string cs((std::istreambuf_iterator<char>(cin)), std::istreambuf_iterator<char>());
    CHECK_THAT(cs, ContainsSubstring(">could serve</text>"));
    CHECK_THAT(cs, ContainsSubstring(">B1</text>"));
    cin.close();
    std::filesystem::remove(cpath);
}

TEST_CASE("design with stages that share the water evenly") {
    Ran r = run(
        {"design", example("south-lagoon.csv"), "--production", "40000", "--stages", "3", "--csv"});
    CHECK(r.code == bl::cli::ok);
    // three concentrator stages and the crystallizers
    std::size_t rows = 0;
    for (char ch : r.out) {
        rows += ch == '\n' ? 1 : 0;
    }
    CHECK(rows == 6);
    CHECK(run({"design", example("south-lagoon.csv"), "--production", "40000", "--stages", "3",
               "--marks", "10"})
              .code == bl::cli::usage);
    CHECK(run({"design", example("south-lagoon.csv"), "--production", "40000", "--stages", "0"})
              .code == bl::cli::usage);
}
