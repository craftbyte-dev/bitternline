#include "bitternline/earthworks.hpp"

#include <cmath>

#include "bitternline/error.hpp"
#include "bitternline/freeboard.hpp"

namespace bl::earthworks {

std::vector<Dike> dikes(const works::Works& w, double wind, const Section& section) {
    if (!(section.crest > 0 && section.slope > 0 && section.settlement >= 0)) {
        throw DesignError("a dike has a crest and faces more than nothing");
    }
    std::vector<Dike> out;
    for (const works::Pond* p : w.train()) {
        double side = std::sqrt(p->area);
        freeboard::Exposure e{wind, side * std::sqrt(2.0), p->depth, section.slope, 0.8};
        Dike d{};
        d.pond = p;
        d.height = p->depth + freeboard::needed(e).total + section.settlement;
        d.length = 2 * side;
        // a trapezium: the crest on top and a face of slope to one at each side
        double area = section.crest * d.height + section.slope * d.height * d.height;
        d.earth = area * d.length;
        out.push_back(d);
    }
    return out;
}

}  // namespace bl::earthworks
