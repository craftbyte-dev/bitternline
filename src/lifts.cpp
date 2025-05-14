#include "bitternline/lifts.hpp"

#include <algorithm>

#include "bitternline/brine.hpp"
#include "bitternline/capacity.hpp"
#include "bitternline/error.hpp"
#include "bitternline/path.hpp"
#include "bitternline/units.hpp"

namespace bl::lifts {

std::vector<Transfer> transfers(const works::Works& w, const climate::Climate& c,
                                double efficiency) {
    if (!(efficiency > 0 && efficiency <= 1)) {
        throw DesignError("a pump's efficiency is more than nothing and at most one");
    }
    capacity::Capacity cap = capacity::of(w, c);
    std::vector<Transfer> out;
    if (w.sea) {
        // seawater into the ponds nothing feeds, the works' intake shared by the room of each
        auto root = [&](const works::Pond* p) {
            for (const works::Pond& q : w.ponds) {
                for (const std::string& f : q.feeds) {
                    if (f == p->name) {
                        return false;
                    }
                }
            }
            return p->stage != works::Stage::bittern;
        };
        double room = 0;
        for (const capacity::PondLoad& l : cap.ponds) {
            room += root(l.pond) ? l.seawater : 0;
        }
        for (const capacity::PondLoad& l : cap.ponds) {
            const works::Pond* p = l.pond;
            if (!root(p) || !p->floor || room <= 0) {
                continue;
            }
            Transfer t{};
            t.from = nullptr;
            t.to = p;
            t.head = *p->floor + p->depth - *w.sea;
            t.volume = cap.seawater * l.seawater / room;
            double rho = brine::density(w.intake, 25);
            t.energy = t.head > 0 ? rho * units::gravity * t.head * t.volume / efficiency : 0;
            out.push_back(t);
        }
    }
    for (const works::Pond* p : w.train()) {
        if (!p->floor) {
            continue;
        }
        for (const std::string& name : p->feeds) {
            const works::Pond& q = w.pond(name);
            if (!q.floor) {
                continue;
            }
            Transfer t{};
            t.from = p;
            t.to = &q;
            t.head = (*q.floor + q.depth) - (*p->floor + p->depth);
            // the seawater the giving pond serves is its share of its band's flow; its brine goes
            // at the strength it lets it go, shared among the ponds it feeds
            double served = 0;
            for (const capacity::PondLoad& l : cap.ponds) {
                if (l.pond == p) {
                    served = l.used * l.seawater;
                }
            }
            double intake = brine::baume(brine::gravity20(w.intake));
            double v = path::evaporate({std::max(p->out, intake)}, {25, w.intake}).back().volume;
            t.volume = served * v / static_cast<double>(p->feeds.size());
            double rho = brine::density(brine::from_baume(p->out), 25);
            t.energy = t.head > 0 ? rho * units::gravity * t.head * t.volume / efficiency : 0;
            out.push_back(t);
        }
    }
    return out;
}

}  // namespace bl::lifts
