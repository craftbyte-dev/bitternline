#include "bitternline/levels.hpp"

#include <fstream>
#include <map>
#include <sstream>

#include "bitternline/activity.hpp"
#include "bitternline/brine.hpp"
#include "bitternline/csv.hpp"
#include "bitternline/error.hpp"
#include "bitternline/evaporation.hpp"
#include "bitternline/path.hpp"
#include "bitternline/text.hpp"

namespace bl::levels {

std::vector<Level> parse(std::string_view text) {
    csv::Table t = csv::parse(text);
    std::size_t when = t.column("date");
    std::size_t pond = t.column("pond");
    std::size_t level = t.column("level mm");
    std::vector<Level> out;
    for (std::size_t r = 0; r < t.size(); ++r) {
        Level l{};
        try {
            l.date = date::parse(t.text(r, when));
        } catch (const InputError& e) {
            throw InputError(e.detail(), t.line(r));
        }
        l.pond = t.text(r, pond);
        if (l.pond.empty()) {
            throw InputError("a level names its pond", t.line(r));
        }
        double mm = t.number(r, level);
        if (!(mm >= 0 && mm <= 3000)) {
            throw InputError("level mm is from 0 to 3000, not " + t.text(r, level), t.line(r));
        }
        l.depth = mm / 1000;
        out.push_back(l);
    }
    return out;
}

std::vector<Level> load(const std::string& path) {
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

std::vector<Pond> compare(const std::vector<Level>& log, const works::Works& w,
                          const climate::Climate& c) {
    std::map<std::string, std::vector<const Level*>> by;
    for (const Level& l : log) {
        by[text::lower(l.pond)].push_back(&l);
    }
    std::vector<Pond> out;
    for (const works::Pond* p : w.train()) {
        auto it = by.find(text::lower(p->name));
        if (it == by.end() || it->second.size() < 3) {
            continue;
        }
        const std::vector<const Level*>& ls = it->second;
        // least squares fall a day, and the month most readings fall in
        long origin = ls.front()->date.serial();
        double n = static_cast<double>(ls.size());
        double sx = 0;
        double sy = 0;
        double sxx = 0;
        double sxy = 0;
        std::array<int, 12> months{};
        for (const Level* l : ls) {
            double x = static_cast<double>(l->date.serial() - origin);
            sx += x;
            sy += l->depth;
            sxx += x * x;
            sxy += x * l->depth;
            months[static_cast<std::size_t>(l->date.month - 1)] += 1;
        }
        double d = n * sxx - sx * sx;
        if (d == 0) {
            continue;
        }
        int month = 1;
        for (int m = 2; m <= 12; ++m) {
            if (months[static_cast<std::size_t>(m - 1)] >
                months[static_cast<std::size_t>(month - 1)]) {
                month = m;
            }
        }
        double be = (p->in + p->out) / 2;
        double aw = activity::water_activity(
            path::brine_at(brine::from_baume(std::max(be, 3.6)), {25, w.intake}));
        double e = evaporation::penman(c, month, aw).total;
        double rain = c.months[static_cast<std::size_t>(month - 1)].rain / climate::days_in(month);
        Pond r{};
        r.pond = p;
        r.readings = static_cast<int>(ls.size());
        r.measured = -(n * sxy - sx * sy) / d;
        r.predicted = e - rain + p->seepage;
        r.ratio = r.predicted > 0 ? r.measured / r.predicted : 0;
        out.push_back(r);
    }
    return out;
}

}  // namespace bl::levels
