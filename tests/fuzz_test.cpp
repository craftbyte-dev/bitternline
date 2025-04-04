// Every reader is fed text made at random and text broken from good files. Each must either read
// it or say what is wrong with an InputError; nothing else may come out of it.
#include <random>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "bitternline/brine.hpp"
#include "bitternline/climate.hpp"
#include "bitternline/csv.hpp"
#include "bitternline/date.hpp"
#include "bitternline/error.hpp"
#include "bitternline/ini.hpp"
#include "bitternline/readings.hpp"
#include "bitternline/risk.hpp"
#include "bitternline/units.hpp"
#include "bitternline/works.hpp"

namespace {

// runs a reader on a text and reports anything but a clean read or an InputError
template <typename F>
bool reads_or_refuses(F&& reader, const std::string& text) {
    try {
        reader(text);
        return true;
    } catch (const bl::InputError&) {
        return true;
    } catch (const std::exception& e) {
        UNSCOPED_INFO("threw " << e.what() << " on " << text);
        return false;
    }
}

std::string random_text(std::mt19937& g, std::size_t size) {
    const std::string pieces[] = {",",
                                  "\n",
                                  "=",
                                  "[",
                                  "]",
                                  "#",
                                  ";",
                                  "\"",
                                  " ",
                                  "-",
                                  ".",
                                  "e",
                                  "1",
                                  "9",
                                  "0",
                                  "Be",
                                  "sg",
                                  "ha",
                                  "mm",
                                  "pond",
                                  "month",
                                  "\r",
                                  "\xEF\xBB\xBF",
                                  "nan",
                                  "inf",
                                  "%",
                                  "\t",
                                  "2025",
                                  "x"};
    std::uniform_int_distribution<std::size_t> pick(0, std::size(pieces) - 1);
    std::string out;
    for (std::size_t i = 0; i < size; ++i) {
        out += pieces[pick(g)];
    }
    return out;
}

// a good text with one stretch cut out or doubled
std::string broken(std::mt19937& g, const std::string& good) {
    std::uniform_int_distribution<std::size_t> at(0, good.size() - 1);
    std::size_t a = at(g);
    std::size_t b = std::min(good.size(), a + at(g) % 12);
    std::string out = good;
    if (g() % 2) {
        out.erase(a, b - a);
    } else {
        out.insert(b, good.substr(a, b - a));
    }
    return out;
}

const std::string works_text =
    "[works]\nname = flats\nintake = 3.5\nproduction = 1000t\n"
    "[pond A]\nstage = concentrator\narea = 10 ha\ndepth = 0.5\nin = 3.5\nout = 25\nfeeds = K\n"
    "[pond K]\nstage = crystallizer\narea = 1 ha\ndepth = 0.25\nin = 25\nout = 29\n";

const std::string climate_text =
    "# latitude: 30\nmonth,temperature c,humidity %,wind m/s,sunshine h,rain mm\n"
    "1,20,60,3,8,10\n2,20,60,3,8,10\n3,20,60,3,8,10\n4,20,60,3,8,10\n5,20,60,3,8,10\n"
    "6,20,60,3,8,10\n7,20,60,3,8,10\n8,20,60,3,8,10\n9,20,60,3,8,10\n10,20,60,3,8,10\n"
    "11,20,60,3,8,10\n12,20,60,3,8,10\n";

const std::string log_text =
    "date,pond,reading,temperature c\n2025-06-01,A,10.0,24\n2025-06-02,A,1.08sg,25\n";

}  // namespace

TEST_CASE("the readers take random text without falling over") {
    std::mt19937 g(4471);
    for (int i = 0; i < 400; ++i) {
        std::string t = random_text(g, 1 + static_cast<std::size_t>(i % 40));
        CHECK(reads_or_refuses([](const std::string& s) { bl::csv::parse(s); }, t));
        CHECK(reads_or_refuses([](const std::string& s) { bl::ini::parse(s); }, t));
        CHECK(reads_or_refuses([](const std::string& s) { bl::works::parse(s); }, t));
        CHECK(reads_or_refuses([](const std::string& s) { bl::climate::parse(s); }, t));
        CHECK(reads_or_refuses([](const std::string& s) { bl::readings::parse(s); }, t));
        CHECK(reads_or_refuses([](const std::string& s) { bl::risk::parse(s); }, t));
    }
}

TEST_CASE("the readers take broken good files without falling over") {
    std::mt19937 g(4472);
    for (int i = 0; i < 300; ++i) {
        CHECK(reads_or_refuses([](const std::string& s) { bl::works::parse(s); },
                               broken(g, works_text)));
        CHECK(reads_or_refuses([](const std::string& s) { bl::climate::parse(s); },
                               broken(g, climate_text)));
        CHECK(reads_or_refuses([](const std::string& s) { bl::readings::parse(s); },
                               broken(g, log_text)));
    }
}

TEST_CASE("words read as quantities, strengths and dates without falling over") {
    std::mt19937 g(4473);
    for (int i = 0; i < 500; ++i) {
        std::string t = random_text(g, 1 + static_cast<std::size_t>(i % 6));
        CHECK(reads_or_refuses([](const std::string& s) { bl::brine::parse_strength(s); }, t));
        CHECK(reads_or_refuses([](const std::string& s) { bl::brine::parse_reading(s); }, t));
        CHECK(reads_or_refuses([](const std::string& s) { bl::date::parse(s); }, t));
        CHECK(reads_or_refuses(
            [](const std::string& s) { bl::units::parse(s, bl::units::Kind::area); }, t));
    }
}
