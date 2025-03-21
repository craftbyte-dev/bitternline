#include "bitternline/evaporation.hpp"

#include <algorithm>
#include <cmath>
#include <string>

#include "bitternline/activity.hpp"
#include "bitternline/error.hpp"
#include "bitternline/text.hpp"
#include "bitternline/units.hpp"

namespace bl::evaporation {
namespace {

constexpr double latent_heat = 2.45;       // MJ/kg
constexpr double solar_constant = 0.0820;  // MJ/m2 a minute
constexpr double stefan = 4.903e-9;        // MJ/K4 m2 a day

double radians(double degrees) {
    return degrees * units::pi / 180;
}

double declination(int day) {
    return 0.409 * std::sin(2 * units::pi * day / 365 - 1.39);
}

double sunset_angle(double latitude, int day) {
    double x = -std::tan(radians(latitude)) * std::tan(declination(day));
    return std::acos(std::clamp(x, -1.0, 1.0));
}

}  // namespace

int mid_month_day(int month) {
    int day = 15;
    for (int m = 1; m < month; ++m) {
        day += climate::days_in(m);
    }
    return day;
}

double extraterrestrial(double latitude, int day) {
    double phi = radians(latitude);
    double dr = 1 + 0.033 * std::cos(2 * units::pi * day / 365);
    double delta = declination(day);
    double ws = sunset_angle(latitude, day);
    return 24 * 60 / units::pi * solar_constant * dr *
           (ws * std::sin(phi) * std::sin(delta) + std::cos(phi) * std::cos(delta) * std::sin(ws));
}

double daylength(double latitude, int day) {
    return 24 / units::pi * sunset_angle(latitude, day);
}

double wind_at_two_metres(double wind, double height) {
    if (!(height > 0.5)) {
        throw DesignError("the wind is measured higher than half a metre");
    }
    return wind * 4.87 / std::log(67.8 * height - 5.42);
}

double air_pressure(double elevation) {
    return 101.3 * std::pow((293 - 0.0065 * elevation) / 293, 5.26);
}

Day penman(const climate::Climate& c, int month, double aw, double albedo) {
    if (!(aw > 0 && aw <= 1)) {
        throw DesignError("a water activity is more than nothing and at most one");
    }
    if (!(albedo >= 0 && albedo < 1)) {
        throw DesignError("an albedo is from 0 up to but not 1, not " + text::fixed(albedo, 2));
    }
    const climate::Month& m = c.months.at(static_cast<std::size_t>(month - 1));
    int day = mid_month_day(month);
    double ra = extraterrestrial(c.latitude, day);
    double rs = std::isnan(m.radiation)
                    ? (0.25 + 0.5 * std::min(1.0, m.sunshine / daylength(c.latitude, day))) * ra
                    : m.radiation;
    double rso = (0.75 + 2e-5 * c.elevation) * ra;
    double es = activity::saturation_pressure(m.temperature);
    double ea = m.humidity * es;
    double cloud = 1.35 * std::min(1.0, rso > 0 ? rs / rso : 1.0) - 0.35;
    double longwave =
        stefan * std::pow(m.temperature + 273.16, 4) * (0.34 - 0.14 * std::sqrt(ea)) * cloud;
    double rn = (1 - albedo) * rs - longwave;
    double slope = 4098 * es / std::pow(m.temperature + 237.3, 2);
    double gamma = 0.000665 * air_pressure(c.elevation);
    double u2 = wind_at_two_metres(m.wind, c.wind_height);
    // Penman's wind function, mm a day for each kPa the water's vapour pressure is above the air's
    double drying = 2.6 * (1 + 0.54 * u2) * (aw * es - ea);
    double weight = aw * slope + gamma;
    double radiative = aw * slope * (rn / latent_heat) / weight;
    double aerodynamic = gamma * drying / weight;
    return Day{rs, rn, radiative / 1000, aerodynamic / 1000, (radiative + aerodynamic) / 1000};
}

PanFit fit_pan(const climate::Climate& c, double albedo) {
    if (std::isnan(c.annual_pan())) {
        throw DesignError("the climate has no pan readings to fit to");
    }
    PanFit f{};
    double penman_year = 0;
    double pan_year = 0;
    for (int m = 1; m <= 12; ++m) {
        auto i = static_cast<std::size_t>(m - 1);
        f.penman[i] = std::max(0.0, penman(c, m, 1, albedo).total) * climate::days_in(m);
        f.pan[i] = c.months[i].pan;
        penman_year += f.penman[i];
        pan_year += f.pan[i];
    }
    if (!(pan_year > 0)) {
        throw DesignError("the pan readings add up to nothing");
    }
    f.coefficient = penman_year / pan_year;
    double sum = 0;
    for (std::size_t i = 0; i < 12; ++i) {
        double d = f.coefficient * f.pan[i] - f.penman[i];
        sum += d * d;
    }
    f.scatter = std::sqrt(sum / 12);
    return f;
}

}  // namespace bl::evaporation
