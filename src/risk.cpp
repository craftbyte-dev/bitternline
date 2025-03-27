#include "bitternline/risk.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <map>
#include <sstream>

#include "bitternline/csv.hpp"
#include "bitternline/error.hpp"
#include "bitternline/evaporation.hpp"
#include "bitternline/text.hpp"

namespace bl::risk {

std::vector<Year> parse(std::string_view text) {
    csv::Table t = csv::parse(text);
    std::size_t yc = t.column("year");
    std::size_t mc = t.column("month");
    std::size_t rc = t.column("rain mm");
    std::map<int, Year> years;
    std::map<int, std::array<bool, 12>> seen;
    for (std::size_t r = 0; r < t.size(); ++r) {
        int line = t.line(r);
        double y = t.number(r, yc);
        double m = t.number(r, mc);
        double rain = t.number(r, rc);
        if (y != std::floor(y) || y < 1800 || y > 2200) {
            throw InputError("a year is a whole number, not " + t.text(r, yc), line);
        }
        if (m != std::floor(m) || m < 1 || m > 12) {
            throw InputError("a month is 1 to 12, not " + t.text(r, mc), line);
        }
        if (!(rain >= 0 && rain < 3000)) {
            throw InputError("rain mm is from 0 to 3000, not " + t.text(r, rc), line);
        }
        int yi = static_cast<int>(y);
        auto mi = static_cast<std::size_t>(m - 1);
        if (seen[yi][mi]) {
            throw InputError("month " + t.text(r, mc) + " of " + t.text(r, yc) + " comes twice",
                             line);
        }
        seen[yi][mi] = true;
        years[yi].year = yi;
        years[yi].rain[mi] = rain / 1000;
    }
    std::vector<Year> out;
    for (const auto& [y, year] : years) {
        for (std::size_t m = 0; m < 12; ++m) {
            if (!seen[y][m]) {
                throw InputError("the record has no rain for month " + std::to_string(m + 1) +
                                 " of " + std::to_string(y));
            }
        }
        out.push_back(year);
    }
    if (out.empty()) {
        throw InputError("a record of rain has at least one year");
    }
    return out;
}

std::vector<Year> load(const std::string& path) {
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

double share_below(const std::vector<double>& sorted, double value) {
    if (sorted.empty()) {
        return 0;
    }
    auto at = std::lower_bound(sorted.begin(), sorted.end(), value);
    return static_cast<double>(at - sorted.begin()) / static_cast<double>(sorted.size());
}

double percentile(const std::vector<double>& sorted, double share) {
    if (sorted.empty()) {
        throw DesignError("no values to read a percentile from");
    }
    double at = share * static_cast<double>(sorted.size() - 1);
    auto lo = static_cast<std::size_t>(std::floor(at));
    std::size_t hi = std::min(lo + 1, sorted.size() - 1);
    double f = at - static_cast<double>(lo);
    return sorted[lo] * (1 - f) + sorted[hi] * f;
}

Spread spread(const climate::Climate& c, const std::vector<Year>& record, double aw) {
    if (record.empty()) {
        throw DesignError("a record of rain has at least one year");
    }
    double evaporation = 0;
    for (int m = 1; m <= 12; ++m) {
        evaporation += std::max(0.0, evaporation::penman(c, m, aw).total) * climate::days_in(m);
    }
    Spread s{};
    std::vector<double> nets;
    for (const Year& y : record) {
        double rain = 0;
        for (double r : y.rain) {
            rain += r;
        }
        s.years.push_back({y.year, rain, evaporation - rain});
        nets.push_back(evaporation - rain);
    }
    std::sort(nets.begin(), nets.end());
    s.tenth = percentile(nets, 0.1);
    s.median = percentile(nets, 0.5);
    s.ninth = percentile(nets, 0.9);
    return s;
}

}  // namespace bl::risk
