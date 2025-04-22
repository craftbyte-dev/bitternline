#include "bitternline/units.hpp"

#include <array>
#include <cctype>
#include <cmath>
#include <string>
#include <utility>

#include "bitternline/error.hpp"
#include "bitternline/text.hpp"

namespace bl::units {
namespace {

std::string squeeze(std::string_view s) {
    std::string out;
    for (char c : s) {
        if (c != ' ') {
            out += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        }
    }
    return out;
}

/// A unit's spelling, its kind, and what takes a value in it to the held unit: value times
/// factor, plus offset.
struct Unit {
    const char* spelling;
    Kind kind;
    double factor;
    double offset = 0;
};

// how a unit is written for people, where that differs from its lower case spelling
std::string written(const char* spelling) {
    static const std::array<std::pair<const char*, const char*>, 12> cased{{
        {"c", "C"},
        {"k", "K"},
        {"f", "F"},
        {"l", "L"},
        {"l/s", "L/s"},
        {"pa", "Pa"},
        {"hpa", "hPa"},
        {"kpa", "kPa"},
        {"kw", "kW"},
        {"mw", "MW"},
        {"w", "W"},
        {"kt", "kt"},
    }};
    for (const auto& [low, shown] : cased) {
        if (std::string(low) == spelling) {
            return shown;
        }
    }
    return spelling;
}

constexpr double inch = 0.0254;
constexpr double foot = 12 * inch;
constexpr double acre = 4046.8564224;
constexpr double us_gallon = 3.785411784e-3;
constexpr double fahrenheit = 5.0 / 9.0;

constexpr std::array<Unit, 55> table{{
    {"m", Kind::length, 1},
    {"cm", Kind::length, 0.01},
    {"mm", Kind::length, 0.001},
    {"km", Kind::length, 1000},
    {"in", Kind::length, inch},
    {"ft", Kind::length, foot},
    {"mm", Kind::depth, 0.001},
    {"cm", Kind::depth, 0.01},
    {"m", Kind::depth, 1},
    {"in", Kind::depth, inch},
    {"m2", Kind::area, 1},
    {"ha", Kind::area, 1e4},
    {"km2", Kind::area, 1e6},
    {"acre", Kind::area, acre},
    {"acres", Kind::area, acre},
    {"ft2", Kind::area, foot* foot},
    {"m3", Kind::volume, 1},
    {"l", Kind::volume, 0.001},
    {"megalitres", Kind::volume, 1000},
    {"gal", Kind::volume, us_gallon},
    {"acreft", Kind::volume, acre* foot},
    {"c", Kind::temperature, 1},
    {"k", Kind::temperature, 1, -273.15},
    {"f", Kind::temperature, fahrenheit, -32 * fahrenheit},
    {"c", Kind::difference, 1},
    {"k", Kind::difference, 1},
    {"f", Kind::difference, fahrenheit},
    {"s", Kind::time, 1},
    {"min", Kind::time, 60},
    {"h", Kind::time, 3600},
    {"d", Kind::time, day},
    {"days", Kind::time, day},
    {"week", Kind::time, 7 * day},
    {"weeks", Kind::time, 7 * day},
    {"kg", Kind::mass, 1},
    {"t", Kind::mass, 1000},
    {"kt", Kind::mass, 1e6},
    {"lb", Kind::mass, 0.45359237},
    {"m3/s", Kind::flow, 1},
    {"m3/h", Kind::flow, 1.0 / 3600},
    {"m3/d", Kind::flow, 1.0 / day},
    {"l/s", Kind::flow, 0.001},
    {"gpm", Kind::flow, us_gallon / 60},
    {"m/s", Kind::speed, 1},
    {"km/h", Kind::speed, 1.0 / 3.6},
    {"kn", Kind::speed, 1852.0 / 3600},
    {"mph", Kind::speed, 0.44704},
    {"pa", Kind::pressure, 1},
    {"hpa", Kind::pressure, 100},
    {"kpa", Kind::pressure, 1000},
    {"mbar", Kind::pressure, 100},
    {"w", Kind::power, 1},
    {"kw", Kind::power, 1000},
    {"mw", Kind::power, 1e6},
    {"hp", Kind::power, 745.69987},
}};

// the unit a bare number is in, kind by kind
constexpr std::array<const char*, 12> bare{"m", "mm", "ha",   "m3",  "c",   "k",
                                           "h", "t",  "m3/h", "m/s", "kpa", "kw"};

struct Shown {
    const char* unit;
    int places;
};

constexpr std::array<Shown, 12> shown_as{{
    {"m", 2},
    {"mm", 1},
    {"ha", 2},
    {"m3", 0},
    {"C", 1},
    {"K", 1},
    {"h", 1},
    {"t", 1},
    {"m3/h", 1},
    {"m/s", 1},
    {"kPa", 1},
    {"kW", 1},
}};

const Unit* find(std::string_view spelling, Kind kind) {
    std::string s = squeeze(spelling);
    for (const Unit& u : table) {
        if (u.kind == kind && s == u.spelling) {
            return &u;
        }
    }
    return nullptr;
}

}  // namespace

const char* name(Kind kind) {
    constexpr std::array<const char*, 12> names{
        "length", "depth of water", "area", "volume", "temperature", "temperature difference",
        "time",   "mass",           "flow", "speed",  "pressure",    "power"};
    return names[static_cast<std::size_t>(kind)];
}

bool knows(std::string_view unit, Kind kind) {
    return find(unit, kind) != nullptr;
}

double parse(std::string_view input, Kind kind) {
    std::string_view t = text::trim(input);
    // the number is the longest start that reads as one
    std::size_t split = 0;
    for (std::size_t i = t.size(); i > 0; --i) {
        if (text::number(t.substr(0, i))) {
            split = i;
            break;
        }
    }
    if (split == 0) {
        throw InputError(std::string(name(kind)) + " needs a number, not " + std::string(t));
    }
    double value = *text::number(t.substr(0, split));
    std::string_view rest = text::trim(t.substr(split));
    const Unit* u = find(rest.empty() ? bare[static_cast<std::size_t>(kind)] : rest, kind);
    if (!u) {
        throw InputError(std::string(rest) + " is not a unit of " + name(kind) + ", in " +
                         std::string(t));
    }
    double held = value * u->factor + u->offset;
    if (kind == Kind::temperature && held < -273.15) {
        throw InputError(std::string(t) + " is colder than absolute zero");
    }
    return held;
}

double held(double value, std::string_view unit, Kind kind) {
    const Unit* u = find(unit, kind);
    if (!u) {
        throw InputError(std::string(unit) + " is not a unit of " + name(kind));
    }
    return value * u->factor + u->offset;
}

double express(double held, std::string_view unit, Kind kind) {
    const Unit* u = find(unit, kind);
    if (!u) {
        throw InputError(std::string(unit) + " is not a unit of " + name(kind));
    }
    return (held - u->offset) / u->factor;
}

std::vector<std::string> spellings(Kind kind) {
    std::vector<std::string> out;
    for (const Unit& u : table) {
        if (u.kind == kind) {
            out.push_back(written(u.spelling));
        }
    }
    return out;
}

std::string bare_unit(Kind kind) {
    return written(bare[static_cast<std::size_t>(kind)]);
}

const char* unit_of(Kind kind) {
    return shown_as[static_cast<std::size_t>(kind)].unit;
}

std::string figure(double held, Kind kind) {
    const Shown& s = shown_as[static_cast<std::size_t>(kind)];
    return text::fixed(express(held, s.unit, kind), s.places);
}

std::string show(double held, Kind kind) {
    if (kind == Kind::time) {
        return duration(held);
    }
    return figure(held, kind) + " " + unit_of(kind);
}

std::string duration(double seconds) {
    double a = std::abs(seconds);
    if (a < 120) {
        return text::fixed(seconds, a < 10 ? 1 : 0) + " s";
    }
    if (a < 7200) {
        return text::fixed(seconds / 60, 0) + " min";
    }
    if (a < 2 * day) {
        return text::fixed(seconds / 3600, 1) + " h";
    }
    return text::fixed(seconds / day, 1) + " d";
}

}  // namespace bl::units
