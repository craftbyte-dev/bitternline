#include <string>

#include "bitternline/biology.hpp"
#include "bitternline/brine.hpp"
#include "bitternline/capacity.hpp"
#include "bitternline/check.hpp"
#include "bitternline/cli.hpp"
#include "bitternline/climate.hpp"
#include "bitternline/cost.hpp"
#include "bitternline/error.hpp"
#include "bitternline/harvest.hpp"
#include "bitternline/report.hpp"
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

int ponds_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    bool csv = args.flag("csv");
    std::vector<std::string> words = args.finish(1, 1);
    works::Works w = works::load(words[0]);
    std::vector<const works::Pond*> train = w.train();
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
    std::vector<std::string> words = args.finish(1, 1);
    works::Works w = works::load(words[0]);
    climate::Climate c = works_climate(w, climate_path);
    capacity::Capacity cap = capacity::of(w, c);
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

int check_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    std::vector<std::string> words = args.finish(1, 1);
    works::Works w = works::load(words[0]);
    std::vector<check::Finding> found = check::review(w);
    std::string name = w.name.empty() ? words[0] : w.name;
    if (as_json) {
        json::Value v = document("check");
        json::Value list = json::Value::array();
        for (const check::Finding& f : found) {
            json::Value r = json::Value::object();
            r.put("pond", f.pond).put("message", f.message);
            list.add(r);
        }
        v.put("works", w.name).put("findings", list);
        io.out << v.str();
        return found.empty() ? ok : findings;
    }
    if (found.empty()) {
        io.out << name << ": nothing to look at\n";
        return ok;
    }
    io.out << name << ":\n";
    for (const check::Finding& f : found) {
        io.out << "  " << (f.pond.empty() ? "the works" : "pond " + f.pond) << " " << f.message
               << "\n";
    }
    return findings;
}

int report_command(Args& args, Streams& io) {
    auto climate_path = args.option("climate");
    auto out = args.option("out");
    std::vector<std::string> words = args.finish(1, 1);
    works::Works w = works::load(words[0]);
    std::string md = report::markdown(w, works_climate(w, climate_path));
    if (out) {
        save(*out, md);
        return ok;
    }
    io.out << md;
    return ok;
}

int biology_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    std::vector<std::string> words = args.finish(0, 1);
    json::Value v = document("biology");
    if (words.empty()) {
        text::Table t({"life", "from Be", "to Be", "what it does"});
        json::Value list = json::Value::array();
        for (const biology::Life& l : biology::all()) {
            // grams in a litre, read back as degrees Baume at 20 C
            auto be = [](double gl) {
                return brine::baume(brine::gravity20(brine::from_grams_per_litre(gl)));
            };
            t.row({std::string(l.name), text::fixed(be(l.from), 1), text::fixed(be(l.to), 1),
                   std::string(l.role)});
            json::Value r = json::Value::object();
            r.put("life", std::string(l.name))
                .put("from_g_per_l", l.from)
                .put("to_g_per_l", l.to)
                .put("role", std::string(l.role));
            list.add(r);
        }
        if (as_json) {
            v.put("life", list);
            io.out << v.str();
            return ok;
        }
        io.out << t.str();
        return ok;
    }
    works::Works w = works::load(words[0]);
    text::Table t({"pond", "mean Be", "g/L", "life"});
    json::Value list = json::Value::array();
    for (const works::Pond* p : w.train()) {
        double be = (p->in + p->out) / 2;
        double gl = brine::grams_per_litre(brine::from_baume(be), 20);
        std::string names;
        json::Value lives = json::Value::array();
        for (const biology::Life& l : biology::living(gl)) {
            names += (names.empty() ? "" : ", ") + std::string(l.name);
            lives.add(std::string(l.name));
        }
        t.row({p->name, text::fixed(be, 1), text::fixed(gl, 0), names});
        json::Value r = json::Value::object();
        r.put("pond", p->name).put("baume", be).put("g_per_l", gl).put("life", lives);
        list.add(r);
    }
    if (as_json) {
        v.put("works", w.name).put("ponds", list);
        io.out << v.str();
        return ok;
    }
    io.out << t.str();
    return ok;
}

int sensitivity_command(Args& args, Streams& io) {
    auto climate_path = args.option("climate");
    bool as_json = args.flag("json");
    bool csv = args.flag("csv");
    std::vector<std::string> words = args.finish(1, 1);
    works::Works w = works::load(words[0]);
    std::vector<sensitivity::Case> cases = sensitivity::cases(w, works_climate(w, climate_path));
    if (as_json) {
        json::Value v = document("sensitivity");
        json::Value list = json::Value::array();
        for (const sensitivity::Case& x : cases) {
            json::Value r = json::Value::object();
            r.put("change", x.change).put("salt_t", x.salt / 1000).put("against", x.against);
            list.add(r);
        }
        v.put("works", w.name).put("cases", list);
        io.out << v.str();
        return ok;
    }
    text::Table t({"change", "salt t", "against it %"});
    for (const sensitivity::Case& x : cases) {
        t.row({x.change, text::fixed(x.salt / 1000, 0),
               x.change == cases.front().change ? "" : text::fixed(100 * x.against, 1)});
    }
    if (csv) {
        io.out << t.csv();
        return ok;
    }
    io.out << (w.name.empty() ? words[0] : w.name) << ", the salt it can make under each change\n\n"
           << t.str();
    return ok;
}

