#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "run.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::StartsWith;
using testing::example;
using testing::Ran;
using testing::run;

TEST_CASE("harvest a season of the example works") {
    Ran r = run({"harvest", example("south-lagoon.ini")});
    CHECK(r.code == bl::cli::ok);
    CHECK(r.out ==
          "a season at south lagoon saltworks\n\n"
          "laid down    31426 t on 16.0 ha\n"
          "crust        13.0 cm\n"
          "lifted       31426 t\n"
          "left behind  3771 t\n"
          "washed away  1659 t\n"
          "stacked dry  25996 t\n"
          "stacked wet  26800 t at 3 per cent moisture\n"
          "stockpile    21440 m3, 7.5 m high, 274 m of ridge\n");
}

TEST_CASE("harvest a weight of salt on an area, with its own losses") {
    Ran r = run({"harvest", "--salt", "5000", "--area", "4ha", "--loss", "10", "--wash", "5",
                 "--moisture", "4"});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("laid down    5000 t on 4.0 ha\ncrust        8.2 cm\n"));
    CHECK_THAT(r.out, ContainsSubstring("left behind  500 t\nwashed away  225 t\n"
                                        "stacked dry  4275 t\n"));
    CHECK_THAT(r.out, ContainsSubstring("at 4 per cent moisture"));
}

TEST_CASE("the first season's salt goes into the floor") {
    Ran r = run({"harvest", "--salt", "2000", "--area", "4ha", "--first"});
    CHECK_THAT(r.out,
               ContainsSubstring("into the floor  2000 t, 8 cm thick\nlifted          0 t\n"));
    Ran thin = run({"harvest", "--salt", "8000", "--area", "4ha", "--first", "--floor", "5cm"});
    CHECK_THAT(thin.out, ContainsSubstring("into the floor  3031 t, 5 cm thick\n"
                                           "lifted          4969 t\n"));
    Ran j = run({"harvest", "--salt", "2000", "--area", "4ha", "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"crust_mm\": 32.99241175"));
}

TEST_CASE("harvest refuses what it cannot weigh") {
    CHECK(run({"harvest"}).code == bl::cli::usage);
    CHECK(run({"harvest", "--salt", "100"}).code == bl::cli::usage);
    CHECK(run({"harvest", example("south-lagoon.ini"), "--salt", "100"}).code == bl::cli::usage);
    CHECK(run({"harvest", "--salt", "100", "--area", "1", "--loss", "100"}).code == bl::cli::usage);
    CHECK(run({"harvest", "--salt", "100", "--area", "1", "--bulk", "5000"}).code ==
          bl::cli::failed);
}
