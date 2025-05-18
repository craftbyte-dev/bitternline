#include "bitternline/cost.hpp"

#include "bitternline/brine.hpp"
#include "bitternline/capacity.hpp"
#include "bitternline/earthworks.hpp"
#include "bitternline/error.hpp"
#include "bitternline/harvest.hpp"
#include "bitternline/lifts.hpp"
#include "bitternline/units.hpp"

namespace bl::cost {

namespace {

void check(const Prices& p) {
    if (!(p.energy >= 0 && p.intake_lift >= 0 && p.harvest_hour >= 0 && p.wash >= 0 &&
          p.dike_km >= 0)) {
        throw DesignError("prices and lifts are no less than nothing");
    }
    if (!(p.efficiency > 0 && p.efficiency <= 1) || !(p.harvest_rate > 0)) {
        throw DesignError("a pump's efficiency and a harvester's rate are more than nothing");
    }
}

}  // namespace

Use use(const works::Works& w, const climate::Climate& c, const Prices& p) {
    check(p);
    capacity::Capacity cap = capacity::of(w, c);
    constexpr double kwh = 3.6e6;
    // with the sea's level known the intake's lift is the works' own; otherwise it is the price's
    std::vector<lifts::Transfer> lifts = lifts::transfers(w, c, p.efficiency);
    double intake_j = 0;
    double lifted_j = 0;
    bool from_sea = false;
    for (const lifts::Transfer& t : lifts) {
        (t.from ? lifted_j : intake_j) += t.energy;
        from_sea = from_sea || !t.from;
    }
    if (!from_sea) {
        intake_j = brine::density(w.intake, 25) * units::gravity * p.intake_lift * cap.seawater /
                   p.efficiency;
    }
    Use u{};
    u.intake_kwh = intake_j / kwh;
    u.lift_kwh = lifted_j / kwh;
    double area = w.area(works::Stage::crystallizer);
    u.salt = area > 0 && cap.salt > 0 ? harvest::season(cap.salt, area).dry / 1000 : 0;
    u.harvest_hours = u.salt / p.harvest_rate;
    for (const earthworks::Dike& d : earthworks::dikes(w, p.wind)) {
        u.dike_km += d.length / 1000;
    }
    return u;
}

std::vector<Item> year(const works::Works& w, const climate::Climate& c, const Prices& p) {
    Use u = use(w, c, p);
    return {
        {"pumping the seawater in", u.intake_kwh * p.energy},
        {"lifting brine between ponds", u.lift_kwh * p.energy},
        {"harvesting", u.harvest_hours * p.harvest_hour},
        {"washing", u.salt * p.wash},
        {"keeping up the dikes", u.dike_km * p.dike_km},
    };
}

}  // namespace bl::cost
