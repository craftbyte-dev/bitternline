#include "bitternline/pump.hpp"

#include <cmath>
#include <string>

#include "bitternline/brine.hpp"
#include "bitternline/error.hpp"
#include "bitternline/seepage.hpp"
#include "bitternline/units.hpp"

namespace bl::pump {

double friction_factor(double re, double rr) {
    if (!(re > 0)) {
        throw DesignError("a Reynolds number is more than nothing");
    }
    if (re < 2300) {
        return 64 / re;
    }
    double x = std::log10(rr / 3.7 + 5.74 / std::pow(re, 0.9));
    return 0.25 / (x * x);
}

Result work(const Duty& d) {
    if (!(d.flow > 0 && d.length > 0 && d.diameter > 0)) {
        throw DesignError("a pump's flow and its pipe's length and bore are more than nothing");
    }
    if (!(d.lift >= 0)) {
        throw DesignError("a pump lifts its brine, never lowers it");
    }
    if (!(d.efficiency > 0 && d.efficiency <= 1)) {
        throw DesignError("a pump's efficiency is more than nothing and at most one");
    }
    if (!(d.roughness >= 0 && d.minor >= 0)) {
        throw DesignError("a pipe's roughness and fittings are no less than nothing");
    }
    double rho = brine::density(d.salinity, d.celsius);
    double mu = seepage::water_viscosity(d.celsius) * seepage::relative_viscosity(d.salinity);
    double area = units::pi * d.diameter * d.diameter / 4;
    Result r{};
    r.velocity = d.flow / area;
    r.reynolds = rho * r.velocity * d.diameter / mu;
    r.friction = friction_factor(r.reynolds, d.roughness / d.diameter);
    double velocity_head = r.velocity * r.velocity / (2 * units::gravity);
    r.wall_loss = r.friction * d.length / d.diameter * velocity_head;
    r.fitting_loss = d.minor * velocity_head;
    r.head = d.lift + r.wall_loss + r.fitting_loss;
    r.hydraulic = rho * units::gravity * d.flow * r.head;
    r.drawn = r.hydraulic / d.efficiency;
    return r;
}

double Curve::head(double flow) const {
    double k = (shutoff - rated_head) / (rated_flow * rated_flow);
    return shutoff - k * flow * flow;
}

Result operating_point(const Duty& pipe, const Curve& curve, double& flow) {
    if (!(curve.shutoff > curve.rated_head && curve.rated_head > 0 && curve.rated_flow > 0)) {
        throw DesignError("a pump's curve falls from its shutoff head through its rated point");
    }
    if (!(curve.shutoff > pipe.lift)) {
        throw DesignError("the pump's shutoff head is no more than the lift, so it moves nothing");
    }
    // the curve falls and the pipe's rises with the flow, so halving finds where they meet
    double k = (curve.shutoff - curve.rated_head) / (curve.rated_flow * curve.rated_flow);
    double lo = 0;
    double hi = std::sqrt(curve.shutoff / k);
    auto asked = [&](double q) {
        Duty d = pipe;
        d.flow = q;
        return work(d).head;
    };
    for (int i = 0; i < 100; ++i) {
        double mid = (lo + hi) / 2;
        if (mid <= 0) {
            break;
        }
        (curve.head(mid) > asked(mid) ? lo : hi) = mid;
    }
    flow = (lo + hi) / 2;
    Duty d = pipe;
    d.flow = flow;
    return work(d);
}

double energy(const Duty& d, double volume) {
    Result r = work(d);
    return r.drawn * volume / d.flow;
}

}  // namespace bl::pump
