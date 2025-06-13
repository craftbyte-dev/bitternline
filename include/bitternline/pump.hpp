#pragma once

namespace bl::pump {

/// A pipe and what flows through it.
struct Duty {
    /// Cubic metres a second.
    double flow;
    /// The height the brine is lifted from the water it is drawn from to where it is let out, m.
    double lift;
    /// The pipe's length and bore, metres, and the height of the roughness of its wall, metres.
    double length;
    double diameter;
    double roughness = 5e-5;
    /// The bends, valves and outlet as so many velocity heads.
    double minor = 5;
    /// The brine's salinity, g/kg, and temperature, C.
    double salinity = 35.16504;
    double celsius = 25;
    /// The pump and motor's efficiency together.
    double efficiency = 0.7;
};

/// What the pipe and pump come to.
struct Result {
    /// The mean velocity in the pipe, m/s, its Reynolds number and Darcy friction factor.
    double velocity;
    double reynolds;
    double friction;
    /// The head lost to the pipe's wall and to its fittings, and the whole head, metres.
    double wall_loss;
    double fitting_loss;
    double head;
    /// The power the brine takes and the power the motor draws, watts.
    double hydraulic;
    double drawn;
};

/// The Darcy friction factor at a Reynolds number for a relative roughness: 64/Re when the flow
/// is laminar, Swamee and Jain's fit to Colebrook's equation when it is turbulent.
double friction_factor(double reynolds, double relative_roughness);

/// Works a pump's duty out. Throws DesignError for a flow, length, bore or efficiency that is not
/// more than nothing, or a lift below nothing.
Result work(const Duty& d);

/// A pump's curve, its head falling away as its flow rises: H = shutoff - k Q squared, through
/// one rated point.
struct Curve {
    /// The head with the valve shut, metres, and a rated flow, m3/s, at a rated head, metres.
    double shutoff;
    double rated_flow;
    double rated_head;

    /// The head the pump gives at a flow, metres.
    double head(double flow) const;
};

/// Where a pump's curve meets the pipe's: the flow, m3/s, at which the head the pump gives is the
/// head the lift, the pipe and its fittings ask, and the duty there. The duty's flow is ignored.
/// Throws DesignError when the curve is not falling or the pump cannot lift the brine at all.
Result operating_point(const Duty& pipe, const Curve& curve, double& flow);

/// The energy, joules, to pump a volume, cubic metres, at a duty's head and efficiency.
double energy(const Duty& d, double volume);

}  // namespace bl::pump
