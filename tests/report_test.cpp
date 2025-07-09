#include "bitternline/report.hpp"

#include <filesystem>
#include <fstream>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "run.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::StartsWith;

TEST_CASE("the example works written up") {
    bl::works::Works w = bl::works::load(testing::example("south-lagoon.ini"));
    bl::climate::Climate c = bl::climate::load(w.climate);
    std::string md = bl::report::markdown(w, c);
    CHECK_THAT(md, StartsWith("# south lagoon saltworks\n\nOn the weather of south lagoon, "
                              "latitude 37.5, with 438 mm of rain a year.\n"));
    CHECK_THAT(md,
               ContainsSubstring("| pond | stage | area ha | depth m | in Be | out Be | feeds |\n"
                                 "|---|---|---|---|---|---|---|\n"
                                 "| I1 | intake | 60.0 | 0.80 | 3.5 | 5.0 | P1 |\n"));
    CHECK_THAT(md, ContainsSubstring("## Review\n\nNothing to look at.\n"));
    CHECK_THAT(md, ContainsSubstring("- Salt: 33665 t a year, 19.29 kg a cubic metre of "
                                     "seawater.\n"));
    CHECK_THAT(md, ContainsSubstring("## A season's harvest\n\n- A crust of 8.2 cm on 27.0 ha"));
    CHECK_THAT(md, ContainsSubstring("| year | "));
    CHECK_THAT(md, ContainsSubstring("## Running it\n\n| cost | a year | a tonne |\n"));
    CHECK_THAT(md, ContainsSubstring("## Building it\n\n- 8.4 km of dikes, "));
    CHECK_THAT(md, ContainsSubstring("transfers run down by gravity and 4 are pumped.\n"));
    CHECK_THAT(md, ContainsSubstring("days to lift the crop.\n"));
    CHECK_THAT(md, ContainsSubstring("t of carbon dioxide into the air a year"));
    CHECK_THAT(md, ContainsSubstring("## Besides the salt\n\n- gypsum: "));
    // seepage moves this works' crop most, either way
    CHECK_THAT(md, ContainsSubstring("## What moves the crop most\n\n- "));
    CHECK_THAT(md, ContainsSubstring("- no seepage: +46 per cent\n"));
    CHECK_THAT(md, ContainsSubstring("- twice the seepage: -46 per cent\n"));
}

TEST_CASE("the tidal gate and growing the works written up") {
    bl::works::Works w = bl::works::load(testing::example("delta-flats.ini"));
    std::string md = bl::report::markdown(w, bl::climate::load(w.climate));
    CHECK_THAT(md, ContainsSubstring("- The tidal gate, 0.50 m2 over a sill at -0.40 m, is open "));
    CHECK_THAT(md, ContainsSubstring("against the 16416 m3 a day the works takes.\n"));
    CHECK_THAT(md, ContainsSubstring("## Growing it\n\nTo make half again as much salt, "));
    bl::works::Works lagoon = bl::works::load(testing::example("south-lagoon.ini"));
    std::string plain = bl::report::markdown(lagoon, bl::climate::load(lagoon.climate));
    CHECK_THAT(plain, !ContainsSubstring("tidal gate"));
    CHECK_THAT(plain, ContainsSubstring("enlarge I1 by "));
    CHECK_THAT(plain, ContainsSubstring("## Over the wet months\n\nBrine of 28 Be stored 1.5 m "
                                        "deep from Nov to Feb is drawn at 25.7 Be; to draw it at "
                                        "25 Be, store it 1.06 m deep.\n"));
    // the example leaks, so lining a pond makes more; delta flats has no seepage given
    CHECK_THAT(plain, ContainsSubstring("\nLining "));
    CHECK_THAT(md, !ContainsSubstring("\nLining "));
}

TEST_CASE("report prints or writes the document") {
    testing::Ran r = testing::run({"report", testing::example("south-lagoon.ini")});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("# south lagoon saltworks\n"));
    auto path = (std::filesystem::temp_directory_path() / "bitternline-report.md").string();
    testing::Ran w = testing::run({"report", testing::example("south-lagoon.ini"), "--out", path});
    CHECK(w.code == bl::cli::ok);
    CHECK(w.out.empty());
    std::ifstream in(path);
    std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    CHECK(text == r.out);
    in.close();
    std::filesystem::remove(path);
    CHECK(testing::run({"report"}).code == bl::cli::usage);
}
