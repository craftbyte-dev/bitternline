#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace bl::units {

/// What a quantity measures, and so which units it may be written in. Every quantity is held in
/// SI: metres for a length and for a depth of water, square metres, cubic metres, degrees Celsius,
/// kelvin for a difference, seconds, kilograms, cubic metres a second, metres a second, pascals
/// and watts.
enum class Kind {
    length,
    depth,
    area,
    volume,
    temperature,
    difference,
    time,
    mass,
    flow,
    speed,
    pressure,
    power
};

/// A quantity read into its held unit. A bare number is taken in the unit a saltworks quotes it
/// in: metres, millimetres of water, hectares, cubic metres, degrees Celsius, kelvin, hours,
/// tonnes, cubic metres an hour, metres a second, kilopascals and kilowatts. Throws InputError
/// naming the text when it is neither a number nor a number with a unit of the kind.
double parse(std::string_view text, Kind kind);

/// Whether a unit is one a kind may be written in, as "ha" for an area.
bool knows(std::string_view unit, Kind kind);

/// A value in a unit of a kind, taken to its held unit. Throws InputError for a unit the kind
/// is not written in.
double held(double value, std::string_view unit, Kind kind);

/// A quantity in its held unit, expressed in another unit of the same kind.
double express(double held, std::string_view unit, Kind kind);

/// Every kind, in order.
inline constexpr Kind kinds[] = {Kind::length,      Kind::depth,      Kind::area,     Kind::volume,
                                 Kind::temperature, Kind::difference, Kind::time,     Kind::mass,
                                 Kind::flow,        Kind::speed,      Kind::pressure, Kind::power};

/// The units a kind may be written in, as spelt, and the one a bare number is taken in.
std::vector<std::string> spellings(Kind kind);
std::string bare_unit(Kind kind);

/// The name of a kind, as "area".
const char* name(Kind kind);

/// The unit a kind is shown in: m, mm, ha, m3, C, K, h, t, m3/h, m/s, kPa, kW.
const char* unit_of(Kind kind);

/// The number alone, in the unit of its kind, to the places that unit is read to.
std::string figure(double held, Kind kind);

/// A quantity for people, its figure and unit, as "41.5 ha" or "12 mm".
std::string show(double held, Kind kind);

/// A time for people in the unit that reads best: seconds under two minutes, minutes under two
/// hours, hours under two days and days after, as "45 s", "18 min", "6.5 h" or "12.0 d".
std::string duration(double seconds);

/// Seconds in a day.
inline constexpr double day = 86400;

/// Pi, kept here so every file reads it the same way.
inline constexpr double pi = 3.14159265358979323846;

/// The acceleration of gravity, m/s2.
inline constexpr double gravity = 9.80665;

}  // namespace bl::units
