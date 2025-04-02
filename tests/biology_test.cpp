#include "bitternline/biology.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bitternline/brine.hpp"
#include "run.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::StartsWith;
namespace bi = bl::biology;

TEST_CASE("life along the strengths of a pond train") {
    auto sea = bi::living(36);
    REQUIRE(sea.size() == 1);
    CHECK(sea[0].name == "fish and seagrass");
    auto concentrator = bi::living(120);
    CHECK(concentrator.size() == 3);
    // a crystallizer just past the salt's start, near 340 g/L
    auto crystallizer = bi::living(bl::brine::grams_per_litre(bl::brine::from_baume(26), 20));
    REQUIRE(crystallizer.size() == 2);
    CHECK(crystallizer[1].name == "halophilic archaea");
    CHECK(bi::living(400).empty());
    for (const bi::Life& l : bi::all()) {
        CHECK(l.from < l.to);
        CHECK_FALSE(l.role.empty());
    }
}

TEST_CASE("biology of the example's ponds") {
    testing::Ran r = testing::run({"biology", testing::example("south-lagoon.ini")});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("pond  mean Be  g/L"));
    CHECK_THAT(r.out, ContainsSubstring("I1        4.2"));
    CHECK_THAT(r.out, ContainsSubstring("halophilic archaea"));
    testing::Ran all = testing::run({"biology"});
    CHECK_THAT(all.out, ContainsSubstring("brine shrimp"));
    CHECK_THAT(all.out, ContainsSubstring("Artemia grazing the algae"));
    testing::Ran j = testing::run({"biology", testing::example("south-lagoon.ini"), "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"kind\": \"biology\""));
}
