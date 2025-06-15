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

// a copy of the example works asking for more salt than it can make
std::string greedy_works() {
    std::ifstream in(example("south-lagoon.ini"));
    std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    auto at = text.find("production = 30000t");
    text.replace(at, 19, "production = 50000t");
    at = text.find("climate = south-lagoon.csv");
    text.replace(at, 26, "climate = " + example("south-lagoon.csv"));
    auto path = std::filesystem::temp_directory_path() / "bitternline-greedy.ini";
    std::ofstream(path, std::ios::binary) << text;
    return path.string();
}

}  // namespace

TEST_CASE("ponds lists the works in the order its brine runs") {
    Ran r = run({"ponds", example("south-lagoon.ini")});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("south lagoon saltworks: 9 ponds, 238.0 ha of water\n\n"
                                 "pond  stage         area ha  depth m  in Be  out Be  brine m3  "
                                 "feeds\n"
                                 "I1    intake           60.0     0.80    3.5     5.0    480000  "
                                 "P1\n"));
    CHECK_THAT(r.out,
               ContainsSubstring("P4    concentrator     17.0     0.40   20.0    25.0     68000  "
                                 "C1, C2, C3\n"));
    CHECK_THAT(r.out, ContainsSubstring("B1    bittern           4.0     0.60   29.0    32.0     "
                                        "24000\n"));
    CHECK_THAT(r.out, ContainsSubstring("crystallizer     27.0     11.3\n"));
    Ran j = run({"ponds", example("south-lagoon.ini"), "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"feeds\": [\n        \"C1\",\n        \"C2\","));
    CHECK_THAT(j.out, ContainsSubstring("\"seepage_mm_per_day\": 1.0"));
}

TEST_CASE("capacity finds the leaking intake holds the example back") {
    Ran r = run({"capacity", example("south-lagoon.ini")});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("south lagoon saltworks on the weather of south lagoon\n\n"));
    CHECK_THAT(r.out, ContainsSubstring(
                          "C1    crystallizer      9.0           0.696                 627         "
                          "   0.062     911522      64\n"));
    CHECK_THAT(r.out,
               ContainsSubstring("B1    bittern           4.0           0.605                 "
                                 "344            0.012    1148317     152\n"));
    // the intake and the first concentrator leak a millimetre a day, so the intake must take in
    // the seawater that seeps away as well as what the crystallizers need
    CHECK_THAT(r.out, ContainsSubstring(
                          "salt        33665 t a year, 19.29 kg a m3\n"
                          "held back   between 3.5 and 4.2 Be\n"
                          "running     the year round\n"
                          "seeps away  the salts of 0.80 million m3 of seawater, 31 per cent of "
                          "the intake\n"
                          "asked for   30000 t, of which it makes 112 per cent\n"));
    Ran j = run({"capacity", example("south-lagoon.ini"), "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"lost_m3\": 7"));
}

TEST_CASE("capacity reports a works short of its production") {
    std::string path = greedy_works();
    Ran r = run({"capacity", path});
    CHECK(r.code == bl::cli::findings);
    CHECK_THAT(r.out, ContainsSubstring("asked for   50000 t, of which it makes 67 per cent\n"));
    Ran j = run({"capacity", path, "--json"});
    CHECK(j.code == bl::cli::findings);
    CHECK_THAT(j.out, ContainsSubstring("\"short\": true"));
    std::filesystem::remove(path);
}

