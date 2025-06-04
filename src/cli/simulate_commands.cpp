#include <string>

#include "bitternline/cli.hpp"
#include "bitternline/risk.hpp"
#include "bitternline/simulate.hpp"
#include "bitternline/svg.hpp"
#include "bitternline/text.hpp"
#include "commands.hpp"

namespace bl::cli {

int simulate_command(Args& args, Streams& io) {
    simulate::Options o;
    if (auto years = args.whole("years", 1, 50)) {
        o.years = *years;
    }
    o.warm = !args.flag("cold");
    o.heat = !args.flag("air");
    if (auto start = args.option("start")) {
        auto n = text::number(*start);
        int m = 0;
        for (int k = 1; k <= 12 && m == 0; ++k) {
            if (text::lower(std::string(climate::month_name(k))) == text::lower(*start) ||
                (n && *n == k)) {
                m = k;
            }
        }
        if (m == 0) {
            throw UsageError("--start is a month, 1 to 12 or Jan to Dec, not " + *start);
        }
        o.first_month = m;
    }
    bool by_pond = args.flag("ponds");
    if (auto record = args.option("record")) {
        o.record = risk::load(*record);
    }
    auto climate_path = args.option("climate");
    bool as_json = args.flag("json");
    bool csv = args.flag("csv");
    auto drawing = args.option("svg");
    std::vector<std::string> words = args.finish(1, 1);
    works::Works w = works::load(words[0]);
    climate::Climate c = works_climate(w, climate_path);
    simulate::Result r = simulate::run(w, c, o);
    simulate::Month y = r.year();
    if (drawing) {
        svg::Chart chart;
        chart.title = "each pond's strength at the month's end";
        chart.y_label = "Be";
        for (const simulate::Month& m : r.months) {
            chart.x_names.emplace_back(climate::month_name(m.month));
        }
        for (std::size_t i = 0; i < r.train.size(); ++i) {
            svg::Series s{r.train[i]->name, {}, {}, svg::colour(i), false, false};
            for (std::size_t k = 0; k < r.months.size(); ++k) {
                s.x.push_back(static_cast<double>(k + 1));
                s.y.push_back(r.months[k].baume[i]);
            }
            chart.series.push_back(s);
        }
        save(*drawing, chart.str());
    }

    std::vector<std::string> found;
    if (y.salt > 0 && y.stray_salt >= 0.05 * y.salt) {
        found.push_back(text::fixed(y.stray_salt / 1000, 0) +
                        " t of salt came down before the crystallizers, " +
                        text::fixed(100 * y.stray_salt / y.salt, 0) +
                        " per cent of the crop: the concentrators make more brine than the "
                        "crystallizers take");
    }
    for (const simulate::Month& m : r.months) {
        for (std::size_t i = 0; i < r.train.size(); ++i) {
            if (m.depth[i] < 0.01) {
                found.push_back("pond " + r.train[i]->name + " ran dry by the end of " +
                                std::string(climate::month_name(m.month)));
            }
        }
    }

    if (as_json) {
        json::Value v = document("simulation");
        v.put("works", w.name)
            .put("site", c.site)
            .put("years", o.years)
            .put("heat_balance", o.heat)
            .put("intake_m3", y.intake)
            .put("rain_m3", y.rain)
            .put("evaporated_m3", y.evaporated)
            .put("seeped_m3", y.seeped)
            .put("bittern_m3", y.bittern)
            .put("salt_t", y.salt / 1000)
            .put("stray_salt_t", y.stray_salt / 1000);
        json::Value months = json::Value::array();
        for (const simulate::Month& m : r.months) {
            json::Value row = json::Value::object();
            json::Value strengths = json::Value::object();
            json::Value warmth = json::Value::object();
            for (std::size_t i = 0; i < r.train.size(); ++i) {
                strengths.put(r.train[i]->name, m.baume[i]);
                warmth.put(r.train[i]->name, m.celsius[i]);
            }
            row.put("month", m.month)
                .put("intake_m3", m.intake)
                .put("salt_t", m.salt / 1000)
                .put("stray_salt_t", m.stray_salt / 1000)
                .put("baume", strengths)
                .put("brine_c", warmth);
            months.add(row);
        }
        v.put("months", months);
        json::Value seeped = json::Value::object();
        for (std::size_t i = 0; i < r.train.size(); ++i) {
            seeped.put(r.train[i]->name, r.seeped[i]);
        }
        v.put("seeped_m3", seeped);
        if (!o.record.empty()) {
            json::Value years = json::Value::array();
            for (const simulate::Month& m : r.years) {
                json::Value row = json::Value::object();
                row.put("year", m.month)
                    .put("rain_m3", m.rain)
                    .put("intake_m3", m.intake)
                    .put("salt_t", m.salt / 1000)
                    .put("bittern_m3", m.bittern);
                years.add(row);
            }
            v.put("years", years);
        }
        json::Value list = json::Value::array();
        for (const std::string& f : found) {
            list.add(f);
        }
        v.put("findings", list);
        io.out << v.str();
        return found.empty() ? ok : findings;
    }
    text::Table t({"month", "intake m3", "rain m3", "evaporated m3", "seeped m3", "bittern m3",
                   "salt t", "stray salt t"});
    auto row = [&](const std::string& name, const simulate::Month& m) {
        t.row({name, text::fixed(m.intake, 0), text::fixed(m.rain, 0), text::fixed(m.evaporated, 0),
               text::fixed(m.seeped, 0), text::fixed(m.bittern, 0), text::fixed(m.salt / 1000, 0),
               text::fixed(m.stray_salt / 1000, 0)});
    };
    for (const simulate::Month& m : r.months) {
        row(std::string(climate::month_name(m.month)), m);
    }
    row("year", y);
    if (csv) {
        io.out << t.csv();
        return found.empty() ? ok : findings;
    }
    std::vector<std::string> heading{"month"};
    for (const works::Pond* p : r.train) {
        heading.push_back(p->name);
    }
    text::Table s(heading);
    for (const simulate::Month& m : r.months) {
        std::vector<std::string> cells{std::string(climate::month_name(m.month))};
        for (double b : m.baume) {
            cells.push_back(text::fixed(b, 1));
        }
        s.row(cells);
    }
    io.out << (w.name.empty() ? words[0] : w.name) << " on the weather of "
           << (c.site.empty() ? "its climate" : c.site) << ", year " << o.years << " of " << o.years
           << "\n\n"
           << t.str() << "\nstrength at each month's end, Be\n\n"
           << s.str();
    if (by_pond) {
        text::Table pt({"pond", "Be", "depth m", "seeped m3", "brine C"});
        for (std::size_t i = 0; i < r.train.size(); ++i) {
            pt.row({r.train[i]->name, text::fixed(y.baume[i], 1), text::fixed(y.depth[i], 2),
                    text::fixed(r.seeped[i], 0), text::fixed(y.celsius[i], 1)});
        }
        io.out << "\neach pond at the year's end\n\n" << pt.str();
    }
    if (!o.record.empty()) {
        text::Table yt({"year", "rain m3", "intake m3", "salt t", "bittern m3"});
        for (const simulate::Month& m : r.years) {
            yt.row({std::to_string(m.month), text::fixed(m.rain, 0), text::fixed(m.intake, 0),
                    text::fixed(m.salt / 1000, 0), text::fixed(m.bittern, 0)});
        }
        io.out << "\nyear by year through the record\n\n" << yt.str();
    }
    if (!found.empty()) {
        io.out << "\n";
        for (const std::string& f : found) {
            io.out << "finding: " << f << "\n";
        }
        return findings;
    }
    return ok;
}

}  // namespace bl::cli
