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

TEST_CASE("climate shows a site's months and its year") {
    Ran r = run({"climate", example("south-lagoon.csv")});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("south lagoon, latitude 37.5, wind measured at 10 m\n\n"
                                 "month  air C  humidity %  wind m/s  sun h  rain mm  pan mm\n"
                                 "Jan     11.5          77       4.6    5.1       62      68\n"));
    CHECK_THAT(r.out,
               ContainsSubstring("year    18.9                                   438    2329\n"));
    Ran j = run({"climate", example("south-lagoon.csv"), "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"annual_rain_mm\": 438.0"));
    CHECK_THAT(j.out, ContainsSubstring("\"sunshine_h\": 11.9"));
}

TEST_CASE("penman over the year, fresh and for a brine") {
    Ran r = run({"penman", example("south-lagoon.csv"), "--strength", "25.7"});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out,
               StartsWith("evaporation at south lagoon; the brine's water activity is 0.726\n"));
    CHECK_THAT(r.out, ContainsSubstring(
                          "month  solar MJ/m2  net MJ/m2  fresh mm/d  fresh mm  brine mm  "
                          "pan x0.7 mm  rain mm  net mm\n"
                          "Jan            8.5        4.2         2.0        61        19           "
                          "48       62     -43\n"));
    CHECK_THAT(r.out, ContainsSubstring(
                          "Jul           27.1       20.7         8.7       270       203          "
                          "264        1     202\n"));
    CHECK_THAT(r.out, ContainsSubstring(
                          "year                                           1795      1154         "
                          "1630      438     716\n"));
}

TEST_CASE("penman as a spreadsheet and a document") {
    Ran c = run({"penman", example("south-lagoon.csv"), "--csv"});
    CHECK_THAT(c.out, StartsWith("month,solar MJ/m2,net MJ/m2,fresh mm/d,fresh mm,pan x0.7 mm,"
                                 "rain mm,net mm\nJan,8.5,4.2,2.0,61,48,62,-1\n"));
    Ran j = run({"penman", example("south-lagoon.csv"), "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"fresh_mm\": 1794.677599"));
    CHECK_THAT(j.out, ContainsSubstring("\"net_mm\": 1356.677599"));
    // a pond with a white salt floor showing through reflects more and dries slower
    Ran white = run({"penman", example("south-lagoon.csv"), "--albedo", "0.2", "--json"});
    CHECK_THAT(white.out, ContainsSubstring("\"albedo\": 0.2"));
    CHECK(white.out != j.out);
}

TEST_CASE("weather commands refuse what they cannot use") {
    CHECK(run({"climate"}).code == bl::cli::usage);
    Ran r = run({"climate", "no-such-site.csv"});
    CHECK(r.code == bl::cli::failed);
    CHECK_THAT(r.err, ContainsSubstring("cannot read no-such-site.csv"));
    CHECK(run({"penman", example("south-lagoon.csv"), "--albedo", "1.5"}).code == bl::cli::usage);
    CHECK(run({"penman", example("south-lagoon.csv"), "--strength", "x"}).code == bl::cli::usage);
}

TEST_CASE("season of a monsoon coast for a salt brine") {
    Ran r = run({"season", example("monsoon-flats.csv"), "--strength", "25"});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("the drying season at monsoon flats for brine of water activity "
                                 "0.740\n\n"));
    CHECK_THAT(r.out, ContainsSubstring("Jul                74      520    -446\n"));
    CHECK_THAT(r.out, ContainsSubstring("Oct               143       38     105  drying\n"));
    CHECK_THAT(r.out, ContainsSubstring("season             Oct to May, 8 months\n"
                                        "net over it        1112 mm\n"
                                        "net over the year  95 mm\n"));
    Ran j = run({"season", example("south-lagoon.csv"), "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"first_month\": 2,\n  \"last_month\": 11,"));
    CHECK_THAT(j.out, ContainsSubstring("\"in_season\": false"));
}

