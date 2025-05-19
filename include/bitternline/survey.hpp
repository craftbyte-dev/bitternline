#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace bl::survey {

/// A spot height of a pond's floor.
struct Point {
    double x;
    double y;
    /// The floor's height above the works' datum, metres.
    double floor;
};

/// Reads a survey with columns x m, y m and floor m. Throws InputError for fewer than four
/// points, or anything it cannot read.
std::vector<Point> parse(std::string_view text);
std::vector<Point> load(const std::string& path);

/// What a survey says of a floor worked at a depth over its mean.
struct Floor {
    /// The floor's mean height and its spread, metres.
    double mean;
    double spread;
    double lowest;
    double highest;
    /// The share of the floor standing out of the brine at the working depth, and the share
    /// lying deeper than the depth and a tolerance more, where brine stands when drained.
    double dry;
    double pockets;
    /// The earth to cut from the high spots and fill into the low ones to bring the floor within
    /// the tolerance of its mean, cubic metres, each point standing for an equal share of the
    /// area.
    double cut;
    double fill;
};

/// Reads a floor surveyed over a pond of an area, worked so deep over its mean floor. Throws
/// DesignError for a depth or tolerance below nothing or an area not more than nothing.
Floor of(const std::vector<Point>& points, double area, double depth, double tolerance = 0.02);

}  // namespace bl::survey
