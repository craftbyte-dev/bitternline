#include <string>

#include "bitternline/brine.hpp"
#include "bitternline/cli.hpp"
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

}  // namespace bl::cli
