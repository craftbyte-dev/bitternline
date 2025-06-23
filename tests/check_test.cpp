#include "bitternline/check.hpp"

#include <filesystem>
#include <fstream>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "run.hpp"

using Catch::Matchers::ContainsSubstring;
namespace ck = bl::check;
namespace wk = bl::works;

namespace {

std::string pond(const std::string& name, const std::string& stage, double ha, double depth,
                 double in, double out, const std::string& feeds, const std::string& more = "") {
    return "[pond " + name + "]\nstage = " + stage + "\narea = " + std::to_string(ha) +
           "\ndepth = " + std::to_string(depth) + "\nin = " + std::to_string(in) +
           "\nout = " + std::to_string(out) + (feeds.empty() ? "" : "\nfeeds = " + feeds) + "\n" +
           more;
}

bool says(const std::vector<ck::Finding>& found, const std::string& pond, const std::string& part) {
    for (const ck::Finding& f : found) {
        if (f.pond == pond && f.message.find(part) != std::string::npos) {
            return true;
        }
    }
    return false;
}

}  // namespace

TEST_CASE("the example works is sound") {
    wk::Works w = wk::load(testing::example("south-lagoon.ini"));
    CHECK(ck::review(w).empty());
}

TEST_CASE("a works with every fault named") {
    wk::Works w = wk::parse(pond("A", "concentrator", 100, 2, 3.5, 26.5, "K") +
                            pond("K", "crystallizer", 1, 0.6, 26.5, 31, "B", "seepage = 4mm\n") +
                            pond("B", "bittern", 1, 0.5, 31, 33, "Z") +
                            pond("Z", "concentrator", 1, 0.5, 33, 34, ""));
    auto found = ck::review(w);
    CHECK(says(found, "A", "lays salt nobody harvests"));
    CHECK(says(found, "A", "m deep"));
    CHECK(says(found, "K", "fouls the salt"));
    CHECK(says(found, "K", "60 cm deep"));
    CHECK(says(found, "K", "4.0 mm a day"));
    CHECK(says(found, "B", "from a later stage"));
    CHECK(says(found, "", "crystallizers are 1.0 per cent"));
}

TEST_CASE("weak brine fed to a crystallizer, and a works with none") {
    wk::Works weak = wk::parse(pond("A", "concentrator", 30, 0.5, 3.5, 20, "K") +
                               pond("K", "crystallizer", 3, 0.25, 20, 28, ""));
    CHECK(says(ck::review(weak), "K", "gypsum comes down with its salt"));
    wk::Works none = wk::parse(pond("A", "concentrator", 30, 0.5, 3.5, 20, ""));
    CHECK(says(ck::review(none), "", "no crystallizer"));
}

TEST_CASE("ponds nobody feeds, an idle bittern pond and a shallow concentrator") {
    wk::Works w = wk::parse(pond("A", "concentrator", 30, 0.1, 3.5, 12, "B") +
                            pond("B", "concentrator", 10, 0.4, 12, 25, "K") +
                            pond("K", "crystallizer", 3, 0.25, 25, 29, "") +
                            pond("M", "concentrator", 5, 0.4, 18, 24, "") +
                            pond("Z", "bittern", 2, 0.5, 29, 33, ""));
    auto found = ck::review(w);
    CHECK(says(found, "A", "a week of strong sun can dry it out"));
    CHECK(says(found, "M", "no pond feeds it"));
    CHECK(says(found, "Z", "no crystallizer lets its bittern into"));
    CHECK(says(found, "", "while a bittern pond stands idle"));
    CHECK_FALSE(says(found, "A", "no pond feeds it"));
}

TEST_CASE("floors given for some ponds only, and crystallizers of uneven size") {
    wk::Works w = wk::parse(pond("A", "concentrator", 30, 0.5, 3.5, 25, "K1, K2", "floor = 1\n") +
                            pond("K1", "crystallizer", 4, 0.25, 25, 29, "", "floor = 0.5\n") +
                            pond("K2", "crystallizer", 1.5, 0.25, 25, 29, ""));
    auto found = ck::review(w);
    CHECK(says(found, "K2", "gives no floor height, where 2 other ponds do"));
    CHECK(says(found, "K2", "fills and drains out of step"));
    CHECK_FALSE(says(found, "K1", "out of step"));
}

