#include <cmath>
#include <string>

#include "bitternline/brine.hpp"
#include "bitternline/capacity.hpp"
#include "bitternline/cli.hpp"
#include "bitternline/climate.hpp"
#include "bitternline/error.hpp"
#include "bitternline/freeboard.hpp"
#include "bitternline/harvest.hpp"
#include "bitternline/pump.hpp"
#include "bitternline/sluice.hpp"
#include "bitternline/text.hpp"
#include "bitternline/units.hpp"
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
    auto climate_path = args.option("climate");
    std::vector<std::string> words = args.finish(1, 1);
    works::Works w = works::load(words[0]);
    climate::Climate c = works_climate(w, climate_path);
    capacity::Capacity cap = capacity::of(w, c);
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

int harvest_command(Args& args, Streams& io) {
    harvest::Options o;
    o.loss = percent(args, "loss", o.loss);
    o.wash = percent(args, "wash", o.wash);
    o.moisture = percent(args, "moisture", o.moisture);
    o.first = args.flag("first");
    if (auto f = args.quantity("floor", units::Kind::length)) {
        o.floor = *f;
    }
    double bulk = args.number("bulk").value_or(1250);
    double width = args.quantity("width", units::Kind::length).value_or(20);
    auto salt = args.quantity("salt", units::Kind::mass);
    auto area = args.quantity("area", units::Kind::area);
    auto climate_path = args.option("climate");
    bool as_json = args.flag("json");
    std::vector<std::string> words = args.finish(0, 1);
    std::string source;
    if (!words.empty()) {
        if (salt || area) {
            throw UsageError("give a works file or --salt and --area, not both");
        }
        works::Works w = works::load(words[0]);
        capacity::Capacity cap = capacity::of(w, works_climate(w, climate_path));
        salt = cap.salt;
        area = w.area(works::Stage::crystallizer);
        source = w.name.empty() ? words[0] : w.name;
        if (!(*area > 0)) {
            throw UsageError("the works has no crystallizers to harvest");
        }
    } else if (!salt || !area) {
        throw UsageError("give a works file, or the season's --salt and the --area it lies on");
    }
    harvest::Harvest h = harvest::season(*salt, *area, o);
    harvest::Stockpile st = harvest::stack(h.wet, bulk, 37, width);
    if (as_json) {
        json::Value v = document("harvest");
        v.put("laid_t", h.laid / 1000)
            .put("area_ha", *area / 1e4)
            .put("crust_mm", 1000 * h.crust)
            .put("into_floor_t", h.into_floor / 1000)
            .put("lifted_t", h.lifted / 1000)
            .put("lost_t", h.lost / 1000)
            .put("washed_away_t", h.washed_away / 1000)
            .put("dry_t", h.dry / 1000)
            .put("wet_t", h.wet / 1000)
            .put("stockpile_m3", st.volume)
            .put("stockpile_height_m", st.height)
            .put("stockpile_length_m", st.length);
        io.out << v.str();
        return ok;
    }
    if (!source.empty()) {
        io.out << "a season at " << source << "\n\n";
    }
    auto t = [](double kg) { return text::fixed(kg / 1000, 0) + " t"; };
    std::vector<std::pair<std::string, std::string>> rows{
        {"laid down", t(h.laid) + " on " + text::fixed(*area / 1e4, 1) + " ha"},
        {"crust", text::fixed(100 * h.crust, 1) + " cm"},
    };
    if (o.first) {
        rows.emplace_back("into the floor",
                          t(h.into_floor) + ", " + text::fixed(100 * o.floor, 0) + " cm thick");
    }
    rows.insert(rows.end(),
                {
                    {"lifted", t(h.lifted)},
                    {"left behind", t(h.lost)},
                    {"washed away", t(h.washed_away)},
                    {"stacked dry", t(h.dry)},
                    {"stacked wet",
                     t(h.wet) + " at " + text::fixed(100 * o.moisture, 0) + " per cent moisture"},
                    {"stockpile", text::fixed(st.volume, 0) + " m3, " + text::fixed(st.height, 1) +
                                      " m high, " + text::fixed(st.length, 0) + " m of ridge"},
                });
    facts(io.out, rows);
    return ok;
}