TEST_CASE("season of a site that never dries") {
    auto path = std::filesystem::temp_directory_path() / "bitternline-fog.csv";
    std::ofstream out(path, std::ios::binary);
    out << "# site: fog coast\nmonth,temperature c,humidity %,wind m/s,sunshine h,rain mm\n";
    for (int m = 1; m <= 12; ++m) {
        out << m << ",11,92,1.5,2.5,240\n";
    }
    out.close();
    Ran r = run({"season", path.string()});
    CHECK(r.code == bl::cli::findings);
    CHECK_THAT(r.out, ContainsSubstring("no month dries the pond"));
    CHECK(run({"season", path.string(), "--json"}).code == bl::cli::findings);
    CHECK(run({"season", path.string(), "--albedo", "-1"}).code == bl::cli::usage);
    std::filesystem::remove(path);
}

TEST_CASE("penman draws the year's evaporation and rain") {
    auto path = (std::filesystem::temp_directory_path() / "bitternline-penman.svg").string();
    Ran r = run({"penman", example("south-lagoon.csv"), "--strength", "25", "--svg", path});
    CHECK(r.code == bl::cli::ok);
    std::ifstream in(path);
    std::string drawing((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    CHECK_THAT(drawing, StartsWith("<svg "));
    CHECK_THAT(drawing, ContainsSubstring("evaporation and rain at south lagoon"));
    CHECK_THAT(drawing, ContainsSubstring(">brine evaporation</text>"));
    CHECK_THAT(drawing, ContainsSubstring(">Dec</text>"));
    in.close();
    std::filesystem::remove(path);
    Ran bad = run({"penman", example("south-lagoon.csv"), "--svg", "/no/such/folder/p.svg"});
    CHECK(bad.code == bl::cli::failed);
    CHECK_THAT(bad.err, ContainsSubstring("cannot write /no/such/folder/p.svg"));
}

TEST_CASE("temperature of a crystallizer's brine through the year") {
    Ran r = run({"temperature", example("south-lagoon.csv"), "--strength", "27"});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("brine temperature at south lagoon for water activity 0.696\n\n"
                                 "month  air C  brine C  warmer K  sunlight MJ/m2  evaporation "
                                 "MJ/m2  to the air MJ/m2\n"));
    CHECK_THAT(r.out, ContainsSubstring("Jul     27.1     30.6       3.5            25.0           "
                                        "    13.9               4.3\n"));
    Ran j = run({"temperature", example("monsoon-flats.csv"), "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"water_activity\": 1.0"));
    CHECK_THAT(j.out, ContainsSubstring("\"brine_c\": "));
    CHECK(run({"temperature", example("south-lagoon.csv"), "--albedo", "1"}).code ==
          bl::cli::usage);
}

TEST_CASE("pan fits a coefficient to the site's readings") {
    Ran r = run({"pan", example("south-lagoon.csv")});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("Penman beside the pan at south lagoon\n\n"
                                 "month  penman mm  pan mm  ratio\n"
                                 "Jan           61      68   0.90\n"));
    CHECK_THAT(r.out, ContainsSubstring("pan coefficient  0.771 over the year\n"
                                        "scatter          11.5 mm a month\n"));
    Ran j = run({"pan", example("south-lagoon.csv"), "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"coefficient\": 0.770578617"));
    Ran none = run({"pan", example("monsoon-flats.csv")});
    CHECK(none.code == bl::cli::failed);
    CHECK_THAT(none.err, ContainsSubstring("no pan readings"));
    CHECK(run({"pan", example("south-lagoon.csv"), "--albedo", "2"}).code == bl::cli::usage);
}

TEST_CASE("risk over the example's record of rain") {
    Ran r = run({"risk", example("south-lagoon.csv"), example("south-lagoon-rain.csv"),
                 "--strength", "27", "--below", "650"});
    CHECK(r.code == bl::cli::findings);
    CHECK_THAT(r.out, StartsWith("24 years of rain at south lagoon\n\nyear  rain mm  net mm\n"));
    CHECK_THAT(r.out, ContainsSubstring("one year in ten  under 232 mm\n"
                                        "half the years   under 565 mm\n"
                                        "nine in ten      under 777 mm\n"
                                        "driest           2013, 930 mm\n"
                                        "wettest          2010, 59 mm\n"
                                        "short of 650 mm  71 per cent of the years\n"));
    Ran calm = run({"risk", example("south-lagoon.csv"), example("south-lagoon-rain.csv")});
    CHECK(calm.code == bl::cli::ok);
    Ran j = run({"risk", example("south-lagoon.csv"), example("south-lagoon-rain.csv"), "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"year\": 2024"));
    CHECK(run({"risk", example("south-lagoon.csv")}).code == bl::cli::usage);
    CHECK(run({"risk", example("south-lagoon.csv"), example("south-lagoon.csv")}).code ==
          bl::cli::failed);
}

