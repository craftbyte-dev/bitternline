#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "bitternline/climate.hpp"
#include "bitternline/date.hpp"
#include "bitternline/works.hpp"

namespace bl::levels {

/// A pond's level read off its staff gauge with its gates shut.
struct Level {
    date::Date date;
    std::string pond;
    /// The brine's depth over the floor, metres.
    double depth;
};

/// Reads a log with columns date, pond and level mm. Throws InputError naming the line of
/// anything it cannot read.
std::vector<Level> parse(std::string_view text);
std::vector<Level> load(const std::string& path);

/// What a pond's falling level says of its evaporation.
struct Pond {
    const works::Pond* pond;
    int readings;
    /// The fall a day fitted to its readings, and what Penman's equation gives its brine in the
    /// month less the rain, both metres a day, with the seepage the works file gives it added.
    double measured;
    double predicted;
    /// The measured fall over the predicted one.
    double ratio;
};

/// Sets each pond's fall against Penman's for its brine halfway between its strengths, in the
/// month most of its readings were taken. Ponds with fewer than three readings, or that the works
/// does not have, are left out.
std::vector<Pond> compare(const std::vector<Level>& log, const works::Works& w,
                          const climate::Climate& c);

}  // namespace bl::levels
