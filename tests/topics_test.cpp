#include "bitternline/topics.hpp"

#include <set>
#include <string>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "run.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::StartsWith;
using testing::Ran;
using testing::run;

TEST_CASE("every topic has a name, a title and a note of whole lines") {
    std::set<std::string> names;
    for (const bl::topics::Topic& t : bl::topics::all()) {
        INFO(t.name);
        CHECK(names.insert(std::string(t.name)).second);
        CHECK_FALSE(t.title.empty());
        CHECK(t.text.size() > 200);
        // notes are laid out to fit a terminal
        std::size_t start = 0;
        while (start < t.text.size()) {
            std::size_t end = t.text.find('\n', start);
            if (end == std::string_view::npos) {
                end = t.text.size();
            }
            CHECK(end - start <= 92);
            start = end + 1;
        }
    }
    CHECK(bl::topics::find(" Baume ").has_value());
    CHECK(bl::topics::all().size() == 19);
    CHECK(bl::topics::find("tide").has_value());
    CHECK(bl::topics::search("demurrage").size() == 1);
    CHECK(bl::topics::find("heat").has_value());
    CHECK_FALSE(bl::topics::find("tides").has_value());
}

TEST_CASE("explain lists the topics and prints a note") {
    Ran r = run({"explain"});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("topic         about\nbaume         degrees Baume\n"));
    CHECK_THAT(r.out, ContainsSubstring("bitternline explain TOPIC prints a note."));
    Ran b = run({"explain", "baume"});
    CHECK_THAT(b.out, StartsWith("degrees Baume\n\nA saltworks reads its brine"));
    Ran all = run({"explain", "--all"});
    CHECK_THAT(all.out, ContainsSubstring("\nthe bittern\n\n"));
    Ran j = run({"explain", "--json"});
    CHECK_THAT(j.out, ContainsSubstring("\"name\": \"seepage\""));
    Ran bad = run({"explain", "seepge"});
    CHECK(bad.code == bl::cli::usage);
    CHECK_THAT(bad.err, ContainsSubstring("no topic seepge; did you mean seepage?"));
}

TEST_CASE("topics found by a word in them") {
    auto found = bl::topics::search("Stokes");
    REQUIRE(found.size() == 1);
    CHECK(found[0].name == "settling");
    CHECK(bl::topics::search("PENMAN").size() >= 2);
    CHECK(bl::topics::search("").empty());
    Ran r = run({"explain", "--search", "magnesium"});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("topic"));
    CHECK_THAT(r.out, ContainsSubstring("bittern"));
    CHECK(run({"explain", "--search", "zeppelin"}).out == "no topic mentions zeppelin\n");
    CHECK_THAT(run({"explain", "--search", "dikes", "--json"}).out,
               ContainsSubstring("\"name\": \"costs\""));
    CHECK(run({"explain", "baume", "--search", "x"}).code == bl::cli::usage);
}
