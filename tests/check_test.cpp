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
