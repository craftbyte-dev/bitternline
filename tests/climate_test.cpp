#include "bitternline/climate.hpp"

#include <cmath>
#include <string>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bitternline/error.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;
namespace cl = bl::climate;

namespace {

// a dry Mediterranean coast, rounded
const char* coast =
    "# site: south lagoon\n"
    "# latitude: 37.5\n"
    "# elevation: 2\n"
    "# wind height: 10\n"
    "month,temperature c,humidity %,wind m/s,sunshine h,rain mm,pan mm\n"
    "Jan,11.5,77,4.6,5.1,62,45\n"
    "Feb,12.2,75,4.8,6.0,48,58\n"
    "Mar,14.1,73,4.9,7.0,40,92\n"
    "Apr,16.4,71,4.7,8.1,35,121\n"
    "May,20.0,69,4.3,9.6,20,170\n"
    "Jun,24.2,66,4.4,11.0,7,214\n"
    "Jul,27.1,64,4.6,11.9,1,251\n"
    "Aug,27.5,65,4.4,11.1,4,228\n"
    "Sep,24.6,69,4.2,8.9,22,160\n"
    "Oct,20.4,73,4.1,7.1,55,107\n"
    "Nov,16.0,76,4.4,5.8,70,62\n"
    "Dec,12.8,78,4.6,4.9,74,44\n";

std::string with(const std::string& line, const std::string& by) {
    std::string t = coast;
    t.replace(t.find(line), line.size(), by);
    return t;
}

}  // namespace

TEST_CASE("a climate table with its site's particulars") {
    cl::Climate c = cl::parse(coast);
    CHECK(c.site == "south lagoon");
    CHECK_THAT(c.latitude, WithinAbs(37.5, 1e-12));
    CHECK_THAT(c.elevation, WithinAbs(2, 1e-12));
    CHECK_THAT(c.wind_height, WithinAbs(10, 1e-12));
    CHECK_THAT(c.months[6].temperature, WithinAbs(27.1, 1e-12));
    CHECK_THAT(c.months[6].humidity, WithinAbs(0.64, 1e-12));
    CHECK_THAT(c.months[0].rain, WithinAbs(0.062, 1e-12));
    CHECK(std::isnan(c.months[0].radiation));
    CHECK_THAT(c.annual_rain(), WithinAbs(0.438, 1e-9));
    CHECK_THAT(c.annual_pan(), WithinAbs(1.552, 1e-9));
    CHECK_THAT(c.mean_temperature(), WithinAbs(18.9, 0.01));
}

TEST_CASE("months by number, by name, and in any order") {
    std::string t = with("Jan,", "1,");
    t = with("Feb,12.2", "february,12.2");
    cl::Climate c = cl::parse(t);
    CHECK_THAT(c.months[1].temperature, WithinAbs(12.2, 1e-12));
    CHECK(cl::days_in(2) == 28);
    CHECK(cl::month_name(12) == "Dec");
    CHECK_THROWS_AS(cl::days_in(13), bl::InputError);
}

TEST_CASE("radiation in place of sunshine, and no pan") {
    std::string t =
        "month,temperature c,humidity %,wind m/s,radiation mj/m2,rain mm\n"
        "1,26,70,3,22,10\n2,26,70,3,22,10\n3,26,70,3,22,10\n4,26,70,3,22,10\n"
        "5,26,70,3,22,10\n6,26,70,3,22,10\n7,26,70,3,22,10\n8,26,70,3,22,10\n"
        "9,26,70,3,22,10\n10,26,70,3,22,10\n11,26,70,3,22,10\n12,26,70,3,22,10\n";
    cl::Climate c = cl::parse(t);
    CHECK_THAT(c.months[3].radiation, WithinAbs(22, 1e-12));
    CHECK(std::isnan(c.months[3].sunshine));
    CHECK(std::isnan(c.annual_pan()));
    CHECK_THAT(c.wind_height, WithinAbs(2, 1e-12));
}

TEST_CASE("a climate table in Fahrenheit, knots and inches") {
    std::string t = "month,temperature f,humidity %,wind kn,sunshine h,rain in,pan in\n";
    for (int m = 1; m <= 12; ++m) {
        t += std::to_string(m) + ",86,60,10,9,1,8\n";
    }
    cl::Climate c = cl::parse(t);
    CHECK_THAT(c.months[0].temperature, WithinAbs(30, 1e-9));
    CHECK_THAT(c.months[0].wind, WithinAbs(5.144444, 1e-5));
    CHECK_THAT(c.months[0].rain, WithinAbs(0.0254, 1e-9));
    CHECK_THAT(c.months[0].pan, WithinAbs(0.2032, 1e-9));
    std::string both = "month,temperature c,temperature f,humidity %,wind m/s,sunshine h,rain mm\n";
    CHECK_THROWS_WITH(cl::parse(both), ContainsSubstring("give temperature c or temperature f, not "
                                                         "both"));
    std::string none = "month,humidity %,wind m/s,sunshine h,rain mm\n";
    CHECK_THROWS_WITH(cl::parse(none),
                      ContainsSubstring("needs a temperature column, in one of c, f"));
}

