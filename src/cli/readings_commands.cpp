#include <string>

#include "bitternline/brine.hpp"
#include "bitternline/cli.hpp"
#include "bitternline/levels.hpp"
#include "bitternline/readings.hpp"
#include "bitternline/text.hpp"
#include "commands.hpp"

namespace bl::cli {

int log_command(Args& args, Streams& io) {
    auto works_path = args.option("works");
    int days = args.whole("days", 2, 366).value_or(7);
    double falling = args.number("falling").value_or(0.3);
    bool as_json = args.flag("json");
    bool csv = args.flag("csv");
    std::vector<std::string> words = args.finish(1, 1);
    if (!(falling > 0)) {
        throw UsageError("--falling is degrees Baume a day, more than nothing");
    }
    std::vector<readings::Reading> log = readings::load(words[0]);
    std::optional<works::Works> w;
    if (works_path) {
        w = works::load(*works_path);
    }
    std::vector<readings::Pond> ponds = readings::review(log, w ? &*w : nullptr, days, falling);
    bool any = false;
    for (const readings::Pond& p : ponds) {
        any = any || !p.findings.empty();
    }
    if (as_json) {
        json::Value v = document("readings");
        v.put("readings", static_cast<int>(log.size()));
        json::Value list = json::Value::array();
        for (const readings::Pond& p : ponds) {
            json::Value found = json::Value::array();
            for (const std::string& f : p.findings) {
                found.add(f);
            }
            json::Value r = json::Value::object();
            r.put("pond", p.name)
                .put("readings", p.count)
                .put("last_date", p.last.date.str())
                .put("last_baume", p.last.baume)
                .put("rate_baume_per_day", p.rate)
                .put("findings", found);
            list.add(r);
        }
        v.put("ponds", list);
        io.out << v.str();
        return any ? findings : ok;
    }
    text::Table t(
        {"pond", "readings", "last", "read Be", "at C", "Be at 20 C", "rate Be/d", "works Be"});
    for (const readings::Pond& p : ponds) {
        t.row({p.name, std::to_string(p.count), p.last.date.str(),
               text::fixed(brine::baume(p.last.shown), 1), text::fixed(p.last.celsius, 1),
               text::fixed(p.last.baume, 1), text::fixed(p.rate, 2),
               p.in ? text::fixed(*p.in, 1) + "-" + text::fixed(*p.out, 1) : ""});
    }
    if (csv) {
        io.out << t.csv();
        return any ? findings : ok;
    }
    io.out << log.size() << " readings from " << log.front().date.str() << " to "
           << log.back().date.str() << "\n\n"
           << t.str();
    if (any) {
        io.out << "\n";
        for (const readings::Pond& p : ponds) {
            for (const std::string& f : p.findings) {
                io.out << p.name << ": " << f << "\n";
            }
        }
    }
    return any ? findings : ok;
}

int levels_command(Args& args, Streams& io) {
    auto works_path = args.option("works");
    auto climate_path = args.option("climate");
    bool as_json = args.flag("json");
    bool csv = args.flag("csv");
    std::vector<std::string> words = args.finish(1, 1);
    if (!works_path) {
        throw UsageError("give the --works file the ponds belong to");
    }
    works::Works w = works::load(*works_path);
    std::vector<levels::Level> log = levels::load(words[0]);
    std::vector<levels::Pond> ponds = levels::compare(log, w, works_climate(w, climate_path));
    if (as_json) {
        json::Value v = document("levels");
        json::Value list = json::Value::array();
        for (const levels::Pond& p : ponds) {
            json::Value r = json::Value::object();
            r.put("pond", p.pond->name)
                .put("readings", p.readings)
                .put("measured_mm_per_day", 1000 * p.measured)
                .put("predicted_mm_per_day", 1000 * p.predicted)
                .put("ratio", p.ratio);
            list.add(r);
        }
        v.put("ponds", list);
        io.out << v.str();
        return ok;
    }
    text::Table t({"pond", "readings", "measured mm/d", "predicted mm/d", "ratio"});
    for (const levels::Pond& p : ponds) {
        t.row({p.pond->name, std::to_string(p.readings), text::fixed(1000 * p.measured, 2),
               text::fixed(1000 * p.predicted, 2), text::fixed(p.ratio, 2)});
    }
    io.out << (csv ? t.csv() : t.str());
    return ok;
}

}  // namespace bl::cli
