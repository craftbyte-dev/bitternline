#include <filesystem>
#include <fstream>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "run.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::StartsWith;
using testing::Ran;
using testing::run;

TEST_CASE("composition of standard seawater") {
    Ran r = run({"composition"});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("strength        3.5 Be (1.0248 sg, 35.2 g/kg)\n"
                                 "seawater        1.00 times\n"
                                 "ionic strength  0.723 mol/kg\n"));
    CHECK_THAT(r.out, ContainsSubstring("Na    10.790        0.4865           30.68\n"));
    CHECK_THAT(r.out, ContainsSubstring("Cl    19.369        0.5662           55.08\n"));
}

TEST_CASE("composition of the brine left at a strength") {
    Ran r = run({"composition", "25.7"});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("strength        25.7 Be (1.2154 sg, 275.5 g/kg)\n"
                                 "seawater        12.25 times\n"));
    // the calcium has gone into gypsum, so its share of the salts is a seventh of seawater's
    CHECK_THAT(r.out, ContainsSubstring("Ca      0.481        0.0166            0.17\n"));
    // thinned seawater keeps its proportions
    CHECK_THAT(run({"composition", "20ppt"}).out, ContainsSubstring("seawater        0.56 times"));
    Ran j = run({"composition", "25.7", "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"kind\": \"composition\""));
    CHECK_THAT(j.out, ContainsSubstring("\"Mg_g_per_kg\": 11.82"));
    // a strength no brine has is a word misread; one seawater never reaches is a brine it cannot
    // make
    CHECK(run({"composition", "45"}).code == bl::cli::usage);
    CHECK(run({"composition", "38"}).code == bl::cli::failed);
}

TEST_CASE("convert as a JSON document") {
    Ran r = run({"convert", "25", "--json"});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("{\n  \"generator\": \"bitternline "));
    CHECK_THAT(r.out, ContainsSubstring("\"baume\": 25.0,\n  \"scale\": \"american\""));
    CHECK_THAT(r.out, ContainsSubstring("\"salinity_g_per_kg\": 267.3071447"));
}

TEST_CASE("evaporate takes seawater through the default marks") {
    Ran r = run({"evaporate"});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("1 m3 of seawater at 3.5 Be evaporated at 25 C;"));
    CHECK_THAT(r.out, ContainsSubstring(
                          "  Be      sg   g/kg  times  brine m3  water off m3  carbonate kg  "
                          "gypsum kg  salt kg  bittern kg\n"
                          " 3.5  1.0248   35.2   1.00     1.000         0.000         0.000      "
                          "0.000     0.00        0.00\n"));
    CHECK_THAT(r.out, ContainsSubstring(
                          "25.7  1.2154  275.5  12.25     0.092         0.905         0.003      "
                          "0.159     4.06        0.00\n"));
    CHECK_THAT(r.out, ContainsSubstring("\n33.0  1.2946  363.8  53.06"));
}

TEST_CASE("evaporate between chosen marks, scaled and as a spreadsheet") {
    Ran r = run({"evaporate", "--marks", "25.7,29", "--per", "1000", "--csv"});
    CHECK(r.code == bl::cli::ok);
    CHECK(r.out ==
          "Be,sg,g/kg,times,brine m3,water off m3,carbonate kg,gypsum kg,salt kg,bittern kg\n"
          "3.5,1.0248,35.2,1.00,1000.000,0.000,0.000,0.000,0.00,0.00\n"
          "25.7,1.2154,275.5,12.25,91.742,905.057,84.363,1435.730,4064.86,0.00\n"
          "29.0,1.2500,314.7,29.87,38.694,952.472,5.914,178.552,15285.64,0.00\n");
    Ran j = run({"evaporate", "--marks", "25.7", "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"kind\": \"evaporation\""));
    CHECK_THAT(j.out, ContainsSubstring("\"halite_kg\": 4.064857309"));
    // an intake already at 6 Be starts the default marks above it
    CHECK_THAT(run({"evaporate", "--intake", "6"}).out, ContainsSubstring("\n 6.0 "));
    CHECK_THAT(run({"evaporate", "--intake", "6"}).out, ContainsSubstring("\n 7.0 "));
}

TEST_CASE("evaporate refuses marks it cannot follow") {
    CHECK(run({"evaporate", "--marks", "10,x"}).code == bl::cli::usage);
    CHECK(run({"evaporate", "--marks", ","}).code == bl::cli::usage);
    CHECK(run({"evaporate", "--per", "0"}).code == bl::cli::usage);
    CHECK(run({"evaporate", "--intake", "salty"}).code == bl::cli::usage);
    Ran r = run({"evaporate", "--marks", "20,10"});
    CHECK(r.code == bl::cli::failed);
    CHECK_THAT(r.err, ContainsSubstring("10.0 comes after 20.0"));
}

