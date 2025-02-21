#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "bitternline/date.hpp"
#include "bitternline/works.hpp"

namespace bl::readings {

/// One hydrometer reading from a works' log.
struct Reading {
    date::Date date;
    std::string pond;
    /// The specific gravity the hydrometer showed, and the brine's temperature where it was read.
    double shown;
    double celsius;
    /// The strength corrected to 20 C, degrees Baume, and the salinity it means.
    double baume;
    double salinity;
    int line;
};

/// Reads a log with columns date (2025-06-14), pond, reading (degrees Baume, or a specific gravity
/// as 1.21sg) and temperature c, correcting each reading to 20 C. Throws InputError naming the
/// line of anything it cannot read.
std::vector<Reading> parse(std::string_view text);

/// Reads a log file; an InputError names the file.
std::vector<Reading> load(const std::string& path);

/// What a pond's readings say.
struct Pond {
    std::string name;
    /// How many readings it has, and the last of them.
    int count;
    Reading last;
    /// How fast its strength is rising, degrees Baume a day, fitted over the last days read.
    double rate;
    /// The strengths the works file says it takes brine in at and passes it on at, if it knows it.
    std::optional<double> in;
    std::optional<double> out;
    /// What a salt maker should look at.
    std::vector<std::string> findings;
};

/// Reviews the log pond by pond, in the works' train order when a works is given, else by name.
/// The rate is fitted to the readings of the last `days` days. With a works, a pond reading a
/// degree under the strength it takes brine in at, or over the strength it passes it on at, is
/// named, as is one weakening by more than `falling` degrees a day, and a pond the works does not
/// have.
std::vector<Pond> review(const std::vector<Reading>& log, const works::Works* w = nullptr,
                         int days = 7, double falling = 0.3);

}  // namespace bl::readings
