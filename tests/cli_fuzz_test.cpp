// Every command is run on words drawn at random from options, numbers, odd values and the example
// files. Whatever it is given it must finish with one of the program's own exit codes, never an
// internal fault.
#include <random>
#include <set>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "run.hpp"

TEST_CASE("every command answers random words with its own exit codes") {
    using testing::example;
    const std::vector<std::string> pool{"--json",
                                        "--csv",
                                        "--at",
                                        "--area",
                                        "--depth",
                                        "--strength",
                                        "--rain",
                                        "--crust",
                                        "--wind",
                                        "--flow",
                                        "--volume",
                                        "--salt",
                                        "--production",
                                        "--marks",
                                        "--years",
                                        "--climate",
                                        "--works",
                                        "--intake",
                                        "--efficiency",
                                        "--albedo",
                                        "--to",
                                        "--from",
                                        "--m2",
                                        "--sill",
                                        "--gate",
                                        "--need",
                                        "--mass",
                                        "--distance",
                                        "--cargo",
                                        "--rate",
                                        "--terms",
                                        "--demurrage",
                                        "--speed",
                                        "--length",
                                        "--lift",
                                        "--width",
                                        "--step",
                                        "--lined",
                                        "0.8",
                                        "2m2",
                                        "5000t",
                                        "20km",
                                        "25",
                                        "25.7",
                                        "0",
                                        "-1",
                                        "1e300",
                                        "nan",
                                        "inf",
                                        "3.5Be",
                                        "1.2sg",
                                        "300g/L",
                                        "12ha",
                                        "40cm",
                                        "15",
                                        "x",
                                        "",
                                        "--",
                                        "-",
                                        "2025-06-01",
                                        "26:100",
                                        "7,12,18",
                                        "25.7-29",
                                        example("south-lagoon.csv"),
                                        example("south-lagoon.ini"),
                                        example("delta-flats.ini"),
                                        example("south-lagoon-readings.csv"),
                                        example("south-lagoon-rain.csv"),
                                        example("south-lagoon-levels.csv"),
                                        example("c1-survey.csv"),
                                        "no-such-file.ini"};
    // the day by day commands are slow on a good works file and are run elsewhere
    const std::set<std::string> slow{"simulate", "budget", "forecast", "report", "sensitivity"};
    std::mt19937 g(4482);
    std::uniform_int_distribution<std::size_t> pick(0, pool.size() - 1);
    std::uniform_int_distribution<int> count(0, 6);
    for (const std::string& name : bl::cli::all_commands()) {
        if (slow.count(name)) {
            continue;
        }
        for (int i = 0; i < 150; ++i) {
            std::vector<std::string> words{name};
            int n = count(g);
            for (int k = 0; k < n; ++k) {
                words.push_back(pool[pick(g)]);
            }
            testing::Ran r = testing::run(words);
            INFO(name << " with " << words.size() - 1 << " words: " << r.err);
            CHECK(r.code >= bl::cli::ok);
            CHECK(r.code <= bl::cli::findings);
        }
    }
}
