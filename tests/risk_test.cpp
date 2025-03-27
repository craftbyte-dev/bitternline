#include "bitternline/risk.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bitternline/error.hpp"
#include "run.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;
namespace rk = bl::risk;

TEST_CASE("percentiles and shares of a sorted list") {
    std::vector<double> v{1, 2, 3, 4, 5};
    CHECK_THAT(rk::percentile(v, 0.5), WithinAbs(3, 1e-12));
    CHECK_THAT(rk::percentile(v, 0.1), WithinAbs(1.4, 1e-12));
    CHECK_THAT(rk::percentile(v, 1), WithinAbs(5, 1e-12));
    CHECK_THAT(rk::share_below(v, 3), WithinAbs(0.4, 1e-12));
    CHECK_THAT(rk::share_below(v, 10), WithinAbs(1, 1e-12));
    CHECK(rk::share_below({}, 1) == 0);
    CHECK_THROWS_AS(rk::percentile({}, 0.5), bl::DesignError);
}

TEST_CASE("the example record's years on the site's evaporation") {
    bl::climate::Climate c = bl::climate::load(testing::example("south-lagoon.csv"));
    auto record = rk::load(testing::example("south-lagoon-rain.csv"));
    REQUIRE(record.size() == 24);
    CHECK(record.front().year == 2001);
    rk::Spread s = rk::spread(c, record, 0.72);
    REQUIRE(s.years.size() == 24);
    CHECK(s.tenth < s.median);
    CHECK(s.median < s.ninth);
    // each year's net is the same evaporation less its own rain
    double e = s.years[0].net + s.years[0].rain;
    for (const rk::Outcome& o : s.years) {
        CHECK_THAT(o.net + o.rain, WithinRel(e, 1e-12));
    }
}

TEST_CASE("what a record of rain cannot hold") {
    const char* head = "year,month,rain mm\n";
    auto message = [&](const std::string& body) {
        try {
            rk::parse(std::string(head) + body);
        } catch (const bl::InputError& e) {
            return std::string(e.what());
        }
        return std::string();
    };
    CHECK_THAT(message("2020,13,5\n"), ContainsSubstring("line 2: a month is 1 to 12"));
    CHECK_THAT(message("2020.5,1,5\n"), ContainsSubstring("a year is a whole number"));
    CHECK_THAT(message("2020,1,-5\n"), ContainsSubstring("rain mm is from 0"));
    CHECK_THAT(message("2020,1,5\n2020,1,6\n"),
               ContainsSubstring("line 3: month 1 of 2020 comes twice"));
    CHECK_THAT(message("2020,1,5\n"), ContainsSubstring("no rain for month 2 of 2020"));
    CHECK_THAT(message(""), ContainsSubstring("at least one year"));
    CHECK_THROWS_WITH(rk::load("no-such-record.csv"), ContainsSubstring("cannot read"));
}
