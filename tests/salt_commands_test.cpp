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

TEST_CASE("harvest a season of the example works") {
    Ran r = run({"harvest", example("south-lagoon.ini")});
    CHECK(r.code == bl::cli::ok);
    CHECK(r.out ==
          "a season at south lagoon saltworks\n\n"
          "laid down    33665 t on 27.0 ha\n"
          "crust        8.2 cm\n"
          "lifted       33665 t\n"
          "left behind  4040 t\n"
          "washed away  1777 t\n"
          "stacked dry  27847 t\n"
          "stacked wet  28709 t at 3 per cent moisture\n"
          "stockpile    22967 m3, 7.5 m high, 294 m of ridge\n"
          "grade        food, 97.31 per cent sodium chloride, unwashed\n");
}

TEST_CASE("harvest a weight of salt on an area, with its own losses") {
    Ran r = run({"harvest", "--salt", "5000", "--area", "4ha", "--loss", "10", "--wash", "5",
                 "--moisture", "4"});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("laid down    5000 t on 4.0 ha\ncrust        8.2 cm\n"));
    CHECK_THAT(r.out, ContainsSubstring("left behind  500 t\nwashed away  225 t\n"
                                        "stacked dry  4275 t\n"));
    CHECK_THAT(r.out, ContainsSubstring("at 4 per cent moisture"));
}

TEST_CASE("the first season's salt goes into the floor") {
    Ran r = run({"harvest", "--salt", "2000", "--area", "4ha", "--first"});
    CHECK_THAT(r.out,
               ContainsSubstring("into the floor  2000 t, 8 cm thick\nlifted          0 t\n"));
    Ran thin = run({"harvest", "--salt", "8000", "--area", "4ha", "--first", "--floor", "5cm"});
    CHECK_THAT(thin.out, ContainsSubstring("into the floor  3031 t, 5 cm thick\n"
                                           "lifted          4969 t\n"));
    Ran j = run({"harvest", "--salt", "2000", "--area", "4ha", "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"crust_mm\": 32.99241175"));
}

TEST_CASE("harvest refuses what it cannot weigh") {
    CHECK(run({"harvest"}).code == bl::cli::usage);
    CHECK(run({"harvest", "--salt", "100"}).code == bl::cli::usage);
    CHECK(run({"harvest", example("south-lagoon.ini"), "--salt", "100"}).code == bl::cli::usage);
    CHECK(run({"harvest", "--salt", "100", "--area", "1", "--loss", "100"}).code == bl::cli::usage);
    CHECK(run({"harvest", "--salt", "100", "--area", "1", "--bulk", "5000"}).code ==
          bl::cli::failed);
}

TEST_CASE("purity of salt lifted from the usual window") {
    Ran r = run({"purity"});
    CHECK(r.code == bl::cli::ok);
    CHECK(r.out ==
          "salt from a crystallizer worked from 25.7 to 29.0 Be, dried as lifted\n\n"
          "sodium chloride  97.38 %\n"
          "calcium          0.277 %\n"
          "magnesium        0.257 %\n"
          "sulphate         0.990 %\n"
          "potassium        0.080 %\n"
          "insoluble        0.200 %\n"
          "bittern held     9.0 % of the crust as lifted\n");
}

TEST_CASE("purity of a crystallizer run on into the bittern") {
    Ran j = run({"purity", "--crystallize", "26-31", "--json"});
    CHECK(j.code == bl::cli::ok);
    CHECK_THAT(j.out, ContainsSubstring("\"sodium_chloride_percent\": 97.10628604"));
    CHECK_THAT(j.out, ContainsSubstring("\"magnesium_percent\": 0.3470498316"));
    Ran drained = run({"purity", "--retained", "10", "--insoluble", "0.05"});
    CHECK_THAT(drained.out, ContainsSubstring("insoluble        0.050 %\n"));
    CHECK(run({"purity", "--crystallize", "29"}).code == bl::cli::usage);
    CHECK(run({"purity", "--retained", "120"}).code == bl::cli::usage);
    CHECK(run({"purity", "--porosity", "1.2"}).code == bl::cli::failed);
}

TEST_CASE("wash the salt in saturated brine") {
    Ran r = run({"wash"});
    CHECK(r.code == bl::cli::ok);
    CHECK(r.out ==
          "                 raw %  washed %\n"
          "sodium chloride  97.38     99.03\n"
          "calcium          0.277     0.139\n"
          "magnesium        0.257     0.052\n"
          "sulphate         0.990     0.400\n"
          "potassium        0.080     0.016\n"
          "\n"
          "liquor          0.50 m3 a tonne\n"
          "salt dissolved  0 kg a tonne\n");
}