TEST_CASE("scenario writes a changed climate the other commands read") {
    Ran r = run({"scenario", example("south-lagoon.csv"), "--warmer", "2", "--rain", "0.8"});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("# site: south lagoon changed\n# latitude: 37.50\n"));
    CHECK_THAT(r.out, ContainsSubstring("\nJan,13.50,77.0,4.60,5.10,49.6\n"));
    auto path = (std::filesystem::temp_directory_path() / "bitternline-warmer.csv").string();
    CHECK(run({"scenario", example("south-lagoon.csv"), "--warmer", "2", "--out", path}).code ==
          bl::cli::ok);
    Ran warm = run({"penman", path, "--json"});
    Ran now = run({"penman", example("south-lagoon.csv"), "--json"});
    CHECK(warm.code == bl::cli::ok);
    CHECK(warm.out != now.out);
    std::filesystem::remove(path);
    CHECK(run({"scenario", example("south-lagoon.csv"), "--rain", "-1"}).code == bl::cli::failed);
}

TEST_CASE("climate shows the rain days a table gives") {
    auto path = std::filesystem::temp_directory_path() / "bitternline-showers.csv";
    std::ofstream out(path, std::ios::binary);
    out << "# site: showery coast\nmonth,temperature c,humidity %,wind m/s,sunshine h,rain mm,"
           "rain days\n";
    for (int m = 1; m <= 12; ++m) {
        out << m << ",20,60,3,8,30,4\n";
    }
    out.close();
    Ran r = run({"climate", path.string()});
    CHECK_THAT(r.out, ContainsSubstring("rain days"));
    CHECK_THAT(r.out, ContainsSubstring("      48\n"));
    std::filesystem::remove(path);
}

TEST_CASE("season, risk and compare draw their charts") {
    auto dir = std::filesystem::temp_directory_path();
    auto read = [](const std::string& path) {
        std::ifstream in(path);
        return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    };
    std::string a = (dir / "bitternline-season.svg").string();
    CHECK(run({"season", example("monsoon-flats.csv"), "--svg", a}).code == bl::cli::ok);
    CHECK_THAT(read(a), ContainsSubstring("the drying season at monsoon flats"));
    std::string b = (dir / "bitternline-risk.svg").string();
    CHECK(run({"risk", example("south-lagoon.csv"), example("south-lagoon-rain.csv"), "--svg", b})
              .code == bl::cli::ok);
    CHECK_THAT(read(b), ContainsSubstring(">half the years</text>"));
    CHECK_THAT(read(b), ContainsSubstring(">24</text>"));
    std::string c = (dir / "bitternline-compare.svg").string();
    CHECK(run({"compare", example("south-lagoon.csv"), example("delta-flats.csv"), "--svg", c})
              .code == bl::cli::ok);
    CHECK_THAT(read(c), ContainsSubstring(">delta flats</text>"));
    CHECK(run({"compare", example("monsoon-flats.csv"), example("monsoon-flats.csv"), "--svg", c})
              .code == bl::cli::usage);
    for (const std::string& f : {a, b, c}) {
        std::filesystem::remove(f);
    }
}

TEST_CASE("temperature draws the air and the brine through the year") {
    auto path = (std::filesystem::temp_directory_path() / "bitternline-warmth.svg").string();
    CHECK(
        run({"temperature", example("south-lagoon.csv"), "--strength", "27", "--svg", path}).code ==
        bl::cli::ok);
    std::ifstream in(path);
    std::string drawing((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    CHECK_THAT(drawing, ContainsSubstring(">brine</text>"));
    CHECK_THAT(drawing, ContainsSubstring(">Jul</text>"));
    in.close();
    std::filesystem::remove(path);
}