TEST_CASE("minerals lists where each starts") {
    Ran r = run({"minerals"});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, ContainsSubstring("calcite     CaCO3                 6.1           2710\n"
                                        "gypsum      CaSO4.2H2O           11.8           2310\n"
                                        "halite      NaCl                 25.4           2165\n"));
    Ran warm = run({"minerals", "--at", "40"});
    CHECK_THAT(warm.out, ContainsSubstring("at 40 C"));
    CHECK_THAT(warm.out,
               ContainsSubstring("sylvite     KCl          never                  1990\n"));
    CHECK_THAT(run({"minerals", "--at", "40", "--json"}).out,
               ContainsSubstring("\"starts_baume\": null"));
    Ran j = run({"minerals", "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"mineral\": \"bischofite\""));
    CHECK(run({"minerals", "--at", "80"}).code == bl::cli::failed);
}

TEST_CASE("activity of seawater and of a brine saturated with salt") {
    Ran r = run({"activity"});
    CHECK(r.code == bl::cli::ok);
    CHECK(r.out ==
          "strength             3.5 Be (1.0248 sg, 35.2 g/kg)\n"
          "water activity       0.981\n"
          "osmotic coefficient  0.925\n"
          "vapour pressure      3.107 kPa at 25 C, fresh water 3.168\n"
          "stops drying         in air at 98 per cent humidity\n");
    r = run({"activity", "25.7", "--humidity", "60"});
    CHECK_THAT(r.out, ContainsSubstring("water activity       0.726\n"));
    CHECK_THAT(r.out, ContainsSubstring(
                          "in that air          dries at 32 per cent of fresh water's rate\n"));
}

TEST_CASE("activity of a bittern in damp air") {
    Ran r = run({"activity", "30", "--humidity", "70"});
    CHECK_THAT(r.out, ContainsSubstring("stops drying         in air at 62 per cent humidity\n"));
    CHECK_THAT(r.out, ContainsSubstring("in that air          takes water from the air\n"));
    Ran j = run({"activity", "33", "--json", "--humidity", "50"});
    CHECK_THAT(j.out, ContainsSubstring("\"water_activity\": 0.5310508153"));
    CHECK_THAT(j.out, ContainsSubstring("\"evaporation_ratio\": 0.06210163069"));
    CHECK_THAT(run({"activity", "--json"}).out, Catch::Matchers::EndsWith("3.167777718\n}\n"));
    CHECK(run({"activity", "--humidity", "100"}).code == bl::cli::usage);
    CHECK(run({"activity", "--at", "150"}).code == bl::cli::failed);
}

TEST_CASE("mix a bittern into a saturated brine") {
    Ran r = run({"mix", "26:100", "33:100"});
    CHECK(r.code == bl::cli::ok);
    CHECK(r.out ==
          "parcel  strength Be  volume m3\n"
          "     1         26.0      100.0\n"
          "     2         33.0      100.0\n"
          "\n"
          "mixture  29.5 Be (1.2558 sg, 321.1 g/kg)\n"
          "volume   199.7 m3 from 200.0 m3 poured\n"
          "calcite  6.1 kg laid down\n"
          "gypsum   80.5 kg laid down\n"
          "halite   504.8 kg laid down\n");
    CHECK_THAT(run({"mix", "5:1000", "3.5:500L"}).out, ContainsSubstring("laid down  nothing\n"));
    Ran j = run({"mix", "26:100", "33:100", "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"halite_kg\": 504."));
}

TEST_CASE("mix refuses parcels it cannot read") {
    CHECK(run({"mix"}).code == bl::cli::usage);
    CHECK(run({"mix", "26"}).code == bl::cli::usage);
    CHECK(run({"mix", "x:100"}).code == bl::cli::usage);
    CHECK(run({"mix", "26:lots"}).code == bl::cli::usage);
    CHECK(run({"mix", "26:0"}).code == bl::cli::failed);
}

