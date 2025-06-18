#include "bitternline/cli.hpp"

#include <algorithm>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bitternline/version.hpp"
#include "run.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::StartsWith;

using testing::Ran;
using testing::run;

TEST_CASE("no words shows the overview and is a usage error") {
    Ran r = run({});
    CHECK(r.code == bl::cli::usage);
    CHECK_THAT(r.err, StartsWith("usage: bitternline COMMAND"));
    for (const std::string& name : bl::cli::all_commands()) {
        CHECK_THAT(r.err, ContainsSubstring("  " + name + " "));
    }
}

TEST_CASE("every command is listed once in the overview") {
    auto listed = bl::cli::listed_commands();
    auto all = bl::cli::all_commands();
    std::sort(listed.begin(), listed.end());
    std::sort(all.begin(), all.end());
    CHECK(listed == all);
    CHECK(std::adjacent_find(listed.begin(), listed.end()) == listed.end());
}

TEST_CASE("help, a command's help and the version") {
    Ran r = run({"help"});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, ContainsSubstring("Planning and running a solar saltworks"));
    r = run({"help", "convert"});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("usage: bitternline convert STRENGTH"));
    CHECK(run({"convert", "--help"}).out == r.out);
    CHECK(run({"help", "nothing"}).code == bl::cli::usage);
    r = run({"--version"});
    CHECK(r.out == std::string("bitternline ") + bl::version + "\n");
}

TEST_CASE("every command's help at once, and the version as a document") {
    Ran all = run({"help", "--all"});
    CHECK(all.code == bl::cli::ok);
    for (const std::string& name : bl::cli::all_commands()) {
        CHECK_THAT(all.out, ContainsSubstring("usage: bitternline " + name + " "));
    }
    Ran v = run({"--version", "--json"});
    CHECK_THAT(v.out, ContainsSubstring(std::string("\"version\": \"") + bl::version + "\""));
    CHECK_THAT(v.out, ContainsSubstring("\"commands\": " +
                                        std::to_string(bl::cli::all_commands().size())));
}

TEST_CASE("units lists every kind") {
    Ran r = run({"units"});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, ContainsSubstring("area"));
    CHECK_THAT(r.out, ContainsSubstring("m2 ha km2 acre acres ft2"));
    CHECK_THAT(r.out, ContainsSubstring("A brine's strength is written as degrees Baume"));
    CHECK_THAT(run({"units", "--json"}).out, ContainsSubstring("\"bare\": \"mm\""));
}

TEST_CASE("a mistyped option, help topic, pond or column is met with the nearest") {
    Ran opt = run({"convert", "25", "--sclae", "rational"});
    CHECK(opt.code == bl::cli::usage);
    CHECK_THAT(opt.err, ContainsSubstring("no option --sclae; did you mean --scale?"));
    Ran far = run({"convert", "25", "--zzzzzz"});
    CHECK_THAT(far.err, ContainsSubstring("no option --zzzzzz\n"));
    Ran help = run({"help", "harvset"});
    CHECK_THAT(help.err, ContainsSubstring("no command harvset; did you mean harvest?"));
}

TEST_CASE("a mistyped command is named and the nearest offered") {
    Ran r = run({"convrt", "25"});
    CHECK(r.code == bl::cli::usage);
    CHECK_THAT(r.err, StartsWith("bitternline: no command convrt; did you mean convert?"));
}

TEST_CASE("convert gives a strength in every measure") {
    Ran r = run({"convert", "25.7"});
    CHECK(r.code == bl::cli::ok);
    CHECK(r.out ==
          "strength          25.70 Be\n"
          "specific gravity  1.2154 at 20 C\n"
          "salinity          275.5 g/kg\n"
          "in a litre        334.2 g at 20 C\n"
          "density           1213.2 kg/m3 at 20 C\n");
    CHECK_THAT(run({"convert", "1.2154sg"}).out, StartsWith("strength          25.70 Be\n"));
    CHECK_THAT(run({"convert", "35ppt", "--at", "30"}).out,
               ContainsSubstring("in a litre        35.7 g at 30 C"));
    CHECK_THAT(run({"convert", "25.7", "--scale", "rational"}).out,
               StartsWith("strength          25.58 Be (rational)\n"));
}

