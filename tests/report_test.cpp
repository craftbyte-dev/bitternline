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