TEST_CASE("wash in seawater, and what a washer refuses") {
    Ran r = run({"wash", "--liquor", "seawater", "--ratio", "0.8"});
    CHECK_THAT(r.out, ContainsSubstring("sodium chloride  97.38     98.85\n"));
    CHECK_THAT(r.out, ContainsSubstring("salt dissolved  127 kg a tonne\n"));
    Ran j = run({"wash", "--liquor", "fresh", "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"washed\": {\n    \"sodium_chloride_percent\": "));
    CHECK(run({"wash", "--liquor", "milk"}).code == bl::cli::usage);
    CHECK(run({"wash", "--efficiency", "150"}).code == bl::cli::usage);
    CHECK(run({"wash", "--ratio", "0"}).code == bl::cli::failed);
}

TEST_CASE("bittern let out over a year, evaporated on") {
    Ran r = run({"bittern", "--volume", "85000", "--to", "35"});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("bittern at 29.0 Be, 85000 m3 a year\n\n"
                                 "                        kg/m3  t a year\n"
                                 "magnesium               33.93      2884\n"));
    CHECK_THAT(r.out, ContainsSubstring("as potassium chloride   20.11      1709\n"));
    CHECK_THAT(r.out, ContainsSubstring("evaporated on to 35.0 Be, a cubic metre leaves 0.483 m3 "
                                        "and lays down\n\n"
                                        "mineral   kg/m3\n"));
    CHECK_THAT(r.out, ContainsSubstring("halite   144.34\n"));
}

TEST_CASE("bittern at its own strength, and as a document") {
    Ran r = run({"bittern", "32"});
    CHECK_THAT(r.out, StartsWith("bittern at 32.0 Be\n\n                        kg/m3\n"));
    Ran j = run({"bittern", "--to", "36.5", "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"epsomite_kg\": "));
    CHECK_THAT(j.out, ContainsSubstring("\"magnesium_kg_per_m3\": 33.9"));
    CHECK(run({"bittern", "--to", "20"}).code == bl::cli::failed);
    CHECK(run({"bittern", "strong"}).code == bl::cli::usage);
}

TEST_CASE("grade raw and washed salt") {
    Ran r = run({"grade"});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("salt of 97.38 per cent sodium chloride, unwashed\n\n"
                                 "grade              meets  short of it by\n"
                                 "stock and hides    yes\n"));
    CHECK_THAT(r.out, ContainsSubstring("chlor-alkali feed  no     sodium chloride 97.38 % under "
                                        "99.0 %; calcium 0.277 % over 0.10 %;"));
    Ran w = run({"grade", "--wash", "brine"});
    CHECK_THAT(w.out, ContainsSubstring("chlor-alkali feed  no     calcium 0.139 % over 0.10 %"));
    Ran j = run({"grade", "--wash", "seawater", "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"washed\": \"seawater\""));
    CHECK_THAT(j.out, ContainsSubstring("\"meets\": true"));
    CHECK(run({"grade", "--wash", "milk"}).code == bl::cli::usage);
}

TEST_CASE("iodize salt with iodate or iodide") {
    Ran r = run({"iodize", "--iodine", "30"});
    CHECK(r.code == bl::cli::ok);
    CHECK(r.out ==
          "compound     56.2 g of potassium iodate a tonne\n"
          "solution     1.12 L a tonne at 5.0 per cent\n"
          "dosing pump  11.2 L an hour at 10.0 t an hour\n"
          "a day        8.99 kg of potassium iodate in 16 hours\n");
    CHECK_THAT(run({"iodize", "--iodine", "30", "--loss", "0"}).out,
               StartsWith("compound     50.6 g of potassium iodate a tonne\n"));
    Ran j = run({"iodize", "--iodine", "50", "--form", "KI", "--rate", "25", "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"compound_g_per_t\": 109.008253"));
    CHECK(run({"iodize"}).code == bl::cli::usage);
    CHECK(run({"iodize", "--iodine", "30", "--form", "salt"}).code == bl::cli::usage);
    CHECK(run({"iodize", "--iodine", "30", "--loss", "100"}).code == bl::cli::usage);
    CHECK(run({"iodize", "--iodine", "500"}).code == bl::cli::failed);
}

