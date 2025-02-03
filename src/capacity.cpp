#include "bitternline/capacity.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

#include "bitternline/activity.hpp"
#include "bitternline/brine.hpp"
#include "bitternline/design.hpp"
#include "bitternline/error.hpp"
#include "bitternline/path.hpp"
#include "bitternline/text.hpp"

namespace bl::capacity {

Capacity of(const works::Works& w, const climate::Climate& c, double celsius) {
    path::Options po{celsius, w.intake};
    double intake_be = brine::baume(brine::gravity20(w.intake));
    // every strength a pond starts or ends at, and the path's water and brine at each
    std::vector<double> bounds;
    for (const works::Pond& p : w.ponds) {
        bounds.push_back(std::max(p.in, intake_be));
        bounds.push_back(std::max(p.out, intake_be));
        bounds.push_back(std::max((p.in + p.out) / 2, intake_be));
    }
    std::sort(bounds.begin(), bounds.end());
    bounds.erase(std::unique(bounds.begin(), bounds.end(),
                             [](double a, double b) { return std::abs(a - b) < 1e-9; }),
                 bounds.end());
    std::vector<path::Stage> walk = path::evaporate(bounds, po);
    auto at = [&](double be) -> const path::Stage& {
        be = std::max(be, intake_be);
        for (std::size_t i = 1; i < walk.size(); ++i) {
            if (std::abs(walk[i].baume - be) < 1e-6) {
                return walk[i];
            }
        }
        return walk.front();
    };
    Capacity cap{};
    for (const works::Pond& p : w.ponds) {
        PondLoad l{};
        l.pond = &p;
        l.activity = activity::water_activity(at((p.in + p.out) / 2).brine);
        l.evaporation = design::net_evaporation(c, l.activity);
        l.water = (at(p.out).evaporated - at(p.in).evaporated) / 1000;
        l.seawater = l.evaporation > 0 && l.water > 0 ? p.area * l.evaporation / l.water : 0;
        cap.ponds.push_back(l);
    }
    // the works passes no more seawater than the band of strengths with the least room; bittern
    // that its ponds cannot hold goes back to the sea, so they hold back no salt
    double top = 0;
    for (const works::Pond& p : w.ponds) {
        if (p.stage != works::Stage::bittern) {
            top = std::max(top, p.out);
        }
    }
    cap.seawater = std::numeric_limits<double>::infinity();
    double from = intake_be;
    for (double b : bounds) {
        if (b <= from + 1e-9) {
            continue;
        }
        if (b > top + 1e-9) {
            break;
        }
        double mid = (from + b) / 2;
        double room = 0;
        bool covered = false;
        for (const PondLoad& l : cap.ponds) {
            if (l.pond->stage != works::Stage::bittern && l.pond->in - 1e-9 <= mid &&
                mid <= l.pond->out + 1e-9) {
                room += l.seawater;
                covered = true;
            }
        }
        if (!covered) {
            throw DesignError("no pond takes brine from " + text::fixed(from, 1) + " to " +
                              text::fixed(b, 1) + " Be");
        }
        if (room < cap.seawater) {
            cap.seawater = room;
            cap.narrow_from = from;
            cap.narrow_to = b;
        }
        from = b;
    }
    if (!std::isfinite(cap.seawater)) {
        throw DesignError("the works takes brine no stronger than its intake");
    }
    for (PondLoad& l : cap.ponds) {
        l.used = l.seawater > 0 ? cap.seawater / l.seawater : 0;
    }
    // shared ponds work at the share of the band's room each one gives
    for (PondLoad& l : cap.ponds) {
        double mid = (l.pond->in + l.pond->out) / 2;
        double room = 0;
        for (const PondLoad& o : cap.ponds) {
            if (o.pond->in - 1e-9 <= mid && mid <= o.pond->out + 1e-9) {
                room += o.seawater;
            }
        }
        // a bittern pond may be asked for more than it can take; the rest goes to the sea
        l.used = room > 0 ? cap.seawater / room : 0;
    }
    double c_in = 0;
    double c_out = 0;
    for (const works::Pond& p : w.ponds) {
        if (p.stage == works::Stage::crystallizer) {
            c_in = c_in == 0 ? p.in : std::min(c_in, p.in);
            c_out = std::max(c_out, p.out);
        }
    }
    if (c_out > c_in) {
        path::Between b = path::between(c_in, c_out, po);
        cap.salt_per_m3 =
            b.laid[static_cast<std::size_t>(Mineral::halite)] * molar_mass(Mineral::halite) / 1000;
    }
    cap.salt = cap.salt_per_m3 * cap.seawater;
    return cap;
}

}  // namespace bl::capacity
