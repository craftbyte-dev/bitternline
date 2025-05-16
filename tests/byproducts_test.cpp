#include "bitternline/byproducts.hpp"

#include <map>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bitternline/error.hpp"
#include "run.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::StartsWith;
using Catch::Matchers::WithinRel;
namespace bp = bl::byproducts;

TEST_CASE("what the example works could draw off besides its salt") {
    bl::works::Works w = bl::works::load(testing::example("south-lagoon.ini"));
    bl::climate::Climate c = bl::climate::load(w.climate);
    std::map<std::string, double> t;
    for (const bp::Product& p : bp::of(w, c)) {
        t[p.name] = p.tonnes;
    }
    REQUIRE(t.size() == 5);
    // some 1.5 kg of gypsum a cubic metre of seawater, half of it dug out
    CHECK(t["gypsum"] > 1000);
    CHECK(t["gypsum"] < 3000);
    CHECK(t["brine shrimp cysts"] > 0);
    CHECK(t["magnesia"] > t["potash"]);
    CHECK(t["bromine"] > 0);
    CHECK(t["bromine"] < t["potash"]);
    bp::Recovery none;
    none.gypsum = 0;
    none.cysts_per_ha = 0;
    none.magnesia = 0;
    none.potash = 0;
    none.bromine = 0;
    for (const bp::Product& p : bp::of(w, c, none)) {
        CHECK(p.tonnes == 0);
    }
    bp::Recovery bad;
    bad.potash = 2;
    CHECK_THROWS_AS(bp::of(w, c, bad), bl::DesignError);
}

TEST_CASE("byproducts lists the tonnes a year") {
    testing::Ran r = testing::run({"byproducts", testing::example("south-lagoon.ini")});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("south lagoon saltworks at its capacity, besides its salt\n\n"));
    CHECK_THAT(r.out, ContainsSubstring("brine shrimp cysts"));
    testing::Ran j = testing::run({"byproducts", testing::example("south-lagoon.ini"), "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"product\": \"bromine\""));
}