TEST_CASE("convert refuses what it cannot read") {
    Ran r = run({"convert", "strong"});
    CHECK(r.code == bl::cli::usage);
    CHECK_THAT(r.err, StartsWith("bitternline convert: the strength: a brine's strength needs"));
    CHECK_THAT(r.err, ContainsSubstring("usage: bitternline convert STRENGTH"));
    CHECK(run({"convert"}).code == bl::cli::usage);
    CHECK(run({"convert", "25", "--scale", "metric"}).code == bl::cli::usage);
    CHECK(run({"convert", "25", "--colour", "red"}).code == bl::cli::usage);
    CHECK(run({"convert", "25", "--at", "hot"}).code == bl::cli::usage);
}

TEST_CASE("correct takes a warm reading to its reference") {
    Ran r = run({"correct", "25.2", "--at", "32"});
    CHECK(r.code == bl::cli::ok);
    CHECK_THAT(r.out, StartsWith("read        25.20 Be (1.2104 sg) at 32.0 C\n"));
    CHECK_THAT(r.out, ContainsSubstring("corrected   25.82 Be (1.2167 sg) at 20.0 C"));
    CHECK_THAT(r.out, ContainsSubstring("correction  0.62 Be"));
    // the gravity as shown, to four places, lands within a hundredth of a degree
    CHECK_THAT(run({"correct", "1.2104sg", "--at", "32"}).out,
               ContainsSubstring("corrected   25.83 Be (1.2167 sg)"));
    CHECK(run({"correct", "25.2Be", "--at", "32"}).out == r.out);
    // read cold, it is corrected down
    CHECK_THAT(run({"correct", "25.2", "--at", "10"}).out, ContainsSubstring("correction  -0."));
    CHECK_THAT(run({"correct", "25.2", "--at", "20", "--reference", "15.56"}).out,
               ContainsSubstring("at 15.6 C"));
}

TEST_CASE("correct refuses what it cannot read") {
    CHECK(run({"correct", "25.2"}).code == bl::cli::usage);
    CHECK(run({"correct", "25.2g/kg", "--at", "30"}).code == bl::cli::usage);
    CHECK(run({"correct", "xBe", "--at", "30"}).code == bl::cli::usage);
    CHECK(run({"correct", "xsg", "--at", "30"}).code == bl::cli::usage);
    CHECK(run({"correct", "25", "--at", "30", "--glass", "1"}).code == bl::cli::usage);
    Ran r = run({"correct", "25.2", "--at", "75"});
    CHECK(r.code == bl::cli::failed);
    CHECK_THAT(r.err, ContainsSubstring("between -10 and 60 C"));
    // a reading past the scale's end is a word misread
    CHECK(run({"correct", "150", "--at", "20"}).code == bl::cli::usage);
}

TEST_CASE("help as a document, and a bash completion script") {
    Ran j = run({"help", "--json"});
    CHECK(j.code == bl::cli::ok);
    CHECK_THAT(j.out, ContainsSubstring("\"kind\": \"commands\""));
    CHECK_THAT(j.out, ContainsSubstring("\"name\": \"harvest\",\n      \"group\": \"salt\""));
    Ran c = run({"completion"});
    CHECK(c.code == bl::cli::ok);
    CHECK_THAT(c.out, StartsWith("# bash completion for bitternline"));
    CHECK_THAT(c.out, ContainsSubstring("complete -F _bitternline bitternline\n"));
    // every command is offered, and each one's own options
    for (const std::string& name : bl::cli::all_commands()) {
        CHECK_THAT(c.out, ContainsSubstring("        " + name + ") COMPREPLY="));
    }
    CHECK_THAT(c.out, ContainsSubstring("convert) COMPREPLY=($(compgen -W \"--at --scale --json "
                                        "--help\""));
    CHECK(run({"completion", "bash"}).out == c.out);
    CHECK(run({"completion", "zsh"}).code == bl::cli::usage);
}

TEST_CASE("a missing word is named for what it is") {
    CHECK_THAT(run({"convert"}).err, StartsWith("bitternline convert: give the strength\n"));
    CHECK_THAT(run({"correct", "--at", "30"}).err,
               StartsWith("bitternline correct: give the reading"));
    CHECK_THAT(run({"ponds"}).err, StartsWith("bitternline ponds: give the file\n"));
}

TEST_CASE("every option a command takes is named in its usage") {
    // a command that does not refuse --json or --csv as unknown takes it, so its usage says so
    for (const std::string& name : bl::cli::all_commands()) {
        Ran help = run({"help", name});
        std::string usage = help.out.substr(0, help.out.find('\n'));
        for (const char* option : {"--json", "--csv"}) {
            Ran r = run({name, option});
            bool refused = r.err.find(std::string("no option ") + option) != std::string::npos;
            INFO(name << " " << option << ": " << r.err);
            CHECK(refused == (usage.find(option) == std::string::npos));
        }
    }
}
