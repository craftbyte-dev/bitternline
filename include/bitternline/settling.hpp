#pragma once

namespace bl::settling {

/// How fast a grain of a size, metres across, and a density, kg/m3, sinks through still brine of
/// a salinity at a temperature, m/s, by Stokes's law.
double speed(double size, double density, double salinity = 35.16504, double celsius = 20);

/// The share of grains sinking at a speed that a basin of an area holds back from a flow, m3/s,
/// by Hazen's overflow rate: all of those sinking faster than the flow over the area, and of the
/// slower ones the share their speed is of that rate.
double held(double speed, double area, double flow);

}  // namespace bl::settling
