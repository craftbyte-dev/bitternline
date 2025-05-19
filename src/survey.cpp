#include "bitternline/survey.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>

#include "bitternline/csv.hpp"
#include "bitternline/error.hpp"

namespace bl::survey {

std::vector<Point> parse(std::string_view text) {
    csv::Table t = csv::parse(text);
    std::size_t x = t.column("x m");
    std::size_t y = t.column("y m");
    std::size_t f = t.column("floor m");
    std::vector<Point> out;
    for (std::size_t r = 0; r < t.size(); ++r) {
        Point p{t.number(r, x), t.number(r, y), t.number(r, f)};
        if (!(p.floor > -50 && p.floor < 50)) {
            throw InputError("floor m is from -50 to 50 about the datum", t.line(r));
        }
        out.push_back(p);
    }
    if (out.size() < 4) {
        throw InputError("a survey has at least four points");
    }
    return out;
}

std::vector<Point> load(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        throw InputError("cannot read " + path);
    }
    std::ostringstream text;
    text << in.rdbuf();
    try {
        return parse(text.str());
    } catch (const InputError& e) {
        throw e.from(path);
    }
}

Floor of(const std::vector<Point>& points, double area, double depth, double tolerance) {
    if (points.empty()) {
        throw DesignError("a survey has points");
    }
    if (!(area > 0) || !(depth >= 0) || !(tolerance >= 0)) {
        throw DesignError("an area is more than nothing, a depth and tolerance no less");
    }
    double n = static_cast<double>(points.size());
    Floor f{};
    f.lowest = points.front().floor;
    f.highest = points.front().floor;
    for (const Point& p : points) {
        f.mean += p.floor / n;
        f.lowest = std::min(f.lowest, p.floor);
        f.highest = std::max(f.highest, p.floor);
    }
    double share = area / n;
    double surface = f.mean + depth;
    for (const Point& p : points) {
        double d = p.floor - f.mean;
        f.spread += d * d / n;
        f.dry += p.floor >= surface ? 1 / n : 0;
        f.pockets += p.floor < f.mean - tolerance ? 1 / n : 0;
        if (d > tolerance) {
            f.cut += (d - tolerance) * share;
        } else if (d < -tolerance) {
            f.fill += (-d - tolerance) * share;
        }
    }
    f.spread = std::sqrt(f.spread);
    return f;
}

}  // namespace bl::survey