TEST_CASE("forecast the example's harvest") {
    Ran r = run({"forecast", example("south-lagoon.ini")});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("south lagoon saltworks, its 27.0 ha of crystallizers lifted at "
                                 "8 cm\n\nmonth  laid t  crust cm  lifted t\n"));
    CHECK_THAT(r.out, ContainsSubstring("Jul     14684       0.0     46146\n"));
    CHECK_THAT(r.out, ContainsSubstring("harvests  1, 46146 t lifted\n"));
    Ran twice = run({"forecast", example("south-lagoon.ini"), "--lift", "4cm", "--json"});
    CHECK_THAT(twice.out, ContainsSubstring("\"harvests\": 2"));
    CHECK(run({"forecast"}).code == bl::cli::usage);
    auto path = (std::filesystem::temp_directory_path() / "bitternline-forecast.svg").string();
    CHECK(run({"forecast", example("south-lagoon.ini"), "--svg", path}).code == bl::cli::ok);
    std::ifstream in(path);
    std::string drawing((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    CHECK_THAT(drawing, ContainsSubstring(">lifted here</text>"));
    CHECK_THAT(drawing, ContainsSubstring(">before lifting</text>"));
    in.close();
    std::filesystem::remove(path);
}

TEST_CASE("stack a season's salt in the open and under cover") {
    Ran r = run({"stack", "--salt", "27000", "--climate", example("south-lagoon.csv")});
    CHECK(r.code == bl::cli::ok);
    CHECK(r.out ==
          "salt         27000 t, 21600 m3\n"
          "stockpile    7.5 m high, 276 m of ridge on a 20 m base\n"
          "ground       5838 m2\n"
          "rain         438 mm a year\n"
          "carried off  230 t, 0.9 per cent of the pile\n");
    Ran covered = run({"stack", "--salt", "27000", "--rain", "438", "--covered"});
    CHECK_THAT(covered.out, ContainsSubstring("carried off  nothing, the pile is covered\n"));
    Ran j = run({"stack", "--salt", "27000", "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"rain_loss_t\": 0.0"));
    CHECK(run({"stack"}).code == bl::cli::usage);
    CHECK(run({"stack", "--salt", "1", "--rain", "1", "--climate", example("south-lagoon.csv")})
              .code == bl::cli::usage);
}

TEST_CASE("outfall mixes the bittern back into the sea") {
    Ran r = run({"outfall", "30", "--volume", "95000"});
    CHECK(r.code == bl::cli::ok);
    CHECK(r.out ==
          "bittern        30.0 Be (1.2609 sg, 326.8 g/kg)\n"
          "mixed into     145 parts of seawater by weight, 178 m3 a m3\n"
          "comes to       37.17 g/kg, 2.0 over the sea\n"
          "still heavier  1.43 kg/m3, so it sinks to the bed\n"
          "a year         16.9 million m3 of seawater for 95000 m3 of bittern\n");
    Ran j = run({"outfall", "--excess", "5", "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"excess_g_per_kg\": 5.0"));
    CHECK(run({"outfall", "3.5"}).code == bl::cli::failed);
    CHECK(run({"outfall", "--sea", "salty"}).code == bl::cli::usage);
}

TEST_CASE("rotation lifts the crystallizers in turn before the rains") {
    Ran r = run({"rotation", example("south-lagoon.ini")});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("south lagoon saltworks, lifted at 1200 t a day from 2025-08-01"
                                 "\n\ncrystallizer  crop t  from        to\n"
                                 "C1             11222  2025-08-01  2025-08-10\n"));
    CHECK_THAT(r.out, ContainsSubstring("done before 2025-10-31, the end of the drying season\n"));
    Ran slow = run({"rotation", example("south-lagoon.ini"), "--rate", "300"});
    CHECK(slow.code == bl::cli::findings);
    CHECK_THAT(slow.out, ContainsSubstring("finding: the harvest runs past 2025-10-31"));
    Ran j = run({"rotation", example("south-lagoon.ini"), "--start", "2025-07-15", "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"from\": \"2025-07-15\""));
    CHECK(run({"rotation", example("south-lagoon.ini"), "--start", "August"}).code ==
          bl::cli::usage);
}

TEST_CASE("harvest washed in a named liquor") {
    // saturated brine dissolves nothing, seawater some, fresh water most
    Ran brine = run({"harvest", "--salt", "5000", "--area", "4ha", "--liquor", "brine"});
    CHECK_THAT(brine.out, ContainsSubstring("washed away  0 t\n"));
    CHECK_THAT(brine.out, ContainsSubstring("grade        food, 99.03 per cent sodium chloride, "
                                            "washed\n"));
    Ran sea = run({"harvest", "--salt", "5000", "--area", "4ha", "--liquor", "seawater"});
    Ran fresh = run({"harvest", "--salt", "5000", "--area", "4ha", "--liquor", "fresh"});
    CHECK(sea.out != brine.out);
    CHECK(fresh.out != sea.out);
    Ran j = run({"harvest", "--salt", "5000", "--area", "4ha", "--liquor", "seawater", "--ratio",
                 "0.8", "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"liquor\": \"seawater\""));
    CHECK_THAT(j.out, ContainsSubstring("\"wash_share\": 0.12"));
    CHECK(run({"harvest", "--salt", "5000", "--area", "4ha", "--liquor", "milk"}).code ==
          bl::cli::usage);
}

TEST_CASE("a misspelt liquor is offered the nearest") {
    Ran r = run({"wash", "--liquor", "seawatr"});
    CHECK(r.code == bl::cli::usage);
    CHECK_THAT(r.err, ContainsSubstring("not seawatr; did you mean seawater?"));
    CHECK_THAT(run({"harvest", "--salt", "1", "--area", "1", "--liquor", "frsh"}).err,
               ContainsSubstring("did you mean fresh?"));
}
