#include "bitternline/tide.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

#include "bitternline/error.hpp"
#include "bitternline/sluice.hpp"

namespace bl::tide {

double Tide::at(double hours) const {
    double h = mean;
    for (const Constituent& c : parts) {
        h += c.amplitude *
             std::cos(2 * std::numbers::pi * hours / c.period - c.phase * std::numbers::pi / 180);
    }
    return h;
}

double Tide::reach() const {
    double r = 0;
    for (const Constituent& c : parts) {
        r += c.amplitude;
    }
    return r;
}

Tide of(double mean, double m2, double s2, double k1, double o1) {
    if (!(m2 >= 0 && s2 >= 0 && k1 >= 0 && o1 >= 0 && m2 + s2 + k1 + o1 < 100)) {
        throw DesignError("a tide's amplitudes are from nothing to 100 m");
    }
    if (!std::isfinite(mean)) {
        throw DesignError("a tide's mean level is a number");
    }
    Tide t{mean, {}};
    const Constituent all[] = {
        {"M2", 12.4206012, m2}, {"S2", 12.0, s2}, {"K1", 23.9344697, k1}, {"O1", 25.8193417, o1}};
    for (const Constituent& c : all) {
        if (c.amplitude > 0) {
            t.parts.push_back(c);
        }
    }
    return t;
}

Tide of(double mean, const std::vector<double>& amplitudes) {
    if (amplitudes.empty() || amplitudes.size() > 4) {
        throw DesignError("a tide is given by one to four amplitudes, M2 first");
    }
    std::vector<double> a(amplitudes);
    a.resize(4, 0.0);
    return of(mean, a[0], a[1], a[2], a[3]);
}

Intake intake(const Tide& t, double sill, double pond, double gate_area, double days,
              double discharge) {
    if (!(gate_area > 0 && std::isfinite(gate_area))) {
        throw DesignError("a gate's opening is more than nothing");
    }
    if (!(days >= 1 && days <= 3660)) {
        throw DesignError("a tide is run for a day to ten years");
    }
    if (!std::isfinite(sill) || !std::isfinite(pond)) {
        throw DesignError("a sill and a pond stand at levels that are numbers");
    }
    const double step = 60;  // seconds
    int whole = static_cast<int>(std::floor(days));
    int per_day = static_cast<int>(86400 / step);
    double floor_level = std::max(sill, pond);
    Intake r{0, 1e300, 0, 0, 1e300, 0, -1e300, 1e300, whole};
    for (int d = 0; d < whole; ++d) {
        double open = 0;
        double volume = 0;
        for (int i = 0; i < per_day; ++i) {
            double hours = (d * 86400 + (i + 0.5) * step) / 3600;
            double sea = t.at(hours);
            r.highest = std::max(r.highest, sea);
            r.lowest = std::min(r.lowest, sea);
            if (sea > floor_level) {
                open += step / 3600;
                volume += sluice::gate(gate_area, sea - floor_level, discharge) * step;
            }
        }
        r.hours_mean += open / whole;
        r.volume_mean += volume / whole;
        r.hours_least = std::min(r.hours_least, open);
        r.hours_most = std::max(r.hours_most, open);
        r.volume_least = std::min(r.volume_least, volume);
        r.volume_most = std::max(r.volume_most, volume);
    }
    return r;
}

std::vector<Window> windows(const Tide& t, double sill, double pond, double gate_area, int day,
                            double discharge) {
    if (!(gate_area > 0 && std::isfinite(gate_area))) {
        throw DesignError("a gate's opening is more than nothing");
    }
    if (day < 0 || day > 3660) {
        throw DesignError("a day is counted from 0 to ten years on");
    }
    const double step = 60;
    double floor_level = std::max(sill, pond);
    std::vector<Window> out;
    bool open = false;
    for (int i = 0; i < 1440; ++i) {
        double hours = (day * 86400 + (i + 0.5) * step) / 3600;
        double sea = t.at(hours);
        if (sea > floor_level) {
            if (!open) {
                out.push_back({day * 24 + i * step / 3600, 0, 0});
                open = true;
            }
            out.back().volume += sluice::gate(gate_area, sea - floor_level, discharge) * step;
            out.back().closes = day * 24 + (i + 1) * step / 3600;
        } else {
            open = false;
        }
    }
    return out;
}

double gate_for(const Tide& t, double sill, double pond, double volume, double days,
                double discharge) {
    if (!(volume > 0)) {
        throw DesignError("a gate is sized to let in more than nothing");
    }
    // the flow through a gate goes as its area, so one square metre's day scales
    Intake one = intake(t, sill, pond, 1.0, days, discharge);
    if (one.volume_least <= 0) {
        throw DesignError(
            one.hours_most <= 0
                ? "the sea never stands above the sill and the pond"
                : "on the neap days the sea does not stand above the sill and the pond");
    }
    return volume / one.volume_least;
}

}  // namespace bl::tide