TEST_CASE("capacity on another climate, and what it refuses") {
    Ran r = run({"capacity", example("south-lagoon.ini"), "--climate", example("south-lagoon.csv"),
                 "--json"});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, ContainsSubstring("\"short\": false"));
    CHECK(run({"capacity"}).code == bl::cli::usage);
    // a works file that names no climate needs one on the command line
    auto bare = std::filesystem::temp_directory_path() / "bitternline-bare.ini";
    std::ofstream(bare, std::ios::binary)
        << "[pond A]\nstage = concentrator\narea = 10\ndepth = 0.5\nin = 3.5\nout = 9\n";
    Ran none = run({"capacity", bare.string()});
    CHECK(none.code == bl::cli::usage);
    CHECK_THAT(none.err, ContainsSubstring("names no climate"));
    std::filesystem::remove(bare);
    CHECK(run({"ponds", "no-such-works.ini"}).code == bl::cli::failed);
    CHECK(run({"capacity", example("south-lagoon.ini"), "--climate", "none.csv"}).code ==
          bl::cli::failed);
}

TEST_CASE("seepage through a clay floor under strong brine") {
    Ran r = run({"seepage", "--conductivity", "1e-8", "--liner", "0.5", "--strength", "25",
                 "--area", "16ha"});
    CHECK(r.code == bl::cli::ok);
    CHECK(r.out ==
          "brine         25.0 Be (1.2083 sg, 267.3 g/kg) at 25 C\n"
          "viscosity     1.89 times fresh water's\n"
          "leak          1.12 mm a day, 408 mm a year\n"
          "from 16.0 ha  65221 m3 of brine and 20981 t of salts a year\n");
    Ran j = run({"seepage", "--conductivity", "2e-9", "--liner", "30cm", "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"mm_per_day\": 0.4300909649"));
    CHECK_THAT(
        run({"seepage", "--conductivity", "2e-9", "--liner", "30cm", "--area", "1", "--json"}).out,
        ContainsSubstring("\"salt_t_per_year\": "));
}

TEST_CASE("seepage refuses a floor it cannot work out") {
    CHECK(run({"seepage", "--liner", "0.5"}).code == bl::cli::usage);
    CHECK(run({"seepage", "--conductivity", "1e-8"}).code == bl::cli::usage);
    CHECK(run({"seepage", "--conductivity", "x", "--liner", "0.5"}).code == bl::cli::usage);
    CHECK(run({"seepage", "--conductivity", "0", "--liner", "0.5"}).code == bl::cli::failed);
}

TEST_CASE("freeboard of one crystallizer dike") {
    Ran r = run({"freeboard", "--wind", "15", "--fetch", "400", "--depth", "0.25"});
    CHECK(r.code == bl::cli::ok);
    CHECK(r.out ==
          "wind setup  0.074 m\n"
          "waves       0.10 m high, 1.0 s apart\n"
          "run-up      0.11 m\n"
          "allowance   0.15 m\n"
          "freeboard   0.33 m above still brine\n");
}

TEST_CASE("freeboard of every dike in a works") {
    Ran r = run({"freeboard", "--works", example("south-lagoon.ini"), "--wind", "18"});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("dikes against a wind of 18.0 m/s\n\n"));
    CHECK_THAT(r.out, ContainsSubstring("P1       1183     0.60    0.132    0.21       1.5      "
                                        "0.23         0.51\n"));
    Ran j =
        run({"freeboard", "--works", example("south-lagoon.ini"), "--wind", "40km/h", "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"wind_m_per_s\": 11.1"));
    CHECK_THAT(j.out, ContainsSubstring("\"pond\": \"B1\""));
}

TEST_CASE("freeboard refuses what it cannot work out") {
    CHECK(run({"freeboard", "--fetch", "400", "--depth", "0.25"}).code == bl::cli::usage);
    CHECK(run({"freeboard", "--wind", "15", "--fetch", "400"}).code == bl::cli::usage);
    CHECK(
        run({"freeboard", "--wind", "15", "--works", example("south-lagoon.ini"), "--fetch", "400"})
            .code == bl::cli::usage);
    CHECK(
        run({"freeboard", "--wind", "15", "--fetch", "400", "--depth", "0.25", "--roughness", "2"})
            .code == bl::cli::failed);
}

