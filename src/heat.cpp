#include "bitternline/heat.hpp"

#include <cmath>

#include "bitternline/activity.hpp"
#include "bitternline/error.hpp"
#include "bitternline/evaporation.hpp"

namespace bl::heat {
namespace {

constexpr double stefan = 4.903e-9;   // MJ/K4 m2 a day
constexpr double latent_heat = 2.45;  // MJ/kg
constexpr double emissivity = 0.97;

}  // namespace

Balance equilibrium(const climate::Climate& c, int month, double aw, double albedo) {
    if (!(aw > 0 && aw <= 1)) {
        throw DesignError("a water activity is more than nothing and at most one");
    }
    const climate::Month& m = c.months.at(static_cast<std::size_t>(month - 1));
    evaporation::Day day = evaporation::penman(c, month, aw, albedo);
    double ta = m.temperature;
    double ea = m.humidity * activity::saturation_pressure(ta);
    // the sky's long wave radiation by Brunt's formula, cloud taken from the sunshine
    double ra = evaporation::extraterrestrial(c.latitude, evaporation::mid_month_day(month));
    double clear = ra > 0 ? std::min(1.0, day.solar / ((0.75 + 2e-5 * c.elevation) * ra)) : 1;
    double sky_emissivity = (0.52 + 0.065 * std::sqrt(10 * ea)) * (1 + 0.17 * (1 - clear));
    double sky = std::min(1.0, sky_emissivity) * stefan * std::pow(ta + 273.15, 4);
    double u2 = evaporation::wind_at_two_metres(m.wind, c.wind_height);
    double wind = 2.6 * (1 + 0.54 * u2);  // mm a day for each kPa
    double gamma = 0.000665 * evaporation::air_pressure(c.elevation);
    auto balance = [&](double tw) {
        Balance b{};
        b.celsius = tw;
        b.solar = (1 - albedo) * day.solar;
        b.sky = sky;
        b.emitted = emissivity * stefan * std::pow(tw + 273.15, 4);
        double evaporated = std::max(0.0, wind * (aw * activity::saturation_pressure(tw) - ea));
        b.latent = latent_heat * evaporated;
        // Bowen: the air carries off gamma for each kPa what evaporation does for each kPa
        b.sensible = latent_heat * wind * gamma * (tw - ta);
        return b;
    };
    auto surplus = [&](double tw) {
        Balance b = balance(tw);
        return b.solar + b.sky - b.emitted - b.latent - b.sensible;
    };
    double lo = ta - 15;
    double hi = ta + 30;
    if (surplus(lo) < 0 || surplus(hi) > 0) {
        throw DesignError("no temperature balances this pond's heat between " +
                          std::to_string(static_cast<int>(lo)) + " and " +
                          std::to_string(static_cast<int>(hi)) + " C");
    }
    for (int i = 0; i < 80; ++i) {
        double mid = (lo + hi) / 2;
        (surplus(mid) > 0 ? lo : hi) = mid;
    }
    return balance((lo + hi) / 2);
}

}  // namespace bl::heat
