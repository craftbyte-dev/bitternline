#include "bitternline/report.hpp"

#include <algorithm>
#include <cmath>
#include <string>

#include "bitternline/byproducts.hpp"
#include "bitternline/capacity.hpp"
#include "bitternline/check.hpp"
#include "bitternline/cost.hpp"
#include "bitternline/earthworks.hpp"
#include "bitternline/error.hpp"
#include "bitternline/expand.hpp"
#include "bitternline/harvest.hpp"
#include "bitternline/lifts.hpp"
#include "bitternline/purity.hpp"
#include "bitternline/sensitivity.hpp"
#include "bitternline/simulate.hpp"
#include "bitternline/text.hpp"
#include "bitternline/tide.hpp"
#include "bitternline/winter.hpp"

namespace bl::report {
namespace {

std::string row(const std::vector<std::string>& cells) {
    std::string out = "|";
    for (const std::string& c : cells) {
        out += " " + c + " |";
    }
    return out + "\n";
}

std::string rule(std::size_t n) {
    std::string out = "|";
    for (std::size_t i = 0; i < n; ++i) {
        out += "---|";
    }
    return out + "\n";
}

std::string f(double v, int places) {
    return text::fixed(v, places);
}

}  // namespace

std::string markdown(const works::Works& w, const climate::Climate& c) {
    std::string name = w.name.empty() ? "the works" : w.name;
    std::string out = "# " + name + "\n\n";
    out += "On the weather of " + (c.site.empty() ? std::string("its climate") : c.site) +
           ", latitude " + f(c.latitude, 1) + ", with " + f(1000 * c.annual_rain(), 0) +
           " mm of rain a year.\n\n";

    out += "## Ponds\n\n";
    out += row({"pond", "stage", "area ha", "depth m", "in Be", "out Be", "feeds"}) + rule(7);
    for (const works::Pond* p : w.train()) {
        std::string feeds;
        for (const std::string& n : p->feeds) {
            feeds += (feeds.empty() ? "" : ", ") + n;
        }
        out += row({p->name, std::string(works::stage_name(p->stage)), f(p->area / 1e4, 1),
                    f(p->depth, 2), f(p->in, 1), f(p->out, 1), feeds});
    }

    out += "\n## Review\n\n";
    std::vector<check::Finding> found = check::review(w);
    if (found.empty()) {
        out += "Nothing to look at.\n";
    }
    for (const check::Finding& x : found) {
        out += "- " + (x.pond.empty() ? std::string("The works") : "Pond " + x.pond) + " " +
               x.message + ".\n";
    }

    out += "\n## What it can make\n\n";
    capacity::Capacity cap = capacity::of(w, c);
    out += "- Seawater: " + f(cap.seawater / 1e6, 2) + " million m3 a year.\n";
    out += "- Salt: " + f(cap.salt / 1000, 0) + " t a year, " + f(cap.salt_per_m3, 2) +
           " kg a cubic metre of seawater.\n";
    out +=
        "- Held back between " + f(cap.narrow_from, 1) + " and " + f(cap.narrow_to, 1) + " Be.\n";
    if (cap.lost > 0) {
        out += "- Seepage takes the salts of " + f(cap.lost / 1e6, 2) +
               " million m3 of seawater a year.\n";
    }
    if (w.production > 0) {
        out += "- Asked for " + f(w.production / 1000, 0) + " t, of which it makes " +
               f(100 * cap.salt / w.production, 0) + " per cent.\n";
    }

    double crystallizers = w.area(works::Stage::crystallizer);
    if (crystallizers > 0 && cap.salt > 0) {
        out += "\n## A season's harvest\n\n";
        harvest::Harvest h = harvest::season(cap.salt, crystallizers);
        out += "- A crust of " + f(100 * h.crust, 1) + " cm on " + f(crystallizers / 1e4, 1) +
               " ha of crystallizers.\n";
        out += "- " + f(h.dry / 1000, 0) + " t stacked dry after " + f(h.lost / 1000, 0) +
               " t left behind and " + f(h.washed_away / 1000, 0) + " t washed away.\n";
        double from = 99;
        double to = 0;
        for (const works::Pond& p : w.ponds) {
            if (p.stage == works::Stage::crystallizer) {
                from = std::min(from, p.in);
                to = std::max(to, p.out);
            }
        }
        purity::Salt s = purity::of_crust(std::max(from, 25.5), to);
        out += "- Unwashed, the salt is " + f(100 * s.sodium_chloride, 2) +
               " per cent sodium chloride, with " + f(100 * s.magnesium, 3) +
               " per cent magnesium.\n";
    }

    out += "\n## Building it\n\n";
    double earth = 0;
    double km = 0;
    double highest = 0;
    for (const earthworks::Dike& d : earthworks::dikes(w, 15)) {
        earth += d.earth;
        km += d.length / 1000;
        highest = std::max(highest, d.height);
    }
    out += "- " + f(km, 1) + " km of dikes, " + f(earth, 0) + " m3 of earth, the highest " +
           f(highest, 2) + " m, against a wind of 15 m/s.\n";
    int pumped = 0;
    int gravity = 0;
    for (const lifts::Transfer& t : lifts::transfers(w, c)) {
        (t.head > 0 ? pumped : gravity) += 1;
    }
    if (pumped + gravity > 0) {
        out += "- " + std::to_string(gravity) + " transfers run down by gravity and " +
               std::to_string(pumped) + " are pumped.\n";
    }
    if (crystallizers > 0 && cap.salt > 0) {
        std::vector<double> crops;
        for (const works::Pond& p : w.ponds) {
            if (p.stage == works::Stage::crystallizer) {
                crops.push_back(cap.salt * p.area / crystallizers);
            }
        }
        auto turns = harvest::rotation(crops, 1.2e6);
        out += "- A harvester lifting 1200 t a day takes " + f(turns.back().to, 0) +
               " days to lift the crop.\n";
    }

    if (w.gate) {
        tide::Intake in = tide::intake(tide::of(w.sea.value_or(0), w.gate->tide), w.gate->sill,
                                       check::intake_level(w), w.gate->area);
        double need = cap.seawater / 365;
        out += "- The tidal gate, " + f(w.gate->area, 2) + " m2 over a sill at " +
               f(w.gate->sill, 2) + " m, is open " + f(in.hours_mean, 1) +
               " hours a day and lets in " + f(in.volume_mean, 0) + " m3, " +
               f(in.volume_least, 0) + " at neaps, against the " + f(need, 0) +
               " m3 a day the works takes.\n";
    }

    out += "\n## Growing it\n\n";
    if (cap.salt > 0) {
        try {
            expand::Plan grow = expand::to(w, c, 1.5 * cap.salt);
            double added = 0;
            std::string ponds;
            for (const works::Pond* p : grow.grown.train()) {
                auto it = grow.added.find(p->name);
                if (it != grow.added.end()) {
                    added += it->second;
                    ponds += (ponds.empty() ? "" : ", ") + p->name + " by " +
                             f(it->second / 1e4, 1) + " ha";
                }
            }
            out += "To make half again as much salt, " + f(grow.salt / 1000, 0) +
                   " t a year, enlarge " + ponds + ", " + f(added / 1e4, 1) + " ha in all.\n";
            std::vector<expand::Lining> lined = expand::linings(w, c);
            if (!lined.empty() && lined.front().salt > cap.salt) {
                out += "\nLining " + lined.front().pond + " alone, to 0.2 mm a day, makes " +
                       f(lined.front().salt / 1000, 0) + " t a year, " +
                       f(100 * (lined.front().salt / cap.salt - 1), 0) + " per cent more.\n";
            }
        } catch (const DesignError&) {
            out += "Enlarging its ponds alone does not make half again as much salt.\n";
        }
    } else {
        out += "It makes no salt to grow.\n";
    }

    out += "\n## Over the wet months\n\n";
    try {
        winter::Store store = winter::over(c, 28, 1.5);
        int from = store.months.front().month;
        int to = store.months.back().month;
        out += "Brine of 28 Be stored 1.5 m deep from " + std::string(climate::month_name(from)) +
               " to " + std::string(climate::month_name(to)) + " is drawn at " +
               f(store.baume_to, 1) + " Be";
        try {
            out += "; to draw it at 25 Be, store it " +
                   f(winter::depth_for(c, 28, 25, from, to), 2) + " m deep.\n";
        } catch (const DesignError&) {
            out += ", and no store ten metres deep keeps it at 25 Be.\n";
        }
    } catch (const DesignError&) {
        out += "There are no wet months to store brine through, or no dry ones to store it for.\n";
    }

    out += "\n## Running it\n\n";
    std::vector<cost::Item> items = cost::year(w, c);
    cost::Use use = cost::use(w, c);
    double total = 0;
    out += row({"cost", "a year", "a tonne"}) + rule(3);
    for (const cost::Item& i : items) {
        total += i.cost;
        out += row({i.what, f(i.cost, 0), f(use.salt > 0 ? i.cost / use.salt : 0, 2)});
    }
    out += row({"all of it", f(total, 0), f(use.salt > 0 ? total / use.salt : 0, 2)});
    cost::Emissions e;
    double carbon =
        (use.intake_kwh + use.lift_kwh) * e.grid + use.harvest_hours * e.litres_an_hour * e.diesel;
    out += "\nIt puts " + f(carbon / 1000, 1) + " t of carbon dioxide into the air a year, " +
           f(use.salt > 0 ? carbon / use.salt : 0, 2) + " kg a tonne of salt.\n";

    out += "\n## Besides the salt\n\n";
    for (const byproducts::Product& p : byproducts::of(w, c)) {
        out += "- " + p.name + ": " + f(p.tonnes, p.tonnes < 10 ? 2 : 0) + " t a year\n";
    }

    out += "\n## What moves the crop most\n\n";
    std::vector<sensitivity::Case> cases = sensitivity::cases(w, c);
    // ties keep the order the changes are tried in, so the report reads the same each time
    std::stable_sort(cases.begin() + 1, cases.end(), [](const auto& a, const auto& b) {
        return std::abs(a.against) > std::abs(b.against);
    });
    for (std::size_t i = 1; i < std::min<std::size_t>(cases.size(), 4); ++i) {
        out += "- " + cases[i].change + ": " + (cases[i].against > 0 ? "+" : "") +
               f(100 * cases[i].against, 0) + " per cent\n";
    }

    out += "\n## A year day by day\n\n";
    simulate::Result r = simulate::run(w, c);
    out += row({"month", "intake m3", "salt t", "bittern m3"}) + rule(4);
    for (const simulate::Month& m : r.months) {
        out += row({std::string(climate::month_name(m.month)), f(m.intake, 0), f(m.salt / 1000, 0),
                    f(m.bittern, 0)});
    }
    simulate::Month y = r.year();
    out += row({"year", f(y.intake, 0), f(y.salt / 1000, 0), f(y.bittern, 0)});
    if (y.stray_salt > 0.05 * y.salt && y.salt > 0) {
        out +=
            "\n" + f(y.stray_salt / 1000, 0) + " t of salt came down before the crystallizers.\n";
    }
    return out;
}

}  // namespace bl::report