TEST_CASE("pump a year's seawater into the intake") {
    Ran r = run({"pump", "--flow", "900", "--lift", "2.5", "--length", "300", "--diameter", "400mm",
                 "--volume", "3300000", "--price", "0.15"});
    CHECK(r.code == bl::cli::ok);
    CHECK(r.out ==
          "brine            3.5 Be (1.0248 sg, 35.2 g/kg)\n"
          "flow             900 m3 an hour\n"
          "velocity         1.99 m/s, Reynolds number 845847\n"
          "friction factor  0.0140\n"
          "head             5.63 m: 2.50 lift, 2.13 pipe, 1.01 fittings\n"
          "power            14.1 kW to the brine, 20.2 kW at the motor\n"
          "energy           73929 kWh for 3300000 m3, 3667 hours running\n"
          "cost             11089\n");
}

TEST_CASE("pump brine between ponds, as a document, and what it refuses") {
    Ran j = run({"pump", "--flow", "50l/s", "--lift", "1", "--length", "120", "--diameter", "250mm",
                 "--strength", "25", "--efficiency", "60", "--json"});
    CHECK(j.code == bl::cli::ok);
    CHECK_THAT(j.out, ContainsSubstring("\"flow_m3_per_h\": 180.0"));
    CHECK_THAT(j.out, ContainsSubstring("\"drawn_kw\": "));
    CHECK(run({"pump", "--flow", "900", "--lift", "2"}).code == bl::cli::usage);
    CHECK(run({"pump", "--flow", "900", "--lift", "2", "--length", "300", "--diameter", "0.4",
               "--efficiency", "0"})
              .code == bl::cli::usage);
    CHECK(run({"pump", "--flow", "900", "--lift", "-2", "--length", "300", "--diameter", "0.4"})
              .code == bl::cli::failed);
}

TEST_CASE("sluice over a drowned weir") {
    Ran r =
        run({"sluice", "--weir", "1.2", "--head", "0.15", "--tail", "0.05", "--volume", "5000"});
    CHECK(r.code == bl::cli::ok);
    CHECK(r.out ==
          "weir                    1.20 m wide, 15.0 cm over its crest, 5.0 cm below\n"
          "flow                    0.099 m3/s, 355 m3 an hour\n"
          "to let 5000 m3 through  14.1 h at that flow\n");
}

TEST_CASE("sluice through a gate until two ponds come level") {
    Ran r = run({"sluice", "--gate", "0.25m2", "--drop", "0.2", "--from", "40ha", "--to", "20ha"});
    CHECK(r.out ==
          "gate   0.250 m2 open under a drop of 20.0 cm\n"
          "flow   0.297 m3/s, 1070 m3 an hour\n"
          "level  in 2.1 d, the drop halved in 14.6 h\n");
    Ran j = run({"sluice", "--gate", "0.25m2", "--drop", "0.2", "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"flow_m3_per_s\": 0.297"));
    CHECK(run({"sluice", "--head", "0.1"}).code == bl::cli::usage);
    CHECK(run({"sluice", "--weir", "1", "--gate", "1m2"}).code == bl::cli::usage);
    CHECK(run({"sluice", "--weir", "1"}).code == bl::cli::usage);
    CHECK(run({"sluice", "--gate", "1m2"}).code == bl::cli::usage);
    CHECK(run({"sluice", "--gate", "1m2", "--drop", "0.1", "--from", "4ha"}).code ==
          bl::cli::usage);
    CHECK(run({"sluice", "--weir", "1", "--head", "0.1", "--tail", "0.2"}).code == bl::cli::failed);
}

