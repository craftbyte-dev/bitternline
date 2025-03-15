#include "bitternline/report.hpp"

#include <string>

#include "bitternline/capacity.hpp"
#include "bitternline/check.hpp"
#include "bitternline/harvest.hpp"
#include "bitternline/purity.hpp"
#include "bitternline/simulate.hpp"
#include "bitternline/text.hpp"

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
