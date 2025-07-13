#include <array>
#include <map>
#include <string>

#include "bitternline/activity.hpp"
#include "bitternline/biology.hpp"
#include "bitternline/brine.hpp"
#include "bitternline/capacity.hpp"
#include "bitternline/check.hpp"
#include "bitternline/cli.hpp"
#include "bitternline/climate.hpp"
#include "bitternline/cost.hpp"
#include "bitternline/error.hpp"
#include "bitternline/expand.hpp"
#include "bitternline/harvest.hpp"
#include "bitternline/path.hpp"
#include "bitternline/report.hpp"
#include "bitternline/season.hpp"
#include "bitternline/sensitivity.hpp"
#include "bitternline/svg.hpp"
#include "bitternline/text.hpp"
#include "bitternline/works.hpp"
#include "commands.hpp"

namespace bl::cli {
namespace {

std::string joined(const std::vector<std::string>& names) {
    std::string out;
    for (const std::string& n : names) {
        out += (out.empty() ? "" : ", ") + n;
    }
    return out;
}

constexpr std::array<works::Stage, 4> stages{works::Stage::intake, works::Stage::concentrator,
                                             works::Stage::crystallizer, works::Stage::bittern};

}  // namespace

climate::Climate works_climate(const works::Works& w, const std::optional<std::string>& path) {
    if (path) {
        return climate::load(*path);
    }
    if (w.climate.empty()) {
        throw UsageError("the works file names no climate; give one with --climate");
    }
    return climate::load(w.climate);
}

double salt_a_year(const std::vector<std::string>& words, std::optional<double> mass,
                   const std::optional<std::string>& climate_path, std::string& name,
                   const std::string& moved) {
    if (words.empty()) {
        if (!mass) {
            throw UsageError("give a works or the --mass of salt " + moved + " a year");
        }
        return *mass;
    }
    if (mass) {
        throw UsageError("give a works or a --mass of salt, not both");
    }
    works::Works w = works::load(words[0]);
    name = w.name.empty() ? words[0] : w.name;
    return capacity::of(w, works_climate(w, climate_path)).salt;
}

int ponds_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    bool csv = args.flag("csv");
    bool as_tree = args.flag("tree");
    auto drawing = args.option("svg");
    std::vector<std::string> words = args.finish(1, 1);
    works::Works w = works::load(words[0]);
    std::vector<const works::Pond*> train = w.train();
    if (as_tree) {
        io.out << works::tree(w);
        return ok;
    }
    if (drawing) {
        // each pond in the column of the longest run of feeds that reaches it
        std::map<const works::Pond*, int> column;
        for (const works::Pond* p : train) {
            column.emplace(p, 0);
        }
        for (const works::Pond* p : train) {
            for (const std::string& f : p->feeds) {
                const works::Pond* q = &w.pond(f);
                column[q] = std::max(column[q], column[p] + 1);
            }
        }
        svg::Diagram d;
        d.title = w.name.empty() ? words[0] : w.name;
        std::map<int, int> rows;
        std::map<const works::Pond*, std::size_t> at;
        for (const works::Pond* p : train) {
            int c = column[p];
            at[p] = d.boxes.size();
            d.boxes.push_back({p->name,
                               std::string(works::stage_name(p->stage)) + " " +
                                   text::fixed(p->area / 1e4, 1) + " ha",
                               c, rows[c]++, svg::colour(static_cast<std::size_t>(p->stage))});
        }
        for (const works::Pond* p : train) {
            for (const std::string& f : p->feeds) {
                d.arrows.push_back({at[p], at[&w.pond(f)]});
            }
        }
        save(*drawing, d.str());
    }
    if (as_json) {
        json::Value v = document("ponds");
        v.put("works", w.name).put("total_area_ha", w.total_area() / 1e4);
        json::Value list = json::Value::array();
        for (const works::Pond* p : train) {
            json::Value feeds = json::Value::array();
            for (const std::string& f : p->feeds) {
                feeds.add(f);
            }
            json::Value r = json::Value::object();
            r.put("pond", p->name)
                .put("stage", std::string(works::stage_name(p->stage)))
                .put("area_ha", p->area / 1e4)
                .put("depth_m", p->depth)
                .put("in_baume", p->in)
                .put("out_baume", p->out)
                .put("brine_m3", p->area * p->depth)
                .put("seepage_mm_per_day", 1000 * p->seepage)
                .put("note", p->note)
                .put("feeds", feeds);
            list.add(r);
        }
        v.put("ponds", list);
        io.out << v.str();
        return ok;
    }
    text::Table t({"pond", "stage", "area ha", "depth m", "in Be", "out Be", "brine m3", "feeds"});
    for (const works::Pond* p : train) {
        t.row({p->name, std::string(works::stage_name(p->stage)), text::fixed(p->area / 1e4, 1),
               text::fixed(p->depth, 2), text::fixed(p->in, 1), text::fixed(p->out, 1),
               text::fixed(p->area * p->depth, 0), joined(p->feeds)});
    }
    if (csv) {
        io.out << t.csv();
        return ok;
    }
    io.out << (w.name.empty() ? words[0] : w.name) << ": " << w.ponds.size() << " ponds, "
           << text::fixed(w.total_area() / 1e4, 1) << " ha of water\n\n"
           << t.str() << "\n";
    text::Table s({"stage", "area ha", "share %"});
    for (works::Stage st : stages) {
        if (w.area(st) > 0) {
            s.row({std::string(works::stage_name(st)), text::fixed(w.area(st) / 1e4, 1),
                   text::fixed(100 * w.area(st) / w.total_area(), 1)});
        }
    }
    io.out << s.str();
    return ok;
}