TEST_CASE("liner thickness to hold a floor's leak down") {
    Ran r = run({"liner", "--conductivity", "2e-9", "--target", "1", "--area", "9ha"});
    CHECK(r.code == bl::cli::ok);
    CHECK(r.out ==
          "brine        3.5 Be (1.0248 sg, 35.2 g/kg), 0.40 m deep\n"
          "clay         9 cm holds the leak to 1.00 mm a day\n"
          "to bring in  8135 m3 for 9.0 ha\n");
    Ran none = run({"liner", "--conductivity", "2e-8", "--target", "1"});
    CHECK(none.code == bl::cli::failed);
    CHECK_THAT(none.err, ContainsSubstring("no thickness of this clay"));
    CHECK(run({"liner", "--target", "1"}).code == bl::cli::usage);
    CHECK_THAT(run({"liner", "--conductivity", "2e-9", "--target", "1", "--json"}).out,
               ContainsSubstring("\"thickness_m\": 0.09"));
}

TEST_CASE("dikes of the example works") {
    Ran r = run({"dikes", example("south-lagoon.ini"), "--wind", "15"});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("south lagoon saltworks, dikes against a wind of 15.0 m/s\n\n"
                                 "pond   height m  length m  earth m3\n"
                                 "I1         1.33      1549     14333\n"));
    CHECK_THAT(r.out, ContainsSubstring("works                8418     51573\n"));
    Ran j = run({"dikes", example("south-lagoon.ini"), "--wind", "15", "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"earth_m3\": 515"));
    CHECK(run({"dikes", example("south-lagoon.ini")}).code == bl::cli::usage);
    CHECK(run({"dikes", example("south-lagoon.ini"), "--wind", "15", "--crest", "0"}).code ==
          bl::cli::failed);
}

TEST_CASE("ponds and capacity as spreadsheets") {
    Ran p = run({"ponds", example("south-lagoon.ini"), "--csv"});
    CHECK(p.code == bl::cli::ok);
    CHECK_THAT(p.out, StartsWith("pond,stage,area ha,depth m,in Be,out Be,brine m3,feeds\n"
                                 "I1,intake,60.0,0.80,3.5,5.0,480000,P1\n"));
    CHECK_THAT(p.out, ContainsSubstring("\nP4,concentrator,17.0,0.40,20.0,25.0,68000,\"C1, C2, "
                                        "C3\"\n"));
    Ran c = run({"capacity", example("south-lagoon.ini"), "--csv"});
    CHECK(c.code == bl::cli::ok);
    CHECK_THAT(c.out, StartsWith("pond,stage,area ha,water activity,net evaporation mm,water off "
                                 "m3/m3,serves m3,used %\nI1,intake,60.0,0.976,1311,"));
    CHECK(c.out.find("held back") == std::string::npos);
}

TEST_CASE("every table command writes a spreadsheet with --csv") {
    struct Case {
        std::vector<std::string> words;
        std::string head;
    };
    std::vector<Case> cases{
        {{"season", example("south-lagoon.csv")}, "month,evaporation mm,rain mm,net mm,season\n"},
        {{"risk", example("south-lagoon.csv"), example("south-lagoon-rain.csv")},
         "year,rain mm,net mm\n2001,"},
        {{"sensitivity", example("south-lagoon.ini")}, "change,salt t,against it %\n"},
        {{"dikes", example("south-lagoon.ini"), "--wind", "15"},
         "pond,height m,length m,earth m3\nI1,"},
        {{"lifts", example("south-lagoon.ini")}, "from,to,head m,brine m3,how,energy kWh\n"},
        {{"forecast", example("south-lagoon.ini")}, "month,laid t,crust cm,lifted t\nJan,"},
        {{"log", example("south-lagoon-readings.csv")}, "pond,readings,last,read Be,at C,"},
    };
    for (Case c : cases) {
        c.words.push_back("--csv");
        INFO(c.words.front());
        Ran r = run(c.words);
        CHECK((r.code == bl::cli::ok || r.code == bl::cli::findings));
        CHECK_THAT(r.out, StartsWith(c.head));
    }
}

