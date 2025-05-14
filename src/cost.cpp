#include "bitternline/cost.hpp"

#include "bitternline/brine.hpp"
#include "bitternline/capacity.hpp"
#include "bitternline/earthworks.hpp"
#include "bitternline/error.hpp"
#include "bitternline/harvest.hpp"
#include "bitternline/lifts.hpp"
#include "bitternline/units.hpp"

namespace bl::cost {

std::vector<Item> year(const works::Works& w, const climate::Climate& c, const Prices& p) {
    if (!(p.energy >= 0 && p.intake_lift >= 0 && p.harvest_hour >= 0 && p.wash >= 0 &&
          p.dike_km >= 0)) {
        throw DesignError("prices and lifts are no less than nothing");
    }
    if (!(p.efficiency > 0 && p.efficiency <= 1) || !(p.harvest_rate > 0)) {
        throw DesignError("a pump's efficiency and a harvester's rate are more than nothing");
    }
    capacity::Capacity cap = capacity::of(w, c);
    constexpr double kwh = 3.6e6;
    std::vector<Item> out;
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
    out.push_back({"pumping the seawater in", intake_j / kwh * p.energy});
    out.push_back({"lifting brine between ponds", lifted_j / kwh * p.energy});
    double area = w.area(works::Stage::crystallizer);
    double dry = area > 0 && cap.salt > 0 ? harvest::season(cap.salt, area).dry : 0;
    out.push_back({"harvesting", dry / 1000 / p.harvest_rate * p.harvest_hour});
    out.push_back({"washing", dry / 1000 * p.wash});
    double km = 0;
    for (const earthworks::Dike& d : earthworks::dikes(w, p.wind)) {
        km += d.length / 1000;
    }
    out.push_back({"keeping up the dikes", km * p.dike_km});
    return out;
}

}  // namespace bl::cost