int freeboard_command(Args& args, Streams& io) {
    auto wind = args.quantity("wind", units::Kind::speed);
    auto fetch = args.quantity("fetch", units::Kind::length);
    auto depth = args.quantity("depth", units::Kind::length);
    auto works_path = args.option("works");
    freeboard::Exposure e{};
    e.slope = args.number("slope").value_or(3);
    e.roughness = args.number("roughness").value_or(0.8);
    double allowance = args.quantity("allowance", units::Kind::length).value_or(0.15);
    bool as_json = args.flag("json");
    args.finish(0, 0);
    if (!wind) {
        throw UsageError("give the --wind the dikes must stand");
    }
    e.wind = *wind;
    struct Row {
        std::string pond;
        freeboard::Exposure exposure;
    };
    std::vector<Row> rows;
    if (works_path) {
        if (fetch || depth) {
            throw UsageError("give a works file or a fetch and depth, not both");
        }
        works::Works w = works::load(*works_path);
        for (const works::Pond* p : w.train()) {
            freeboard::Exposure x = e;
            x.fetch = std::sqrt(2 * p->area);
            x.depth = p->depth;
            rows.push_back({p->name, x});
        }
    } else {
        if (!fetch || !depth) {
            throw UsageError("give the --fetch and --depth, or a --works file");
        }
        e.fetch = *fetch;
        e.depth = *depth;
        rows.push_back({"", e});
    }
    json::Value list = json::Value::array();
    text::Table t(
        {"pond", "fetch m", "depth m", "setup m", "wave m", "period s", "run-up m", "freeboard m"});
    for (const Row& r : rows) {
        freeboard::Freeboard f = freeboard::needed(r.exposure, allowance);
        t.row({r.pond, text::fixed(r.exposure.fetch, 0), text::fixed(r.exposure.depth, 2),
               text::fixed(f.setup, 3), text::fixed(f.waves.height, 2),
               text::fixed(f.waves.period, 1), text::fixed(f.runup, 2), text::fixed(f.total, 2)});
        json::Value j = json::Value::object();
        j.put("pond", r.pond)
            .put("fetch_m", r.exposure.fetch)
            .put("depth_m", r.exposure.depth)
            .put("setup_m", f.setup)
            .put("wave_height_m", f.waves.height)
            .put("wave_period_s", f.waves.period)
            .put("runup_m", f.runup)
            .put("freeboard_m", f.total);
        list.add(j);
    }
    if (as_json) {
        json::Value v = document("freeboard");
        v.put("wind_m_per_s", e.wind).put("allowance_m", allowance).put("dikes", list);
        io.out << v.str();
        return ok;
    }
    if (!works_path) {
        freeboard::Freeboard f = freeboard::needed(rows.front().exposure, allowance);
        facts(io.out, {
                          {"wind setup", text::fixed(f.setup, 3) + " m"},
                          {"waves", text::fixed(f.waves.height, 2) + " m high, " +
                                        text::fixed(f.waves.period, 1) + " s apart"},
                          {"run-up", text::fixed(f.runup, 2) + " m"},
                          {"allowance", text::fixed(allowance, 2) + " m"},
                          {"freeboard", text::fixed(f.total, 2) + " m above still brine"},
                      });
        return ok;
    }
    io.out << "dikes against a wind of " << text::fixed(e.wind, 1) << " m/s\n\n" << t.str();
    return ok;
}