TEST_CASE("ponds draws the train as a tree") {
    Ran r = run({"ponds", example("south-lagoon.ini"), "--tree"});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("I1  intake 3.5-5.0 Be\n  `-- P1  concentrator 5.0-9.0 Be\n"));
    CHECK_THAT(r.out, ContainsSubstring("C3  crystallizer 25.0-29.0 Be  (the newest, floor laid "
                                        "2023)\n"));
    // the bittern pond is fed by all three crystallizers, so it is met again after the first
    CHECK_THAT(r.out, ContainsSubstring("B1  bittern 29.0-32.0 Be, met above\n"));
    CHECK_THAT(run({"ponds", example("south-lagoon.ini"), "--json"}).out,
               ContainsSubstring("\"note\": \"the newest, floor laid 2023\""));
}

TEST_CASE("capacity running only in the drying season") {
    // on the monsoon coast the rains outweigh the sun over the year, but not over the dry months
    Ran year =
        run({"capacity", example("south-lagoon.ini"), "--climate", example("monsoon-flats.csv")});
    Ran dry = run({"capacity", example("south-lagoon.ini"), "--climate",
                   example("monsoon-flats.csv"), "--season"});
    CHECK(dry.code == bl::cli::ok);
    CHECK_THAT(dry.out, ContainsSubstring("running     Oct to May\n"));
    CHECK(dry.out != year.out);
    auto fog = std::filesystem::temp_directory_path() / "bitternline-fog-season.csv";
    std::ofstream out(fog, std::ios::binary);
    out << "month,temperature c,humidity %,wind m/s,sunshine h,rain mm\n";
    for (int m = 1; m <= 12; ++m) {
        out << m << ",11,92,1.5,2.5,240\n";
    }
    out.close();
    Ran none =
        run({"capacity", example("south-lagoon.ini"), "--climate", fog.string(), "--season"});
    CHECK(none.code == bl::cli::failed);
    CHECK_THAT(none.err, ContainsSubstring("no month dries a crystallizer here"));
    std::filesystem::remove(fog);
}

TEST_CASE("pump at the point its curve meets the pipe's") {
    Ran r = run({"pump", "--shutoff", "9", "--rated", "900:6", "--lift", "2.5", "--length", "300",
                 "--diameter", "400mm"});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, ContainsSubstring("flow             927 m3 an hour, where the pump's curve "
                                        "meets the pipe's\n"));
    CHECK_THAT(run({"pump", "--shutoff", "9", "--rated", "900:6", "--lift", "2.5", "--length",
                    "300", "--diameter", "400mm", "--json"})
                   .out,
               ContainsSubstring("\"operating_point\": true"));
    CHECK(run({"pump", "--shutoff", "9", "--lift", "2.5", "--length", "300", "--diameter", "0.4"})
              .code == bl::cli::usage);
    CHECK(run({"pump", "--shutoff", "9", "--rated", "900", "--lift", "2.5", "--length", "300",
               "--diameter", "0.4"})
              .code == bl::cli::usage);
    CHECK(run({"pump", "--shutoff", "2", "--rated", "900:1", "--lift", "2.5", "--length", "300",
               "--diameter", "0.4"})
              .code == bl::cli::failed);
}

TEST_CASE("ponds draws the works as boxes and arrows") {
    auto path = (std::filesystem::temp_directory_path() / "bitternline-works.svg").string();
    Ran r = run({"ponds", example("south-lagoon.ini"), "--svg", path});
    CHECK(r.code == bl::cli::ok);
    std::ifstream in(path);
    std::string drawing((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    CHECK_THAT(drawing, ContainsSubstring(">south lagoon saltworks</text>"));
    CHECK_THAT(drawing, ContainsSubstring(">crystallizer 9.0 ha</text>"));
    std::size_t arrows = 0;
    for (std::size_t at = drawing.find("<line"); at != std::string::npos;
         at = drawing.find("<line", at + 1)) {
        ++arrows;
    }
    CHECK(arrows == 10);
    in.close();
    std::filesystem::remove(path);
}
