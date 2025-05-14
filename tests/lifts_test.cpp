#include "bitternline/lifts.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bitternline/error.hpp"
#include "run.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::StartsWith;
using Catch::Matchers::WithinAbs;
namespace lf = bl::lifts;

TEST_CASE("the example's brine runs down until it is pumped up to the crystallizers") {
    bl::works::Works w = bl::works::load(testing::example("south-lagoon.ini"));
    bl::climate::Climate c = bl::climate::load(w.climate);
    auto t = lf::transfers(w, c);
    REQUIRE(t.size() == 11);
    // the sea a little below the intake pond's surface, so its seawater is pumped up
    CHECK(t[0].from == nullptr);
    CHECK(t[0].to->name == "I1");
    CHECK_THAT(t[0].head, WithinAbs(0.3 + 0.8 + 0.6, 1e-9));
    CHECK(t[0].energy > 0);
    CHECK(t[1].from->name == "I1");
    CHECK(t[1].head < 0);
    CHECK(t[1].energy == 0);
    int pumped = 0;
    for (const lf::Transfer& x : t) {
        if (x.head > 0 && x.from) {
            ++pumped;
            CHECK(x.to->stage == bl::works::Stage::crystallizer);
            CHECK_THAT(x.head, WithinAbs(0.45, 1e-9));
            CHECK(x.energy > 0);
        }
        CHECK(x.volume > 0);
    }
    CHECK(pumped == 3);
    CHECK_THROWS_AS(lf::transfers(w, c, 0), bl::DesignError);
}

TEST_CASE("lifts lists the transfers and the energy to pump") {
    testing::Ran r = testing::run({"lifts", testing::example("south-lagoon.ini")});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("south lagoon saltworks at its capacity\n\n"
                                 "from  to  head m  brine m3  how         energy kWh\n"
                                 "sea   I1    1.70   2543171  pumped           17189\n"
                                 "I1    P1   -0.40   1662243  by gravity\n"));
    CHECK_THAT(r.out, ContainsSubstring("P4    C1    0.45     62598  pumped             132\n"));
    // a crystallizer lets out less bittern than the brine it took in
    CHECK_THAT(r.out, ContainsSubstring("C1    B1   -0.35     22439  by gravity\n"));
    CHECK_THAT(r.out, ContainsSubstring("pumped"));
    CHECK_THAT(r.out, ContainsSubstring("by gravity"));
    testing::Ran j = testing::run(
        {"lifts", testing::example("south-lagoon.ini"), "--efficiency", "60", "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"energy_kwh\": "));
    CHECK(testing::run({"lifts", testing::example("south-lagoon.ini"), "--efficiency", "0"}).code ==
          bl::cli::usage);
}
