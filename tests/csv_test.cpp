#include "bitternline/csv.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bitternline/error.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;
namespace cv = bl::csv;

namespace {

std::string message(std::string_view text) {
    try {
        cv::parse(text);
    } catch (const bl::InputError& e) {
        return e.what();
    }
    return "";
}

}  // namespace

TEST_CASE("a table with a heading, comments and quotes") {
    cv::Table t = cv::parse(
        "\xEF\xBB\xBF# readings of the north crystallizers\r\nPond, Reading Be\r\n\r\nC1, 26.5\r\n"
        "\"C2, east\", 27\r\n\"say \"\"wet\"\"\",28.0\r\n");
    CHECK(t.heading() == std::vector<std::string>{"pond", "reading be"});
    REQUIRE(t.size() == 3);
    CHECK(t.text(0, 0) == "C1");
    CHECK(t.text(1, 0) == "C2, east");
    CHECK(t.text(2, 0) == "say \"wet\"");
    CHECK_THAT(t.number(1, t.column("Reading Be")), WithinAbs(27, 1e-12));
    CHECK(t.line(0) == 4);
    CHECK(t.has("pond"));
    CHECK_FALSE(t.has("depth"));
}

TEST_CASE("what a table cannot hold") {
    CHECK_THAT(message(""), ContainsSubstring("needs a heading row"));
    CHECK_THAT(message("# only a note\n"), ContainsSubstring("needs a heading row"));
    CHECK_THAT(message("a,b\n1,2,3\n"), ContainsSubstring("line 2: a row has 3 fields"));
    CHECK_THAT(message("a,b\n\"1,2\n"), ContainsSubstring("line 2: a quote is opened"));
    cv::Table t = cv::parse("pond,depth\nC1,deep\nC2,\n");
    CHECK_THROWS_WITH(t.number(0, 1), ContainsSubstring("line 2: depth is a number, not deep"));
    CHECK_THROWS_WITH(t.number(1, 1), ContainsSubstring("not nothing"));
    CHECK_THROWS_WITH(t.column("area"),
                      ContainsSubstring("no column area; the columns are pond, depth"));

    CHECK_THROWS_WITH(t.column("dpeth"),
                      ContainsSubstring("no column dpeth; the table has depth, which may be"));
}

TEST_CASE("a file that is not there is named") {
    CHECK_THROWS_WITH(cv::load("no-such-table.csv"),
                      ContainsSubstring("cannot read no-such-table.csv"));
}