int pump_command(Args& args, Streams& io) {
    auto flow = args.quantity("flow", units::Kind::flow);
    auto lift = args.quantity("lift", units::Kind::length);
    auto length = args.quantity("length", units::Kind::length);
    auto diameter = args.quantity("diameter", units::Kind::length);
    pump::Duty d{};
    d.roughness = args.quantity("roughness", units::Kind::length).value_or(5e-5);
    d.minor = args.number("minor").value_or(5);
    if (auto s = args.option("strength")) {
        d.salinity = strength_word(*s, "--strength");
    }
    d.celsius = args.quantity("at", units::Kind::temperature).value_or(25);
    auto efficiency = args.number("efficiency");
    auto volume = args.quantity("volume", units::Kind::volume);
    auto price = args.number("price");
    bool as_json = args.flag("json");
    args.finish(0, 0);
    if (!flow || !lift || !length || !diameter) {
        throw UsageError("give the --flow, the --lift, and the pipe's --length and --diameter");
    }
    if (efficiency && !(*efficiency > 0 && *efficiency <= 100)) {
        throw UsageError("--efficiency is a percentage, more than nothing and at most 100");
    }
    d.flow = *flow;
    d.lift = *lift;
    d.length = *length;
    d.diameter = *diameter;
    d.efficiency = efficiency.value_or(70) / 100;
    pump::Result r = pump::work(d);
    double kwh = volume ? pump::energy(d, *volume) / 3.6e6 : 0;
    if (as_json) {
        json::Value v = document("pump");
        v.put("flow_m3_per_h", d.flow * 3600)
            .put("velocity_m_per_s", r.velocity)
            .put("reynolds", r.reynolds)
            .put("friction_factor", r.friction)
            .put("wall_loss_m", r.wall_loss)
            .put("fitting_loss_m", r.fitting_loss)
            .put("head_m", r.head)
            .put("hydraulic_kw", r.hydraulic / 1000)
            .put("drawn_kw", r.drawn / 1000);
        if (volume) {
            v.put("volume_m3", *volume).put("energy_kwh", kwh);
            if (price) {
                v.put("cost", kwh * *price);
            }
        }
        io.out << v.str();
        return ok;
    }
    std::vector<std::pair<std::string, std::string>> rows{
        {"brine", brine::show_strength(d.salinity)},
        {"velocity",
         text::fixed(r.velocity, 2) + " m/s, Reynolds number " + text::fixed(r.reynolds, 0)},
        {"friction factor", text::fixed(r.friction, 4)},
        {"head", text::fixed(r.head, 2) + " m: " + text::fixed(d.lift, 2) + " lift, " +
                     text::fixed(r.wall_loss, 2) + " pipe, " + text::fixed(r.fitting_loss, 2) +
                     " fittings"},
        {"power", text::fixed(r.hydraulic / 1000, 1) + " kW to the brine, " +
                      text::fixed(r.drawn / 1000, 1) + " kW at the motor"},
    };
    if (volume) {
        rows.emplace_back("energy", text::fixed(kwh, 0) + " kWh for " + text::fixed(*volume, 0) +
                                        " m3, " + text::fixed(*volume / d.flow / 3600, 0) +
                                        " hours running");
        if (price) {
            rows.emplace_back("cost", text::fixed(kwh * *price, 0));
        }
    }
    facts(io.out, rows);
    return ok;
}

int sluice_command(Args& args, Streams& io) {
    auto weir = args.quantity("weir", units::Kind::length);
    auto head = args.quantity("head", units::Kind::length);
    double tail = args.quantity("tail", units::Kind::length).value_or(0);
    auto gate = args.quantity("gate", units::Kind::area);
    auto drop = args.quantity("drop", units::Kind::length);
    auto from = args.quantity("from", units::Kind::area);
    auto to = args.quantity("to", units::Kind::area);
    auto volume = args.quantity("volume", units::Kind::volume);
    bool as_json = args.flag("json");
    args.finish(0, 0);
    if (weir.has_value() == gate.has_value()) {
        throw UsageError("give a --weir's width or a --gate's opening");
    }
    json::Value v = document("sluice");
    std::vector<std::pair<std::string, std::string>> rows;
    double q = 0;
    if (weir) {
        if (!head) {
            throw UsageError("give the --head of brine over the weir's crest");
        }
        q = sluice::weir(*weir, *head, tail);
        v.put("weir_m", *weir).put("head_m", *head).put("tail_m", tail);
        rows.emplace_back("weir", text::fixed(*weir, 2) + " m wide, " +
                                      text::fixed(100 * *head, 1) + " cm over its crest" +
                                      (tail > 0 ? ", " + text::fixed(100 * tail, 1) + " cm below"
                                                : std::string()));
    } else {
        if (!drop) {
            throw UsageError("give the --drop between the two sides of the gate");
        }
        q = sluice::gate(*gate, *drop);
        v.put("gate_m2", *gate).put("drop_m", *drop);
        rows.emplace_back("gate", text::fixed(*gate, 3) + " m2 open under a drop of " +
                                      text::fixed(100 * *drop, 1) + " cm");
    }
    v.put("flow_m3_per_s", q);
    rows.emplace_back("flow",
                      text::fixed(q, 3) + " m3/s, " + text::fixed(q * 3600, 0) + " m3 an hour");
    if (gate && from && to) {
        double level = sluice::level_out(*gate, *drop, *from, *to);
        double half = sluice::partly(*gate, *drop, *drop / 2, *from, *to);
        v.put("level_out_s", level).put("halve_s", half);
        rows.emplace_back("level", "in " + units::duration(level) + ", the drop halved in " +
                                       units::duration(half));
    } else if (from || to) {
        throw UsageError("give both ponds' areas, --from and --to, with a gate");
    }
    if (volume) {
        v.put("volume_m3", *volume).put("time_s", *volume / q);
        rows.emplace_back("to let " + text::fixed(*volume, 0) + " m3 through",
                          units::duration(*volume / q) + " at that flow");
    }
    if (as_json) {
        io.out << v.str();
        return ok;
    }
    facts(io.out, rows);
    return ok;
}

}  // namespace bl::cli