int capacity_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    bool csv = args.flag("csv");
    auto climate_path = args.option("climate");
    auto drawing = args.option("svg");
    bool season_only = args.flag("season");
    std::vector<std::string> words = args.finish(1, 1);
    works::Works w = works::load(words[0]);
    climate::Climate c = works_climate(w, climate_path);
    std::array<bool, 12> running{};
    running.fill(true);
    std::string when = "the year round";
    if (season_only) {
        // the drying season of a crystallizer's brine, the wet months spent resting
        double aw = activity::water_activity(path::brine_at(brine::from_baume(27), {25, w.intake}));
        season::Season s = season::of(c, aw);
        if (s.months == 0) {
            throw DesignError("no month dries a crystallizer here, so there is no season to run");
        }
        for (int m = 1; m <= 12; ++m) {
            running[static_cast<std::size_t>(m - 1)] = season::within(s, m);
        }
        when = std::string(climate::month_name(s.first)) + " to " +
               std::string(climate::month_name(s.last));
    }
    capacity::Capacity cap = capacity::of(w, c, running);
    if (drawing) {
        svg::Chart chart;
        chart.title = "the seawater each pond could serve, and what it is asked to";
        chart.y_label = "million m3 of seawater a year";
        svg::Series room{"could serve", {}, {}, svg::colour(0), false, true};
        svg::Series asked{"asked to", {}, {}, svg::colour(2), false, true};
        for (std::size_t i = 0; i < cap.ponds.size(); ++i) {
            const capacity::PondLoad& l = cap.ponds[i];
            chart.x_names.push_back(l.pond->name);
            room.x.push_back(static_cast<double>(i + 1));
            room.y.push_back(l.seawater / 1e6);
            asked.x.push_back(static_cast<double>(i + 1));
            asked.y.push_back(l.used * l.seawater / 1e6);
        }
        chart.series = {room, asked};
        save(*drawing, chart.str());
    }
    bool short_of = w.production > 0 && cap.salt < w.production;
    if (as_json) {
        json::Value v = document("capacity");
        v.put("works", w.name)
            .put("site", c.site)
            .put("seawater_m3", cap.seawater)
            .put("lost_m3", cap.lost)
            .put("salt_t", cap.salt / 1000)
            .put("salt_kg_per_m3", cap.salt_per_m3)
            .put("narrow_from_baume", cap.narrow_from)
            .put("narrow_to_baume", cap.narrow_to)
            .put("production_t", w.production / 1000)
            .put("short", short_of);
        json::Value list = json::Value::array();
        for (const capacity::PondLoad& l : cap.ponds) {
            json::Value r = json::Value::object();
            r.put("pond", l.pond->name)
                .put("water_activity", l.activity)
                .put("net_evaporation_mm", 1000 * l.evaporation)
                .put("water_m3_per_m3", l.water)
                .put("serves_m3", l.seawater)
                .put("lost_m3", l.lost)
                .put("used", l.used);
            list.add(r);
        }
        v.put("ponds", list);
        io.out << v.str();
        return short_of ? findings : ok;
    }
    text::Table t({"pond", "stage", "area ha", "water activity", "net evaporation mm",
                   "water off m3/m3", "serves m3", "used %"});
    for (const capacity::PondLoad& l : cap.ponds) {
        t.row({l.pond->name, std::string(works::stage_name(l.pond->stage)),
               text::fixed(l.pond->area / 1e4, 1), text::fixed(l.activity, 3),
               text::fixed(1000 * l.evaporation, 0), text::fixed(l.water, 3),
               text::fixed(l.seawater, 0), text::fixed(100 * l.used, 0)});
    }
    if (csv) {
        io.out << t.csv();
        return short_of ? findings : ok;
    }
    io.out << (w.name.empty() ? words[0] : w.name) << " on the weather of "
           << (c.site.empty() ? "its climate" : c.site) << "\n\n"
           << t.str() << "\n";
    std::vector<std::pair<std::string, std::string>> rows{
        {"seawater", text::fixed(cap.seawater / 1e6, 2) + " million m3 a year"},
        {"salt", text::fixed(cap.salt / 1000, 0) + " t a year, " + text::fixed(cap.salt_per_m3, 2) +
                     " kg a m3"},
        {"held back", "between " + text::fixed(cap.narrow_from, 1) + " and " +
                          text::fixed(cap.narrow_to, 1) + " Be"},
        {"running", when},
    };
    if (cap.lost > 0) {
        rows.emplace_back("seeps away", "the salts of " + text::fixed(cap.lost / 1e6, 2) +
                                            " million m3 of seawater, " +
                                            text::fixed(100 * cap.lost / cap.seawater, 0) +
                                            " per cent of the intake");
    }
    if (w.production > 0) {
        rows.emplace_back("asked for",
                          text::fixed(w.production / 1000, 0) + " t, of which it makes " +
                              text::fixed(100 * cap.salt / w.production, 0) + " per cent");
    }
    facts(io.out, rows);
    return short_of ? findings : ok;
}

