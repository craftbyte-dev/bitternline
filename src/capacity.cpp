#include "bitternline/capacity.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <map>

#include "bitternline/activity.hpp"
#include "bitternline/brine.hpp"
#include "bitternline/design.hpp"
#include "bitternline/error.hpp"
#include "bitternline/path.hpp"
#include "bitternline/text.hpp"

namespace bl::capacity {
namespace {

// days in a year, for a seepage given by the day
constexpr double year = 365.25;

}  // namespace

Capacity of(const works::Works& w, const climate::Climate& c, double celsius) {
    std::array<bool, 12> all{};
    all.fill(true);
    return of(w, c, all, celsius);
}

Capacity of(const works::Works& w, const climate::Climate& c, const std::array<bool, 12>& months,
            double celsius) {
    path::Options po{celsius, w.intake};
    double intake_be = brine::baume(brine::gravity20(w.intake));
    // an intake pond, one nothing feeds that starts near the sea's strength, takes whatever the
    // sea gives it, so it starts at the intake's strength
    std::map<const works::Pond*, double> starts;
    for (const works::Pond& p : w.ponds) {
        starts[&p] = p.in;
    }
    for (const works::Pond* p : w.train()) {
        bool fed = false;
        for (const works::Pond& q : w.ponds) {
            for (const std::string& f : q.feeds) {
                fed = fed || text::lower(f) == text::lower(p->name);
            }
        }
        bool intake = p->stage == works::Stage::intake || p->in <= intake_be + 1;
        if (!fed && intake) {
            starts[p] = std::min(p->in, intake_be);
        }
    }
    auto in_of = [&](const works::Pond* p) { return starts.at(p); };
    // every strength a pond starts or ends at, and the path's water and brine at each
    std::vector<double> bounds;
    for (const works::Pond& p : w.ponds) {
        bounds.push_back(std::max(in_of(&p), intake_be));
        bounds.push_back(std::max(p.out, intake_be));
        bounds.push_back(std::max((in_of(&p) + p.out) / 2, intake_be));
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
        const path::Stage& mid = at((in_of(&p) + p.out) / 2);
        l.activity = activity::water_activity(mid.brine);
        l.evaporation = design::net_evaporation(c, l.activity, 0.08, months);
        l.water = (at(p.out).evaporated - at(in_of(&p)).evaporated) / 1000;
        l.seawater = l.evaporation > 0 && l.water > 0 ? p.area * l.evaporation / l.water : 0;
        // brine seeping out halfway through the pond carries the ions of so much seawater
        double days = 0;
        for (int m = 1; m <= 12; ++m) {
            days += months[static_cast<std::size_t>(m - 1)] ? climate::days_in(m) : 0;
        }
        // a pond resting through the wet months is drained and loses nothing then
        l.lost = p.seepage * p.area * year * days / 365 / mid.volume;
        cap.ponds.push_back(l);
    }
    auto covers = [&](const PondLoad& l, double be) {
        return l.pond->stage != works::Stage::bittern && in_of(l.pond) - 1e-9 <= be &&
               be <= l.pond->out + 1e-9;
    };
    // the works passes no more seawater than the band of strengths with the least room; bittern
    // that its ponds cannot hold goes back to the sea, so they hold back no salt
    double top = 0;
    for (const works::Pond& p : w.ponds) {
        if (p.stage != works::Stage::bittern) {
            top = std::max(top, p.out);
        }
    }
    struct Band {
        double from;
        double to;
        double room;
        double lost;
    };
    std::vector<Band> bands;
    double from = intake_be;
    for (double b : bounds) {
        if (b <= from + 1e-9) {
            continue;
        }
        if (b > top + 1e-9) {
            break;
        }
        Band band{from, b, 0, 0};
        bool covered = false;
        for (const PondLoad& l : cap.ponds) {
            if (covers(l, (from + b) / 2)) {
                band.room += l.seawater;
                // spread over the part of the pond's range above the intake's strength
                band.lost +=
                    l.lost * (b - from) / (l.pond->out - std::max(in_of(l.pond), intake_be));
                covered = true;
            }
        }
        if (!covered) {
            throw DesignError("no pond takes brine from " + text::fixed(from, 1) + " to " +
                              text::fixed(b, 1) + " Be");
        }
        bands.push_back(band);
        from = b;
    }
    if (bands.empty()) {
        throw DesignError("the works takes brine no stronger than its intake");
    }
    // each band sees the intake less what seeped away before it, and must have room for that
    cap.seawater = std::numeric_limits<double>::infinity();
    double before = 0;
    for (const Band& band : bands) {
        if (band.room + before < cap.seawater) {
            cap.seawater = band.room + before;
            cap.narrow_from = band.from;
            cap.narrow_to = band.to;
        }
        before += band.lost;
    }
    cap.lost = before;
    auto flow_at = [&](double be) {
        double q = cap.seawater;
        for (const Band& band : bands) {
            if (band.to <= be + 1e-9) {
                q -= band.lost;
            } else if (band.from < be) {
                q -= band.lost * (be - band.from) / (band.to - band.from);
            }
        }
        return q;
    };
    // shared ponds work at the share of the band's room each one gives
    for (PondLoad& l : cap.ponds) {
        double mid = (in_of(l.pond) + l.pond->out) / 2;
        double room = 0;
        for (const PondLoad& o : cap.ponds) {
            if (in_of(o.pond) - 1e-9 <= mid && mid <= o.pond->out + 1e-9) {
                room += o.seawater;
            }
        }
        // a bittern pond may be asked for more than it can take; the rest goes to the sea
        l.used = room > 0 ? std::max(0.0, flow_at(std::min(mid, top))) / room : 0;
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
    // brine lost from a crystallizer has laid about half its salt before it goes
    double reaching = flow_at(c_in);
    double in_window = reaching - flow_at(c_out);
    cap.salt = cap.salt_per_m3 * std::max(0.0, reaching - in_window / 2);
    return cap;
}

}  // namespace bl::capacity
