#pragma once

#include <array>
#include <limits>
#include <string>
#include <string_view>

namespace bl::climate {

/// The mean weather of one month at a saltworks.
struct Month {
    /// The air's mean temperature, C.
    double temperature;
    /// Its mean relative humidity, from 0 to 1.
    double humidity;
    /// The mean wind speed, m/s, at the height the site's file gives.
    double wind;
    /// Hours of bright sunshine a day, or not a number when the file gives radiation instead.
    double sunshine;
    /// Solar radiation reaching the ground, MJ/m2 a day, or not a number when the file gives
    /// sunshine instead.
    double radiation;
    /// Rain over the month, metres.
    double rain;
    /// What a class A pan lost over the month, metres, or not a number when not measured.
    double pan;
    /// The salinity of the water the intake draws that month, g/kg, or not a number when the
    /// table does not give it and the works' own intake strength holds.
    double intake = std::numeric_limits<double>::quiet_NaN();
    /// The days in the month it rains on, or not a number when the table does not say and the
    /// rain is taken to fall a little every day.
    double rain_days = std::numeric_limits<double>::quiet_NaN();
};

/// A site's climate, month by month, January first.
struct Climate {
    std::string site;
    /// Degrees north of the equator, negative to the south.
    double latitude = 0;
    /// Metres above the sea.
    double elevation = 0;
    /// The height the wind was measured at, metres.
    double wind_height = 2;
    std::array<Month, 12> months{};

    /// The year's rain, metres.
    double annual_rain() const;
    /// The year's pan evaporation, metres, or not a number when any month lacks it.
    double annual_pan() const;
    /// The mean of the monthly temperatures, C.
    double mean_temperature() const;
};

/// Days in a month of a common year, the first month numbered 1.
int days_in(int month);

/// The month's three letter name, as "Jan".
std::string_view month_name(int month);

/// Reads a climate table. Lines like "# latitude: 38.7" before or among the rows give the site,
/// latitude, elevation and wind height. The columns are month (1 to 12, or Jan to Dec),
/// temperature c or f, humidity %, wind m/s, km/h, kn or mph, sunshine h or radiation mj/m2, rain
/// mm or in, optionally pan mm or in, intake ppt for an intake whose strength changes through
/// the year, and rain days. Every month comes once. Throws InputError naming the
/// line of anything amiss.
Climate parse(std::string_view text);

/// A change to a climate, month by month.
struct Shift {
    /// Kelvin added to every month's air.
    double warmer = 0;
    /// What each month's rain, wind and sunshine or radiation are multiplied by.
    double rain = 1;
    double wind = 1;
    double sun = 1;
    /// Points of relative humidity added, kept within 0 to 100.
    double humidity = 0;
};

/// The climate under a change; a pan reading is dropped, as nothing measured it.
Climate shifted(const Climate& c, const Shift& shift);

/// The climate written as a table parse reads back.
std::string str(const Climate& c);

/// Reads a climate file; an InputError names the file.
Climate load(const std::string& path);

}  // namespace bl::climate