TEST_CASE("check names the faults and exits with findings") {
    testing::Ran r = testing::run({"check", testing::example("south-lagoon.ini")});
    CHECK(r.code == bl::cli::ok);
    CHECK(r.out == "south lagoon saltworks: nothing to look at\n");
}

TEST_CASE("check of a faulty works, as text and as a document") {
    auto path = std::filesystem::temp_directory_path() / "bitternline-faulty.ini";
    std::ofstream(path, std::ios::binary) << "[works]\nname = faulty flats\n"
                                          << pond("A", "concentrator", 30, 0.5, 3.5, 20, "K")
                                          << pond("K", "crystallizer", 3, 0.25, 20, 31, "");
    testing::Ran r = testing::run({"check", path.string()});
    CHECK(r.code == bl::cli::findings);
    CHECK_THAT(r.out, Catch::Matchers::StartsWith("faulty flats:\n  pond K takes brine in at 20.0 "
                                                  "Be, well short of the 25.4 Be"));
    CHECK_THAT(r.out, ContainsSubstring("  pond K lets its bittern out at 31.0 Be, past 30 Be"));
    testing::Ran j = testing::run({"check", path.string(), "--json"});
    CHECK(j.code == bl::cli::findings);
    CHECK_THAT(j.out, ContainsSubstring("\"pond\": \"K\""));
    std::filesystem::remove(path);
    CHECK(testing::run({"check"}).code == bl::cli::usage);
}

TEST_CASE("what the climate adds to the review") {
    wk::Works w = wk::load(testing::example("south-lagoon.ini"));
    auto here = ck::review(w, bl::climate::load(w.climate));
    // the example's leaking intake holds it back, and its small bittern pond spills
    CHECK(says(here, "I1", "holds the whole works back"));
    CHECK(says(here, "", "the rest spills to the sea"));
    auto monsoon = ck::review(w, bl::climate::load(testing::example("monsoon-flats.csv")));
    CHECK(says(monsoon, "C1", "dries less than the rain wets it"));
    testing::Ran r = testing::run({"check", testing::example("south-lagoon.ini"), "--weather"});
    CHECK(r.code == bl::cli::findings);
    CHECK_THAT(r.out, ContainsSubstring("pond I1 holds the whole works back"));
    testing::Ran plain = testing::run({"check", testing::example("south-lagoon.ini")});
    CHECK(plain.code == bl::cli::ok);
}

TEST_CASE("a tidal gate too small for the works") {
    wk::Works w = wk::load(testing::example("delta-flats.ini"));
    bl::climate::Climate c = bl::climate::load(w.climate);
    REQUIRE(w.gate.has_value());
    // with no floor given the intake is held at the sill
    CHECK(ck::intake_level(w) == w.gate->sill);
    CHECK_FALSE(says(ck::review(w, c), "", "tidal gate"));
    w.gate->area = 0.1;
    CHECK(says(ck::review(w, c), "", "the tidal gate lets in"));
    // an opening between enough on the mean day and enough at neaps
    w.gate->area = 0.135;
    CHECK(says(ck::review(w, c), "", "at neaps the tidal gate"));
    // an intake pond with a floor is held at its floor and depth
    w.ponds[0].floor = 0.2;
    CHECK(ck::intake_level(w) > 1.0);
    CHECK(says(ck::review(w, c), "", "the tidal gate lets in 0 m3"));
}

TEST_CASE("tide of a works file sizes its gate for the seawater it takes") {
    testing::Ran r = testing::run({"tide", testing::example("delta-flats.ini")});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, ContainsSubstring("K1 0.10 m"));
    CHECK_THAT(r.out, ContainsSubstring("to let in   16416 m3 every day"));
    CHECK(testing::run({"tide", testing::example("delta-flats.ini"), "--gate", "0.1m2"}).code ==
          bl::cli::findings);
    CHECK(testing::run({"tide", testing::example("delta-flats.ini"), "--m2", "1"}).code ==
          bl::cli::usage);
    CHECK(testing::run({"tide", testing::example("south-lagoon.ini")}).code == bl::cli::failed);
}
