#include "bitternline/text.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "bitternline/error.hpp"

using Catch::Matchers::WithinAbs;
namespace tx = bl::text;

TEST_CASE("trimming and splitting") {
    CHECK(tx::trim("  crystallizer 3 \t\r") == "crystallizer 3");
    CHECK(tx::split("3.5, 12 ,25.7", ',') == std::vector<std::string>{"3.5", "12", "25.7"});
    CHECK(tx::split("a,,b", ',') == std::vector<std::string>{"a", "", "b"});
    CHECK(tx::split("  ", ',').empty());
    CHECK(tx::lower("Pond A2 North") == "pond a2 north");
}

TEST_CASE("plain numbers and what is not one") {
    CHECK_THAT(*tx::number(" 25.7 "), WithinAbs(25.7, 1e-15));
    CHECK_THAT(*tx::number("-0.25"), WithinAbs(-0.25, 1e-15));
    CHECK_THAT(*tx::number("1.5e-3"), WithinAbs(0.0015, 1e-15));
    CHECK_THAT(*tx::number("+3."), WithinAbs(3, 1e-15));
    CHECK_THAT(*tx::number(".5"), WithinAbs(0.5, 1e-15));
    for (const char* bad : {"", "nan", "inf", "Infinity", "0x1p3", "1e", "1e999", "1.2.3", "12B",
                            "--1", "1 2", "."}) {
        INFO(bad);
        CHECK_FALSE(tx::number(bad).has_value());
    }
}

TEST_CASE("fixed places without a negative zero") {
    CHECK(tx::fixed(1.2345, 2) == "1.23");
    CHECK(tx::fixed(-0.0001, 2) == "0.00");
    CHECK(tx::fixed(-1.5, 1) == "-1.5");
    CHECK(tx::fixed(1250, 0) == "1250");
}

TEST_CASE("a table lines up its columns") {
    tx::Table t({"pond", "area ha", "Be"});
    t.row({"P1", "41.5", "5.2"});
    t.row({"P2", "120.0", "-1"});
    t.row({"crystallizer east", "8.25", ""});
    CHECK(t.str() ==
          "pond               area ha   Be\n"
          "P1                    41.5  5.2\n"
          "P2                   120.0   -1\n"
          "crystallizer east     8.25\n");
    CHECK_THROWS_AS(t.row({"too", "few"}), bl::InputError);
}

TEST_CASE("the distance between words, and the one nearest a word mistyped") {
    CHECK(tx::edit_distance("kitten", "sitting") == 3);
    CHECK(tx::edit_distance("", "be") == 2);
    CHECK(tx::edit_distance("harvest", "harvest") == 0);
    std::vector<std::string> commands{"harvest", "seepage", "convert", "minerals", "evaporate"};
    CHECK(tx::nearest("harvset", commands) == "harvest");
    CHECK(tx::nearest("seapage", commands) == "seepage");
    CHECK(tx::nearest("evaporte", commands) == "evaporate");
    CHECK(tx::nearest("Harvest", commands) == std::nullopt);
    CHECK(tx::nearest("pump", commands) == std::nullopt);
    // two equally near say nothing rather than guess
    CHECK(tx::nearest("ab", {"aa", "bb"}) == std::nullopt);
}

TEST_CASE("a table as comma separated values") {
    tx::Table t({"pond", "note"});
    t.row({"C1", "harvest, then wash"});
    t.row({"C2", "say \"rain\""});
    CHECK(t.csv() == "pond,note\nC1,\"harvest, then wash\"\nC2,\"say \"\"rain\"\"\"\n");
}
