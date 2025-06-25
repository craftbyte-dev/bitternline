#pragma once

#include <optional>

namespace bl::conveyor {

/// A troughed belt conveyor carrying salt on three rolls.
struct Belt {
    /// The belt's width, metres.
    double width;
    /// The belt's speed, m/s.
    double speed;
    /// Its length between the pulleys, metres, and the height it lifts the salt through.
    double length;
    double lift = 0;
    /// The wing rolls' angle and the salt's surcharge angle on the moving belt, degrees.
    double trough = 35;
    double surcharge = 20;
    /// The salt's bulk density, kg/m3.
    double density = 1250;
    /// The belt's friction factor, and the drive's efficiency, from 0 to 1.
    double friction = 0.02;
    double efficiency = 0.9;
};

/// What a belt carries and the power it takes.
struct Carry {
    /// The salt's cross section on the belt, m2.
    double area;
    /// The belt's slope, degrees.
    double incline;
    /// The salt it carries full, kg/s.
    double rate;
    /// The power its drive takes running full, watts.
    double power;
};

/// The steepest a belt carries salt without it rolling back, degrees.
inline constexpr double steepest = 18;

/// The salt's cross section and what a belt carries by DIN 22101's figures for three rolls, the
/// centre roll taking 38 per cent of the belt, and the power over its length and lift. Throws
/// DesignError for a belt narrower than 300 mm, a speed or length of no more than nothing, a
/// lift as long as the belt, or one steeper than salt will ride.
Carry of(const Belt& b);

/// The narrowest of the standard widths, 400 to 2000 mm, that carries `rate` kg/s with
/// everything else as `b` has it, or nothing when none does.
std::optional<double> width_for(double rate, Belt b);

}  // namespace bl::conveyor
