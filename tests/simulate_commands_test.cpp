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

namespace {

// a works whose concentrators make more brine than its two small crystallizers take
std::string crowded_works() {
    auto path = std::filesystem::temp_directory_path() / "bitternline-crowded.ini";
    std::ofstream(path, std::ios::binary)
        << "[works]\nclimate = " << example("south-lagoon.csv") << "\nintake = 3.5\n"
        << "[pond A]\nstage = concentrator\narea = 40\ndepth = 0.5\nin = 3.5\nout = 12\n"
           "feeds = B\n"
        << "[pond B]\nstage = concentrator\narea = 12\ndepth = 0.4\nin = 12\nout = 25.8\n"
           "feeds = K\n"
        << "[pond K]\nstage = crystallizer\narea = 1\ndepth = 0.25\nin = 25.8\nout = 29\n";
    return path.string();
}

}  // namespace

TEST_CASE("simulate a year of the example works") {
    Ran r = run({"simulate", example("south-lagoon.ini"), "--years", "1"});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("south lagoon saltworks on the weather of south lagoon, year 1 "
                                 "of 1\n\n"
                                 "month  intake m3  rain m3  evaporated m3  seeped m3  bittern m3  "
                                 "salt t  stray salt t\n"));
    CHECK_THAT(r.out, ContainsSubstring(
                          "Jul       679433     2380         591196      40300       28270   "
                          "12909             0\n"));
    CHECK_THAT(r.out, ContainsSubstring(
                          "year     3388030  1042440        3766056     474500       95716   "
                          "46062             0\n"));
    CHECK_THAT(r.out, ContainsSubstring("\nmonth   I1   P1    P2    P3    P4    C1    C2    C3    "
                                        "B1\n"));
    CHECK_THAT(r.out, Catch::Matchers::EndsWith("\n"));
    CHECK(r.out.find("finding:") == std::string::npos);
}

TEST_CASE("simulate as a spreadsheet and a document") {
    Ran c = run({"simulate", example("south-lagoon.ini"), "--years", "1", "--csv"});
    CHECK_THAT(c.out, StartsWith("month,intake m3,rain m3,evaporated m3,seeped m3,bittern m3,"
                                 "salt t,stray salt t\nJan,37064,"));
    CHECK_THAT(c.out, ContainsSubstring("\nyear,3388030,1042440,3766056,474500,95716,46062,0\n"));
    Ran j = run({"simulate", example("south-lagoon.ini"), "--years", "1", "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"kind\": \"simulation\""));
    CHECK_THAT(j.out, ContainsSubstring("\"findings\": []"));
    CHECK_THAT(j.out, ContainsSubstring("\"baume\": {\n        \"I1\": "));
}

TEST_CASE("simulate gives each pond's brine temperature, or the air's") {
    Ran heated = run({"simulate", example("south-lagoon.ini"), "--years", "1", "--json"});
    CHECK_THAT(heated.out, ContainsSubstring("\"heat_balance\": true"));
    CHECK_THAT(heated.out, ContainsSubstring("\"brine_c\": {\n        \"I1\": "));
    Ran air = run({"simulate", example("south-lagoon.ini"), "--years", "1", "--air", "--json"});
    CHECK_THAT(air.out, ContainsSubstring("\"heat_balance\": false"));
    // in July the air is 27.1 C, so its brine is taken at 29.1
    CHECK_THAT(air.out, ContainsSubstring("\"I1\": 29.1"));
    CHECK(air.out != heated.out);
}

TEST_CASE("simulate pond by pond at the year's end") {
    Ran r = run({"simulate", example("south-lagoon.ini"), "--years", "1", "--ponds"});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, ContainsSubstring("\neach pond at the year's end\n\n"
                                        "pond    Be  depth m  seeped m3  brine C\n"));
    // the intake and the first concentrator leak a millimetre a day for the year
    CHECK_THAT(r.out, ContainsSubstring("I1     4."));
    CHECK_THAT(r.out, ContainsSubstring("  219000  "));
    CHECK_THAT(r.out, ContainsSubstring("  255500  "));
    Ran j = run({"simulate", example("south-lagoon.ini"), "--years", "1", "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"seeped_m3\": {\n    \"I1\": 219000.0"));
}

