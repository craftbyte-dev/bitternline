#pragma once

#include <limits>
#include <string>
#include <utility>
#include <vector>

namespace bl::svg {

/// A line drawn on a chart.
struct Series {
    std::string name;
    std::vector<double> x;
    std::vector<double> y;
    /// A colour SVG knows, as "#1f6f8b".
    std::string colour = "#1f6f8b";
    bool dashed = false;
    /// Drawn as bars standing on nothing, side by side with the chart's other bars, rather than
    /// as a line.
    bool bars = false;
};

/// A level marked across a chart, as the strength salt starts at.
struct Level {
    double y;
    std::string name;
};

/// An x-y chart drawn as SVG, 720 by 480, with ticks at round numbers and a legend. A limit left
/// as NaN is taken from the data; a chart with bars always shows nothing on its y axis. Labels
/// may be given for the x ticks, as month names.
struct Chart {
    std::string title;
    std::string x_label;
    std::string y_label;
    /// Names for the x ticks, the first at x = 1, as month names; numbers when empty.
    std::vector<std::string> x_names;
    double x_min = std::numeric_limits<double>::quiet_NaN();
    double x_max = std::numeric_limits<double>::quiet_NaN();
    double y_min = std::numeric_limits<double>::quiet_NaN();
    double y_max = std::numeric_limits<double>::quiet_NaN();
    std::vector<Series> series;
    std::vector<Level> levels;

    /// The chart as a whole SVG document. Throws InputError when there is nothing to draw.
    std::string str() const;
};

/// Round numbers from `low` to `high` to put ticks at: steps of 1, 2 or 5 times a power of ten,
/// about `wanted` of them.
std::vector<double> ticks(double low, double high, int wanted = 6);

/// A colour from a palette of ten that tell apart on white, going round again after the tenth.
std::string colour(std::size_t i);

/// Text made safe to put in SVG.
std::string escape(const std::string& text);

}  // namespace bl::svg