TEST_CASE("an intake whose strength changes through the year") {
    std::string t = "month,temperature c,humidity %,wind m/s,sunshine h,rain mm,intake ppt\n";
    for (int m = 1; m <= 12; ++m) {
        t += std::to_string(m) + ",20,60,3,8,10," + (m <= 3 ? "18" : "36") + "\n";
    }
    cl::Climate c = cl::parse(t);
    CHECK_THAT(c.months[0].intake, WithinAbs(18, 1e-12));
    CHECK_THAT(c.months[6].intake, WithinAbs(36, 1e-12));
    CHECK(std::isnan(cl::parse(coast).months[0].intake));
    std::string bad = t;
    bad.replace(bad.find(",18\n"), 4, ",900\n");
    CHECK_THROWS_WITH(cl::parse(bad), ContainsSubstring("intake ppt is from 1 to 300"));
    // and it is written back out
    CHECK_THAT(cl::parse(cl::str(c)).months[0].intake, WithinAbs(18, 1e-9));
}

TEST_CASE("the days a month rains on") {
    std::string t = "month,temperature c,humidity %,wind m/s,sunshine h,rain mm,rain days\n";
    for (int m = 1; m <= 12; ++m) {
        t += std::to_string(m) + ",20,60,3,8,30,4\n";
    }
    cl::Climate c = cl::parse(t);
    CHECK_THAT(c.months[0].rain_days, WithinAbs(4, 1e-12));
    CHECK(std::isnan(cl::parse(coast).months[0].rain_days));
    std::string bad = t;
    bad.replace(bad.find(",30,4\n"), 6, ",30,40\n");
    CHECK_THROWS_WITH(cl::parse(bad), ContainsSubstring("rain days is a whole number"));
    CHECK_THAT(cl::parse(cl::str(c)).months[5].rain_days, WithinAbs(4, 1e-12));
}

TEST_CASE("a climate written out reads back as itself") {
    cl::Climate c = cl::parse(coast);
    cl::Climate back = cl::parse(cl::str(c));
    CHECK(back.site == c.site);
    CHECK_THAT(back.latitude, WithinAbs(c.latitude, 1e-9));
    CHECK_THAT(back.wind_height, WithinAbs(c.wind_height, 1e-9));
    for (std::size_t i = 0; i < 12; ++i) {
        CHECK_THAT(back.months[i].temperature, WithinAbs(c.months[i].temperature, 1e-9));
        CHECK_THAT(back.months[i].humidity, WithinAbs(c.months[i].humidity, 1e-9));
        CHECK_THAT(back.months[i].rain, WithinAbs(c.months[i].rain, 1e-9));
        CHECK_THAT(back.months[i].pan, WithinAbs(c.months[i].pan, 1e-9));
    }
}

TEST_CASE("a climate shifted warmer, drier and windier") {
    cl::Climate c = cl::parse(coast);
    cl::Shift s;
    s.warmer = 2;
    s.rain = 0.8;
    s.wind = 1.1;
    s.humidity = 40;
    cl::Climate w = cl::shifted(c, s);
    CHECK_THAT(w.months[6].temperature, WithinAbs(29.1, 1e-9));
    CHECK_THAT(w.months[0].rain, WithinAbs(0.062 * 0.8, 1e-12));
    CHECK_THAT(w.months[0].wind, WithinAbs(4.6 * 1.1, 1e-12));
    // humidity is kept within its bounds, and nobody measured the new climate's pan
    CHECK_THAT(w.months[0].humidity, WithinAbs(1, 1e-12));
    CHECK(std::isnan(w.annual_pan()));
    cl::Shift bad;
    bad.rain = -1;
    CHECK_THROWS_AS(cl::shifted(c, bad), bl::InputError);
}

TEST_CASE("what a climate table cannot say") {
    CHECK_THROWS_WITH(cl::parse(with("Mar,", "Feb,")),
                      ContainsSubstring("line 8: Feb comes twice"));
    CHECK_THROWS_WITH(cl::parse(with("Dec,12.8,78,4.6,4.9,74,44\n", "")),
                      ContainsSubstring("Dec is missing"));
    CHECK_THROWS_WITH(cl::parse(with("Jul,27.1,64", "Jul,27.1,140")),
                      ContainsSubstring("humidity % is from 0 to 100, not 140.0"));
    CHECK_THROWS_WITH(cl::parse(with("Jul,", "Julember,")),
                      ContainsSubstring("a month is 1 to 12 or its name, not Julember"));
    CHECK_THROWS_WITH(cl::parse(with("Jul,", "13,")), ContainsSubstring("not 13"));
    CHECK_THROWS_WITH(cl::parse(with("# latitude: 37.5", "# latitude: north")),
                      ContainsSubstring("line 2: latitude is a number, not north"));
    CHECK_THROWS_WITH(cl::parse(with("# latitude: 37.5", "# latitude: 80")),
                      ContainsSubstring("latitude is from -66 to 66"));
    CHECK_THROWS_WITH(cl::parse(with("sunshine h", "cloud")),
                      ContainsSubstring("needs a sunshine h or a radiation"));
    CHECK_THROWS_WITH(
        cl::parse(with("sunshine h,rain mm,pan mm", "sunshine h,rain mm,radiation mj/m2")),
        ContainsSubstring("not both"));
    CHECK_THROWS_WITH(cl::load("no-such-climate.csv"),
                      ContainsSubstring("cannot read no-such-climate.csv"));
}

TEST_CASE("a misspelt month is offered the nearest, never taken as it") {
    CHECK_THROWS_WITH(cl::parse(with("Sep,", "Septembr,")),
                      ContainsSubstring("not Septembr; did you mean september?"));
    // Juyl is as near June as July, so nothing is offered rather than a guess
    CHECK_THROWS_WITH(cl::parse(with("Jul,", "Juyl,")),
                      Catch::Matchers::EndsWith("its name, not Juyl"));
}
