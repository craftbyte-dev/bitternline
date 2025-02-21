#include "bitternline/readings.hpp"

#include <algorithm>
#include <fstream>
#include <map>
#include <sstream>

#include "bitternline/brine.hpp"
#include "bitternline/csv.hpp"
#include "bitternline/error.hpp"
#include "bitternline/text.hpp"

namespace bl::readings {
namespace {

// least squares slope of strength against days
double slope(const std::vector<const Reading*>& rs) {
    if (rs.size() < 2) {
        return 0;
    }
    double n = static_cast<double>(rs.size());
    long origin = rs.front()->date.serial();
    double sx = 0;
    double sy = 0;
    double sxx = 0;
    double sxy = 0;
    for (const Reading* r : rs) {
        double x = static_cast<double>(r->date.serial() - origin);
        sx += x;
        sy += r->baume;
        sxx += x * x;
        sxy += x * r->baume;
    }
    double d = n * sxx - sx * sx;
    return d == 0 ? 0 : (n * sxy - sx * sy) / d;
}

}  // namespace

std::vector<Reading> parse(std::string_view text) {
    csv::Table t = csv::parse(text);
    std::size_t when = t.column("date");
    std::size_t pond = t.column("pond");
    std::size_t reading = t.column("reading");
    std::size_t temp = t.column("temperature c");
    std::vector<Reading> out;
    for (std::size_t r = 0; r < t.size(); ++r) {
        int line = t.line(r);
        Reading x{};
        x.line = line;
        try {
            x.date = date::parse(t.text(r, when));
            x.shown = brine::parse_reading(t.text(r, reading));
        } catch (const InputError& e) {
            throw InputError(e.detail(), line);
        }
        x.pond = t.text(r, pond);
        if (x.pond.empty()) {
            throw InputError("a reading names its pond", line);
        }
        x.celsius = t.number(r, temp);
        brine::Reading c{};
        try {
            c = brine::correct(x.shown, x.celsius);
        } catch (const DesignError& e) {
            throw InputError(e.what(), line);
        }
        x.salinity = c.salinity;
        x.baume = brine::baume(c.gravity);
        out.push_back(x);
    }
    std::stable_sort(out.begin(), out.end(),
                     [](const Reading& a, const Reading& b) { return a.date < b.date; });
    return out;
}

std::vector<Reading> load(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        throw InputError("cannot read " + path);
    }
    std::ostringstream text;
    text << in.rdbuf();
    try {
        return parse(text.str());
    } catch (const InputError& e) {
        throw e.from(path);
    }
}

std::vector<Pond> review(const std::vector<Reading>& log, const works::Works* w, int days,
                         double falling) {
    std::map<std::string, std::vector<const Reading*>> by;
    std::vector<std::string> names;
    for (const Reading& r : log) {
        std::string key = text::lower(r.pond);
        if (by.find(key) == by.end()) {
            names.push_back(r.pond);
        }
        by[key].push_back(&r);
    }
    if (w) {
        // the works' order first, then any pond it does not know, by name
        std::vector<std::string> ordered;
        for (const works::Pond* p : w->train()) {
            if (by.count(text::lower(p->name))) {
                ordered.push_back(p->name);
            }
        }
        std::sort(names.begin(), names.end());
        for (const std::string& n : names) {
            bool known = false;
            for (const std::string& o : ordered) {
                known = known || text::lower(o) == text::lower(n);
            }
            if (!known) {
                ordered.push_back(n);
            }
        }
        names = ordered;
    } else {
        std::sort(names.begin(), names.end());
    }
    std::vector<Pond> out;
    for (const std::string& name : names) {
        const std::vector<const Reading*>& rs = by[text::lower(name)];
        Pond p{name, static_cast<int>(rs.size()), *rs.back(), 0, {}, {}, {}};
        std::vector<const Reading*> recent;
        for (const Reading* r : rs) {
            if (date::between(r->date, p.last.date) < days) {
                recent.push_back(r);
            }
        }
        p.rate = slope(recent);
        if (w) {
            const works::Pond* known = nullptr;
            for (const works::Pond& q : w->ponds) {
                if (text::lower(q.name) == text::lower(name)) {
                    known = &q;
                }
            }
            if (!known) {
                p.findings.push_back("the works has no pond " + name);
            } else {
                p.in = known->in;
                p.out = known->out;
                double be = p.last.baume;
                if (be < known->in - 1) {
                    p.findings.push_back("reads " + text::fixed(be, 1) + " Be, under the " +
                                         text::fixed(known->in, 1) + " it takes brine in at");
                }
                if (be > known->out + 1) {
                    p.findings.push_back("reads " + text::fixed(be, 1) + " Be, over the " +
                                         text::fixed(known->out, 1) +
                                         (known->stage == works::Stage::crystallizer
                                              ? ": let its bittern out"
                                              : ": pass its brine on"));
                }
            }
        }
        if (recent.size() >= 3 && p.rate < -falling) {
            p.findings.push_back("weakening by " + text::fixed(-p.rate, 2) +
                                 " Be a day: look for a leaking gate or seawater getting in");
        }
        out.push_back(p);
    }
    return out;
}

}  // namespace bl::readings