int expand_command(Args& args, Streams& io) {
    auto target = args.quantity("to", units::Kind::mass);
    double step = args.number("step").value_or(10);
    auto lined = args.quantity("lined", units::Kind::depth);
    auto climate_path = args.option("climate");
    bool as_json = args.flag("json");
    std::vector<std::string> words = args.finish(1, 1);
    if (!target) {
        throw UsageError("give the salt to grow the works --to, tonnes a year");
    }
    if (!(step >= 1 && step <= 100)) {
        throw UsageError("--step is a per cent from 1 to 100");
    }
    works::Works w = works::load(words[0]);
    climate::Climate c = works_climate(w, climate_path);
    capacity::Capacity was = capacity::of(w, c);
    double before = was.salt;
    expand::Plan p = expand::to(w, c, *target, step / 100);
    capacity::Capacity now = capacity::of(p.grown, c);
    auto band = [](const capacity::Capacity& k) {
        return text::fixed(k.narrow_from, 1) + " to " + text::fixed(k.narrow_to, 1) + " Be";
    };
    // lining is measured against what the works makes as it stands
    std::vector<expand::Lining> linings = expand::linings(w, c, lined.value_or(0.0002));
    if (as_json) {
        json::Value v = document("expansion");
        json::Value list = json::Value::array();
        for (const auto& [name, added] : p.added) {
            json::Value r = json::Value::object();
            r.put("pond", name).put("added_ha", added / 1e4);
            list.add(r);
        }
        v.put("works", w.name)
            .put("salt_before_t", before / 1000)
            .put("salt_after_t", p.salt / 1000)
            .put("area_before_ha", w.total_area() / 1e4)
            .put("area_after_ha", p.grown.total_area() / 1e4)
            .put("held_back_before_be",
                 json::Value::array().add(was.narrow_from).add(was.narrow_to))
            .put("held_back_after_be", json::Value::array().add(now.narrow_from).add(now.narrow_to))
            .put("ponds", list);
        json::Value lining = json::Value::array();
        for (const expand::Lining& l : linings) {
            json::Value r = json::Value::object();
            r.put("pond", l.pond).put("salt_t", l.salt / 1000);
            lining.add(r);
        }
        v.put("lining", lining);
        io.out << v.str();
        return ok;
    }
    io.out << (w.name.empty() ? words[0] : w.name) << " grown from "
           << text::fixed(before / 1000, 0) << " to " << text::fixed(p.salt / 1000, 0)
           << " t a year\n\n";
    if (p.added.empty()) {
        io.out << "it makes that already; nothing needs enlarging\n";
        return ok;
    }
    text::Table t({"pond", "added ha", "now ha"});
    for (const works::Pond* pond : p.grown.train()) {
        auto it = p.added.find(pond->name);
        if (it != p.added.end()) {
            t.row({pond->name, text::fixed(it->second / 1e4, 1), text::fixed(pond->area / 1e4, 1)});
        }
    }
    io.out << t.str() << "\n";
    facts(io.out, {{"the works", text::fixed(w.total_area() / 1e4, 1) + " ha now, " +
                                     text::fixed(p.grown.total_area() / 1e4, 1) + " ha grown"},
                   {"held back", "from " + band(was) + ", once grown " + band(now)}});
    if (!linings.empty()) {
        io.out << "\nor line one pond's floor instead\n\n";
        text::Table l({"pond", "makes t", "more %"});
        for (const expand::Lining& one : linings) {
            l.row({one.pond, text::fixed(one.salt / 1000, 0),
                   text::fixed(100 * (one.salt / before - 1), 0)});
        }
        io.out << l.str();
    }
    return ok;
}

}  // namespace bl::cli
