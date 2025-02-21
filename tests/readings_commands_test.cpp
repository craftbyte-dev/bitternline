#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "run.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::StartsWith;
using testing::example;
using testing::Ran;
using testing::run;

TEST_CASE("log checks the example readings against the works") {
    Ran r =
        run({"log", example("south-lagoon-readings.csv"), "--works", example("south-lagoon.ini")});
    CHECK(r.code == bl::cli::findings);
    CHECK_THAT(r.out,
               StartsWith("112 readings from 2025-06-01 to 2025-06-14\n\n"
                          "pond  readings  last        read Be  at C  Be at 20 C  rate Be/d  "
                          "works Be\n"
                          "I1          14  2025-06-14      4.1  30.1         4.4      -0.01  "
                          "3.5-5.0\n"));
    CHECK_THAT(r.out,
               ContainsSubstring("P3          14  2025-06-14     13.3  30.6        13.7      "
                                 "-0.56  14.0-20.0\n"));
    CHECK_THAT(r.out, ContainsSubstring(
                          "\nP3: weakening by 0.56 Be a day: look for a leaking gate or seawater "
                          "getting in\n"
                          "C2: reads 30.7 Be, over the 29.0: let its bittern out\n"));
}

TEST_CASE("log on its own, as a document, and over a shorter window") {
    Ran bare = run({"log", example("south-lagoon-readings.csv")});
    // without the works, only the weakening pond is named, and the ponds come by name
    CHECK(bare.code == bl::cli::findings);
    CHECK_THAT(bare.out, ContainsSubstring("\nC1   "));
    CHECK(bare.out.find("let its bittern out") == std::string::npos);
    CHECK(bare.out.find("works Be") != std::string::npos);
    Ran j = run({"log", example("south-lagoon-readings.csv"), "--works",
                 example("south-lagoon.ini"), "--json"});
    CHECK(j.code == bl::cli::findings);
    CHECK_THAT(j.out, ContainsSubstring("\"readings\": 112"));
    CHECK_THAT(j.out, ContainsSubstring("\"pond\": \"P3\""));
    Ran calm = run({"log", example("south-lagoon-readings.csv"), "--falling", "2"});
    CHECK(calm.code == bl::cli::ok);
}

TEST_CASE("log refuses what it cannot read") {
    CHECK(run({"log"}).code == bl::cli::usage);
    CHECK(run({"log", example("south-lagoon-readings.csv"), "--days", "1"}).code == bl::cli::usage);
    CHECK(run({"log", example("south-lagoon-readings.csv"), "--falling", "0"}).code ==
          bl::cli::usage);
    CHECK(run({"log", "no-such-log.csv"}).code == bl::cli::failed);
    CHECK(run({"log", example("south-lagoon.csv")}).code == bl::cli::failed);
}