int cost_command(Args& args, Streams& io) {
    auto climate_path = args.option("climate");
    cost::Prices p;
    p.energy = args.number("energy").value_or(p.energy);
    p.intake_lift = args.quantity("intake-lift", units::Kind::length).value_or(p.intake_lift);
    p.harvest_rate = args.number("harvest-rate").value_or(p.harvest_rate);
    p.harvest_hour = args.number("harvest-hour").value_or(p.harvest_hour);
    p.wash = args.number("wash").value_or(p.wash);
    p.dike_km = args.number("dike-km").value_or(p.dike_km);
    bool as_json = args.flag("json");
    std::vector<std::string> words = args.finish(1, 1);
    works::Works w = works::load(words[0]);
    climate::Climate c = works_climate(w, climate_path);
    std::vector<cost::Item> items = cost::year(w, c, p);
    capacity::Capacity cap = capacity::of(w, c);
    double area = w.area(works::Stage::crystallizer);
    double dry = area > 0 && cap.salt > 0 ? harvest::season(cap.salt, area).dry / 1000 : 0;
    double total = 0;
    for (const cost::Item& i : items) {
        total += i.cost;
    }
    double per = dry > 0 ? total / dry : 0;
    if (as_json) {
        json::Value v = document("cost");
        json::Value list = json::Value::array();
        for (const cost::Item& i : items) {
            json::Value r = json::Value::object();
            r.put("item", i.what).put("cost", i.cost);
            list.add(r);
        }
        v.put("works", w.name)
            .put("salt_t", dry)
            .put("total", total)
            .put("per_tonne", per)
            .put("items", list);
        io.out << v.str();
        return ok;
    }
    text::Table t({"", "a year", "a tonne"});
    for (const cost::Item& i : items) {
        t.row({i.what, text::fixed(i.cost, 0), text::fixed(dry > 0 ? i.cost / dry : 0, 2)});
    }
    t.row({"all of it", text::fixed(total, 0), text::fixed(per, 2)});
    io.out << (w.name.empty() ? words[0] : w.name) << " at its capacity, " << text::fixed(dry, 0)
           << " t stacked dry a year\n\n"
           << t.str();
    return ok;
}

int carbon_command(Args& args, Streams& io) {
    auto climate_path = args.option("climate");
    cost::Emissions e;
    e.grid = args.number("grid").value_or(e.grid);
    e.diesel = args.number("diesel").value_or(e.diesel);
    e.litres_an_hour = args.number("litres").value_or(e.litres_an_hour);
    bool as_json = args.flag("json");
    std::vector<std::string> words = args.finish(1, 1);
    if (!(e.grid >= 0 && e.diesel >= 0 && e.litres_an_hour >= 0)) {
        throw UsageError("--grid, --diesel and --litres are no less than nothing");
    }
    works::Works w = works::load(words[0]);
    cost::Use u = cost::use(w, works_climate(w, climate_path));
    double pumping = (u.intake_kwh + u.lift_kwh) * e.grid;
    double harvesting = u.harvest_hours * e.litres_an_hour * e.diesel;
    double total = pumping + harvesting;
    double per = u.salt > 0 ? total / u.salt : 0;
    if (as_json) {
        json::Value v = document("carbon");
        v.put("works", w.name)
            .put("pumping_t", pumping / 1000)
            .put("harvesting_t", harvesting / 1000)
            .put("total_t", total / 1000)
            .put("kg_per_tonne", per);
        io.out << v.str();
        return ok;
    }
    io.out << (w.name.empty() ? words[0] : w.name) << " at its capacity, " << text::fixed(u.salt, 0)
           << " t stacked dry a year\n\n";
    facts(io.out, {
                      {"pumping", text::fixed(pumping / 1000, 1) + " t of carbon dioxide from " +
                                      text::fixed(u.intake_kwh + u.lift_kwh, 0) + " kWh"},
                      {"harvesting", text::fixed(harvesting / 1000, 1) + " t from " +
                                         text::fixed(u.harvest_hours * e.litres_an_hour, 0) +
                                         " litres of diesel"},
                      {"all of it", text::fixed(total / 1000, 1) + " t a year, " +
                                        text::fixed(per, 2) + " kg a tonne of salt"},
                  });
    return ok;
}

}  // namespace bl::cli
