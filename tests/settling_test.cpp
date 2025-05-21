#include "bitternline/settling.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bitternline/error.hpp"
#include "run.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::StartsWith;
using Catch::Matchers::WithinRel;
namespace st = bl::settling;

TEST_CASE("grains sink by Stokes's law") {
    // fine sand of 0.1 mm at 2650 kg/m3 in fresh water: some 9 mm a second
    double v = st::speed(1e-4, 2650, 0, 20);
    CHECK(v > 0.008);
    CHECK(v < 0.0095);
    // twice the size, four times as fast
    CHECK_THAT(st::speed(2e-4, 2650, 0, 20), WithinRel(4 * v, 1e-12));
    // brine is denser and thicker, so the same grain sinks slower in it
    CHECK(st::speed(1e-4, 2650, 270) < v);
    CHECK_THROWS_WITH(st::speed(2e-3, 2650), ContainsSubstring("under a millimetre"));
    CHECK_THROWS_WITH(st::speed(1e-5, 900), ContainsSubstring("floats"));
}

TEST_CASE("a basin holds back by Hazen's overflow rate") {
    // a flow of 1 m3/s over 10 ha is 1e-5 m/s
    CHECK_THAT(st::held(5e-6, 1e5, 1), WithinRel(0.5, 1e-12));
    CHECK(st::held(1e-3, 1e5, 1) == 1);
    CHECK_THROWS_AS(st::held(1e-5, 0, 1), bl::DesignError);
}

TEST_CASE("settling in the example's intake pond") {
    testing::Ran r = testing::run({"settling", "--area", "60ha", "--flow", "900"});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("a basin of 60.0 ha passing 900 m3 an hour"));
    CHECK_THAT(r.out, ContainsSubstring("clay"));
    testing::Ran j = testing::run(
        {"settling", "--area", "60ha", "--flow", "900", "--sizes", "1,5,20", "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"size_um\": 20.0"));
    CHECK(testing::run({"settling", "--area", "60ha"}).code == bl::cli::usage);
}