TEST_CASE("simulate finds salt coming down before the crystallizers") {
    std::string path = crowded_works();
    Ran r = run({"simulate", path, "--years", "1"});
    CHECK(r.code == bl::cli::findings);
    CHECK_THAT(r.out, ContainsSubstring("finding: "));
    CHECK_THAT(r.out, ContainsSubstring("came down before the crystallizers"));
    Ran j = run({"simulate", path, "--years", "1", "--json"});
    CHECK(j.code == bl::cli::findings);
    CHECK_THAT(j.out, ContainsSubstring("the concentrators make more brine than the crystallizers "
                                        "take"));
    std::filesystem::remove(path);
}

TEST_CASE("simulate refuses runs it cannot make") {
    CHECK(run({"simulate"}).code == bl::cli::usage);
    CHECK(run({"simulate", example("south-lagoon.ini"), "--years", "0"}).code == bl::cli::usage);
    CHECK(run({"simulate", example("south-lagoon.ini"), "--years", "1.5"}).code == bl::cli::usage);
    CHECK(run({"simulate", "nowhere.ini"}).code == bl::cli::failed);
}

TEST_CASE("simulate draws each pond's strength through the year") {
    auto path = (std::filesystem::temp_directory_path() / "bitternline-year.svg").string();
    Ran r = run({"simulate", example("south-lagoon.ini"), "--years", "1", "--svg", path});
    CHECK(r.code == bl::cli::ok);
    std::ifstream in(path);
    std::string drawing((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    CHECK_THAT(drawing, ContainsSubstring(">B1</text>"));
    CHECK_THAT(drawing, ContainsSubstring(">Jul</text>"));
    std::size_t lines = 0;
    for (std::size_t at = drawing.find("<polyline"); at != std::string::npos;
         at = drawing.find("<polyline", at + 1)) {
        ++lines;
    }
    CHECK(lines == 9);
    in.close();
    std::filesystem::remove(path);
}

TEST_CASE("budget closes the year's salt and nearly its water") {
    Ran r = run({"budget", example("south-lagoon.ini")});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("south lagoon saltworks, a year from ponds full of their brine\n\n"
                                 "water                in m3   out m3\n"
                                 "seawater taken in  3388030\n"));
    CHECK_THAT(r.out, ContainsSubstring("laid in the crystallizers       46062\n"
                                        "laid before them                    0\n"
                                        "laid in the bittern ponds        4672\n"));
    CHECK_THAT(r.out, ContainsSubstring("salt unclosed   0.000 t\n"));
    Ran j = run({"budget", example("south-lagoon.ini"), "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"crop_t\": 46062.3818"));
    CHECK(run({"budget"}).code == bl::cli::usage);
}

TEST_CASE("simulate through a short record of rain") {
    // the first three years of the example's record
    std::ifstream in(example("south-lagoon-rain.csv"));
    std::string line;
    std::string head;
    std::getline(in, head);
    std::getline(in, head);
    std::string text = head + "\n";
    while (std::getline(in, line)) {
        if (line.rfind("2004", 0) == 0) {
            break;
        }
        text += line + "\n";
    }
    auto path = std::filesystem::temp_directory_path() / "bitternline-three-years.csv";
    std::ofstream(path, std::ios::binary) << text;
    Ran r = run({"simulate", example("south-lagoon.ini"), "--record", path.string()});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, ContainsSubstring("\nyear by year through the record\n\n"
                                        "year  rain m3  intake m3  salt t  bittern m3\n"
                                        "2001  1197140    3174041   45959       96354\n"
                                        "2002   773500    3608191   50953       72258\n"));
    Ran j = run({"simulate", example("south-lagoon.ini"), "--record", path.string(), "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"years\": [\n    {\n      \"year\": 2001,"));
    std::filesystem::remove(path);
    CHECK(run({"simulate", example("south-lagoon.ini"), "--record", "none.csv"}).code ==
          bl::cli::failed);
}

TEST_CASE("simulate a southern site's year from July") {
    Ran r = run({"simulate", example("south-lagoon.ini"), "--climate", example("southern-bay.csv"),
                 "--years", "1", "--start", "Jul", "--csv"});
    CHECK((r.code == bl::cli::ok || r.code == bl::cli::findings));
    CHECK_THAT(r.out, ContainsSubstring("stray salt t\nJul,"));
    CHECK_THAT(r.out, ContainsSubstring("\nJun,"));
    CHECK(run({"simulate", example("south-lagoon.ini"), "--start", "Julember"}).code ==
          bl::cli::usage);
    CHECK(run({"simulate", example("south-lagoon.ini"), "--start", "13"}).code == bl::cli::usage);
}
