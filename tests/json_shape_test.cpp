// Every command that takes --json is run with it, and what it prints is read back by a small JSON
// reader of the tests' own, so a document that would not parse, or that forgets to say what wrote
// it, fails here.
#include <cctype>
#include <set>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "run.hpp"

namespace {

// A strict reader: one value, then nothing but white space. It checks the shape and gives the
// top level object's keys.
class Reader {
  public:
    explicit Reader(const std::string& text) : s_(text) {}

    bool document(std::vector<std::string>& keys) {
        skip();
        if (peek() != '{') {
            return false;
        }
        if (!object(&keys)) {
            return false;
        }
        skip();
        return i_ == s_.size();
    }

  private:
    char peek() const { return i_ < s_.size() ? s_[i_] : '\0'; }

    void skip() {
        while (i_ < s_.size() && std::isspace(static_cast<unsigned char>(s_[i_]))) {
            ++i_;
        }
    }

    bool literal(const char* word) {
        std::string w(word);
        if (s_.compare(i_, w.size(), w) != 0) {
            return false;
        }
        i_ += w.size();
        return true;
    }

    bool string(std::string* out) {
        if (peek() != '"') {
            return false;
        }
        ++i_;
        std::string text;
        while (i_ < s_.size() && s_[i_] != '"') {
            if (static_cast<unsigned char>(s_[i_]) < 0x20) {
                return false;
            }
            if (s_[i_] == '\\') {
                ++i_;
                if (i_ >= s_.size()) {
                    return false;
                }
                char e = s_[i_];
                if (e == 'u') {
                    if (i_ + 4 >= s_.size()) {
                        return false;
                    }
                    i_ += 4;
                } else if (std::string("\"\\/bfnrt").find(e) == std::string::npos) {
                    return false;
                }
            }
            text += s_[i_];
            ++i_;
        }
        if (peek() != '"') {
            return false;
        }
        ++i_;
        if (out) {
            *out = text;
        }
        return true;
    }

    bool number() {
        std::size_t start = i_;
        if (peek() == '-') {
            ++i_;
        }
        while (std::isdigit(static_cast<unsigned char>(peek())) || peek() == '.' || peek() == 'e' ||
               peek() == 'E' || peek() == '+' || peek() == '-') {
            ++i_;
        }
        return i_ > start;
    }

    bool value() {
        skip();
        char c = peek();
        if (c == '{') {
            return object(nullptr);
        }
        if (c == '[') {
            ++i_;
            skip();
            if (peek() == ']') {
                ++i_;
                return true;
            }
            while (true) {
                if (!value()) {
                    return false;
                }
                skip();
                if (peek() == ',') {
                    ++i_;
                    continue;
                }
                if (peek() == ']') {
                    ++i_;
                    return true;
                }
                return false;
            }
        }
        if (c == '"') {
            return string(nullptr);
        }
        if (c == 't') {
            return literal("true");
        }
        if (c == 'f') {
            return literal("false");
        }
        if (c == 'n') {
            return literal("null");
        }
        return number();
    }

    bool object(std::vector<std::string>* keys) {
        ++i_;
        skip();
        if (peek() == '}') {
            ++i_;
            return true;
        }
        while (true) {
            skip();
            std::string key;
            if (!string(&key)) {
                return false;
            }
            if (keys) {
                keys->push_back(key);
            }
            skip();
            if (peek() != ':') {
                return false;
            }
            ++i_;
            if (!value()) {
                return false;
            }
            skip();
            if (peek() == ',') {
                ++i_;
                continue;
            }
            if (peek() == '}') {
                ++i_;
                return true;
            }
            return false;
        }
    }

    const std::string& s_;
    std::size_t i_ = 0;
};

}  // namespace

TEST_CASE("the reader takes good JSON and refuses bad") {
    std::vector<std::string> keys;
    CHECK(Reader("{\"a\": [1, 2.5, -3e2, true, null], \"b\": {\"c\": \"d\\n\"}}\n").document(keys));
    CHECK(keys == std::vector<std::string>{"a", "b"});
    for (const char* bad : {"[1]", "{\"a\": 1,}", "{\"a\" 1}", "{\"a\": 1} x", "{\"a\": tru}",
                            "{\"a\": \"line\nbreak\"}"}) {
        INFO(bad);
        std::vector<std::string> k;
        CHECK_FALSE(Reader(bad).document(k));
    }
}

