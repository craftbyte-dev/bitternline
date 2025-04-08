#include "bitternline/earthworks.hpp"

#include <cmath>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "bitternline/error.hpp"
#include "run.hpp"

using Catch::Matchers::WithinRel;
namespace ew = bl::earthworks;

TEST_CASE("the dikes of the example works") {
    bl::works::Works w = bl::works::load(testing::example("south-lagoon.ini"));
    auto d = ew::dikes(w, 15);
    REQUIRE(d.size() == 9);
    for (const ew::Dike& x : d) {
        INFO(x.pond->name);
        CHECK(x.height > x.pond->depth);
        CHECK_THAT(x.length, WithinRel(2 * std::sqrt(x.pond->area), 1e-12));
        CHECK_THAT(x.earth, WithinRel((3 * x.height + 3 * x.height * x.height) * x.length, 1e-12));
    }
    // the big intake pond has the longest dikes
    CHECK(d[0].length > d[5].length);
    // a fiercer wind wants higher dikes
    CHECK(ew::dikes(w, 25)[0].height > d[0].height);
    CHECK_THROWS_AS(ew::dikes(w, 15, {0, 3, 0.1}), bl::DesignError);
}
