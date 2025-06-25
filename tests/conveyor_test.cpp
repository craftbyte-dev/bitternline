#include "bitternline/conveyor.hpp"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bitternline/error.hpp"
#include "run.hpp"

using Catch::Approx;
using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::StartsWith;
namespace cv = bl::conveyor;

TEST_CASE("a flat belt's section and what it carries") {
    cv::Belt b{0.8, 2.0, 200};
    cv::Carry c = cv::of(b);
    // DIN 22101's sections for 800 mm: about 0.069 m2 at 30 and 15 degrees, 0.081 at 35 and 20
    CHECK(c.area == Approx(0.081).margin(0.002));
    cv::Belt shallow{0.8, 2.0, 200, 0, 30, 15};
    CHECK(cv::of(shallow).area == Approx(0.069).margin(0.002));
    CHECK(c.incline == 0);
    CHECK(c.rate == Approx(c.area * 2 * 1250));
    CHECK(c.power > 0);
    // twice the speed carries twice the salt
    b.speed = 4;
    CHECK(cv::of(b).rate == Approx(2 * c.rate));
}

TEST_CASE("a slope carries less and lifting takes power") {
    cv::Belt flat{0.65, 2.0, 150};
    cv::Belt up = flat;
    up.lift = 30;
    cv::Carry f = cv::of(flat);
    cv::Carry u = cv::of(up);
    CHECK(u.incline == Approx(11.537).margin(0.01));
    CHECK(u.rate < f.rate);
    CHECK(u.rate > 0.9 * f.rate);
    CHECK(u.power > 2 * f.power);
    up.lift = 60;
    CHECK_THROWS_WITH(cv::of(up), ContainsSubstring("steeper than 18 degrees"));
}

TEST_CASE("the narrowest standard belt for a rate") {
    cv::Belt b{0.4, 2.0, 200};
    double small = cv::of(b).rate;
    CHECK(cv::width_for(small, b) == 0.4);
    CHECK(cv::width_for(small * 1.01, b) == 0.5);
    CHECK_FALSE(cv::width_for(1e5, b).has_value());
    CHECK_THROWS_AS(cv::width_for(0, b), bl::DesignError);
}

TEST_CASE("what a belt cannot be") {
    CHECK_THROWS_AS(cv::of({0.2, 2, 100}), bl::DesignError);
    CHECK_THROWS_AS(cv::of({0.8, 0, 100}), bl::DesignError);
    CHECK_THROWS_AS(cv::of({0.8, 2, 100, 100}), bl::DesignError);
    cv::Belt b{0.8, 2, 100};
    b.trough = 95;
    CHECK_THROWS_AS(cv::of(b), bl::DesignError);
    b = {0.8, 2, 100};
    b.efficiency = 1.5;
    CHECK_THROWS_AS(cv::of(b), bl::DesignError);
}

TEST_CASE("conveyor gives a belt's rate and power, and sizes one") {
    testing::Ran r = testing::run(
        {"conveyor", "--width", "800mm", "--speed", "2", "--length", "300", "--lift", "12"});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("belt "));
    CHECK_THAT(r.out, ContainsSubstring("t/h"));
    testing::Ran need =
        testing::run({"conveyor", "--speed", "2", "--length", "300", "--need", "800", "--json"});
    CHECK(need.code == bl::cli::ok);
    CHECK_THAT(need.out, ContainsSubstring("\"width_m\": 1"));
    testing::Ran wide = testing::run(
        {"conveyor", "--width", "500mm", "--speed", "2", "--length", "300", "--need", "600"});
    CHECK(wide.code == bl::cli::findings);
    CHECK_THAT(wide.out, ContainsSubstring("too narrow"));
    CHECK(testing::run({"conveyor", "--speed", "2", "--length", "300"}).code == bl::cli::usage);
}