TEST_CASE("every command's document parses and says what wrote it") {
    using testing::example;
    std::string works = example("south-lagoon.ini");
    std::string climate = example("south-lagoon.csv");
    std::vector<std::vector<std::string>> runs{
        {"convert", "25"},
        {"composition", "25.7"},
        {"evaporate", "--marks", "25.7,29"},
        {"minerals"},
        {"activity", "28", "--humidity", "60"},
        {"mix", "26:100", "33:100"},
        {"rain", "28", "--depth", "0.25", "--rain", "20", "--crust", "5cm"},
        {"climate", climate},
        {"penman", climate, "--strength", "25"},
        {"season", climate},
        {"temperature", climate},
        {"pan", climate},
        {"risk", climate, example("south-lagoon-rain.csv")},
        {"design", climate, "--production", "40000"},
        {"ponds", works},
        {"capacity", works},
        {"seepage", "--conductivity", "1e-8", "--liner", "0.5", "--area", "1"},
        {"freeboard", "--works", works, "--wind", "15"},
        {"pump", "--flow", "900", "--lift", "2", "--length", "300", "--diameter", "0.4", "--volume",
         "1000"},
        {"sluice", "--gate", "0.25m2", "--drop", "0.2", "--from", "4ha", "--to", "2ha"},
        {"harvest", works},
        {"purity"},
        {"wash"},
        {"grade"},
        {"iodize", "--iodine", "30"},
        {"bittern", "--to", "35", "--volume", "1000"},
        {"log", example("south-lagoon-readings.csv"), "--works", works},
        {"check", works},
        {"cost", works},
        {"forecast", works},
        {"lifts", works},
        {"stack", "--salt", "1000", "--rain", "400"},
        {"units"},
        {"outfall", "30"},
        {"byproducts", works},
        {"rotation", works},
        {"levels", example("south-lagoon-levels.csv"), "--works", works},
        {"sensitivity", works},
        {"liner", "--conductivity", "2e-9", "--target", "1", "--area", "1"},
        {"dikes", works, "--wind", "15"},
        {"compare", climate, example("delta-flats.csv")},
        {"budget", works},
        {"biology", works},
        {"biology"},
        {"explain"},
        {"carbon", works},
        {"settling", "--area", "60ha", "--flow", "900", "--sizes", "1,5,20"},
        {"simulate", works, "--years", "1"},
        {"storm", "28", "--rain", "60", "--crust", "6cm", "--depths", "20cm,40cm"},
        {"survey", example("c1-survey.csv"), "--area", "9ha", "--depth", "0.25"},
        {"tide", example("delta-flats.ini")},
        {"winter", climate},
        {"expand", works, "--to", "45000"},
        {"haul", works, "--distance", "20km"},
        {"conveyor", "--speed", "2", "--length", "300", "--need", "500"},
        {"ship", works, "--cargo", "5000t", "--rate", "500", "--terms", "6000", "--demurrage",
         "8000"},
    };
    // every command whose usage offers --json is run here, so a new one cannot be forgotten
    std::set<std::string> covered;
    for (const auto& words : runs) {
        covered.insert(words.front());
    }
    for (const std::string& name : bl::cli::all_commands()) {
        testing::Ran help = testing::run({"help", name});
        std::string usage = help.out.substr(0, help.out.find('\n'));
        INFO(name << ": " << usage);
        CHECK((usage.find("--json") == std::string::npos || covered.count(name) == 1));
    }
    for (std::vector<std::string> words : runs) {
        words.push_back("--json");
        INFO(words.front());
        testing::Ran r = testing::run(words);
        CHECK((r.code == bl::cli::ok || r.code == bl::cli::findings));
        std::vector<std::string> keys;
        CHECK(Reader(r.out).document(keys));
        REQUIRE(keys.size() >= 2);
        CHECK(keys[0] == "generator");
        CHECK(keys[1] == "kind");
    }
}
