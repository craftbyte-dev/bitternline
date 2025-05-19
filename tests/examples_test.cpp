// Every file in the examples folder is read the way its kind is read, so an example that drifts
// from the program fails here before it misleads anyone.
#include <filesystem>
#include <set>
#include <string>

#include <catch2/catch_test_macros.hpp>

#include "bitternline/climate.hpp"
#include "bitternline/readings.hpp"
#include "bitternline/works.hpp"
#include "run.hpp"

namespace fs = std::filesystem;

TEST_CASE("every example climate and works file reads") {
    std::set<std::string> climates;
    std::set<std::string> works;
    for (const fs::directory_entry& e : fs::directory_iterator(BITTERNLINE_EXAMPLES)) {
        std::string name = e.path().filename().string();
        INFO(name);
        if (e.path().extension() == ".ini") {
            bl::works::Works w = bl::works::load(e.path().string());
            CHECK_FALSE(w.ponds.empty());
            REQUIRE_FALSE(w.climate.empty());
            // compare file names, as MSVC joins a folder and a file with a backslash
            climates.insert(fs::path(w.climate).filename().string());
            works.insert(name);
            CHECK(bl::climate::load(w.climate).months.size() == 12);
        }
    }
    CHECK(works.count("south-lagoon.ini") == 1);
    CHECK(climates.count("south-lagoon.csv") == 1);
}

TEST_CASE("every example climate table reads") {
    int read = 0;
    for (const fs::directory_entry& e : fs::directory_iterator(BITTERNLINE_EXAMPLES)) {
        std::string name = e.path().filename().string();
        // logs of readings and records of rain are read by their own commands; every other
        // table is a climate
        if (e.path().extension() != ".csv" || name.find("-readings") != std::string::npos ||
            name.find("-rain") != std::string::npos || name.find("-levels") != std::string::npos ||
            name.find("-survey") != std::string::npos) {
            continue;
        }
        INFO(name);
        bl::climate::Climate c = bl::climate::load(e.path().string());
        CHECK(c.annual_rain() >= 0);
        CHECK_FALSE(c.site.empty());
        ++read;
    }
    CHECK(read >= 1);
}

TEST_CASE("every example log of readings reads") {
    int read = 0;
    for (const fs::directory_entry& e : fs::directory_iterator(BITTERNLINE_EXAMPLES)) {
        std::string name = e.path().filename().string();
        if (name.find("-readings.csv") == std::string::npos) {
            continue;
        }
        INFO(name);
        CHECK_FALSE(bl::readings::load(e.path().string()).empty());
        ++read;
    }
    CHECK(read >= 1);
}

TEST_CASE("every example works runs through the commands that take one") {
    for (const fs::directory_entry& e : fs::directory_iterator(BITTERNLINE_EXAMPLES)) {
        if (e.path().extension() != ".ini") {
            continue;
        }
        std::string path = e.path().string();
        INFO(path);
        CHECK(testing::run({"ponds", path}).code == bl::cli::ok);
        int code = testing::run({"capacity", path, "--json"}).code;
        CHECK((code == bl::cli::ok || code == bl::cli::findings));
        CHECK(testing::run({"harvest", path, "--json"}).code == bl::cli::ok);
    }
}
