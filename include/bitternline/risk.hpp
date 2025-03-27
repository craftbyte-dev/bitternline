#pragma once

#include <array>
#include <string>
#include <string_view>
#include <vector>

#include "bitternline/climate.hpp"

namespace bl::risk {

/// A year of rain from a gauge's record, metres in each month.
struct Year {
    int year;
    std::array<double, 12> rain;
};

/// Reads a record with columns year, month and rain mm, every month of every year given once.
/// Throws InputError naming the line of anything amiss.
std::vector<Year> parse(std::string_view text);
std::vector<Year> load(const std::string& path);

/// One year of the record on the site's mean evaporation.
struct Outcome {
    int year;
    /// The rain over the year, and the net evaporation from a pond of the brine, metres.
    double rain;
    double net;
};

/// How the record's years come out.
struct Spread {
    /// Each year, in the record's order.
    std::vector<Outcome> years;
    /// The net evaporation that one year in ten falls below, half the years fall below, and nine
    /// in ten fall below, metres.
    double tenth;
    double median;
    double ninth;
};

/// Works out each year's net evaporation from a pond of brine of a water activity, the site's
/// mean evaporation less that year's rain. Throws DesignError for an empty record.
Spread spread(const climate::Climate& c, const std::vector<Year>& record,
              double water_activity = 1);

/// The share of a sorted list of values below a value.
double share_below(const std::vector<double>& sorted, double value);

/// The value a share of a sorted list falls below, read between neighbours.
double percentile(const std::vector<double>& sorted, double share);

}  // namespace bl::risk