TEST_CASE("rain on a crystallizer with a crust") {
    Ran r = run({"rain", "28", "--depth", "0.25", "--rain", "20", "--crust", "5cm"});
    CHECK(r.code == bl::cli::ok);
    CHECK(r.out ==
          "before           28.00 Be, 25.0 cm deep\n"
          "rain             20.0 mm\n"
          "after            27.60 Be, 27.2 cm deep\n"
          "salt taken back  6.4 kg a square metre\n"
          "crust left       4.58 cm of 5.00\n");
    Ran bare = run({"rain", "28", "--depth", "0.25", "--rain", "20"});
    CHECK(bare.out.find("crust") == std::string::npos);
    Ran j = run({"rain", "28", "--depth", "0.25", "--rain", "20", "--crust", "5cm", "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"dissolved_kg_per_m2\": 6.4"));
    CHECK(run({"rain", "28", "--rain", "20"}).code == bl::cli::usage);
    CHECK(run({"rain", "28", "--depth", "0", "--rain", "20"}).code == bl::cli::failed);
}

TEST_CASE("evaporate draws the brine left and the water gone") {
    auto path = (std::filesystem::temp_directory_path() / "bitternline-path.svg").string();
    Ran r = run({"evaporate", "--svg", path});
    CHECK(r.code == bl::cli::ok);
    std::ifstream in(path);
    std::string drawing((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    CHECK_THAT(drawing, ContainsSubstring("a cubic metre of seawater evaporated at 25 C"));
    CHECK_THAT(drawing, ContainsSubstring(">brine left</text>"));
    CHECK_THAT(drawing, ContainsSubstring(">water evaporated</text>"));
    in.close();
    std::filesystem::remove(path);
}

TEST_CASE("evaporate shows each ion along the path") {
    Ran r = run({"evaporate", "--ions", "--marks", "10,25.7,30,34"});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("the ions of the brine as seawater evaporates at 25 C\n\n"));
    CHECK_THAT(r.out, ContainsSubstring("Na g/kg"));
    CHECK_THAT(r.out, ContainsSubstring("\n 3.5   10.790   0.399    1.285    0.412"));
    // the calcium has gone into gypsum by the time salt comes, the magnesium stayed
    CHECK_THAT(r.out, ContainsSubstring("\n25.7   84.880   3.675   11.821    0.481"));
    Ran j = run({"evaporate", "--ions", "--marks", "25.7", "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"kind\": \"ions\""));
    CHECK_THAT(j.out, ContainsSubstring("\"Mg_g_per_kg\": 11.82"));
    Ran c = run({"evaporate", "--ions", "--marks", "25.7", "--csv"});
    CHECK_THAT(c.out, StartsWith("Be,Na g/kg,K g/kg,Mg g/kg,Ca g/kg,Sr g/kg,Cl g/kg,SO4 g/kg,"
                                 "HCO3 g/kg,Br g/kg\n3.5,10.790,"));
}

TEST_CASE("minerals by the zone of the train they come down in") {
    Ran r = run({"minerals", "--zones"});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("where a cubic metre of seawater's minerals come down: "
                                 "concentrators to 25.7 Be, crystallizers to 29.0, bittern ponds "
                                 "to 35.0\n\n"));
    CHECK_THAT(r.out, ContainsSubstring("halite"));
    Ran own = run({"minerals", "--zones", "--cuts", "25-28-33", "--json"});
    CHECK_THAT(own.out, ContainsSubstring("\"crystallizers_kg\": "));
    CHECK(run({"minerals", "--zones", "--cuts", "25-28"}).code == bl::cli::usage);
    CHECK(run({"minerals", "--zones", "--cuts", "a-b-c"}).code == bl::cli::usage);
}

TEST_CASE("storm on a crystallizer at several depths") {
    Ran r = run({"storm", "28", "--rain", "60", "--crust", "6cm"});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("60 mm of rain on brine at 28.0 Be over 6.0 cm of crust\n\n"
                                 "depth cm  after Be  crust taken cm  crust left cm\n"));
    Ran j =
        run({"storm", "28", "--rain", "60", "--crust", "6cm", "--depths", "20cm,40cm", "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"depth_m\": 0.4"));
    // the rain takes back about the same salt at any depth, but deep brine thins less
    CHECK_THAT(r.out, ContainsSubstring("      10     26.05            1.28"));
    CHECK_THAT(r.out, ContainsSubstring("      50     27.43            1.27"));
    // a deluge on a thin crust takes more than half of it
    CHECK(run({"storm", "28", "--rain", "200", "--crust", "1cm"}).code == bl::cli::findings);
    CHECK(run({"storm", "28", "--rain", "60"}).code == bl::cli::usage);
    CHECK(run({"storm", "28", "--rain", "60", "--crust", "6cm", "--depths", "x"}).code ==
          bl::cli::usage);
}
