#include <cmath>
#include <string>

#include "bitternline/brine.hpp"
#include "bitternline/cli.hpp"
#include "bitternline/earthworks.hpp"
#include "bitternline/error.hpp"
#include "bitternline/freeboard.hpp"
#include "bitternline/lifts.hpp"
#include "bitternline/pump.hpp"
#include "bitternline/seepage.hpp"
#include "bitternline/settling.hpp"
#include "bitternline/sluice.hpp"
#include "bitternline/survey.hpp"
#include "bitternline/text.hpp"
#include "bitternline/units.hpp"
#include "bitternline/works.hpp"
#include "commands.hpp"

namespace bl::cli {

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

int liner_command(Args& args, Streams& io) {
    auto k = args.number("conductivity");
    auto target = args.quantity("target", units::Kind::depth);
    double depth = args.quantity("depth", units::Kind::length).value_or(0.4);
    auto strength = args.option("strength");
    auto area = args.quantity("area", units::Kind::area);
    double at = args.quantity("at", units::Kind::temperature).value_or(25);
    bool as_json = args.flag("json");
    args.finish(0, 0);
    if (!k || !target) {
        throw UsageError("give the clay's --conductivity and the --target leak a day");
    }
    double s = strength ? strength_word(*strength, "--strength") : brine::seawater_salinity;
    double t = seepage::thickness_for(*target, *k, depth, s, at);
    if (as_json) {
        json::Value v = document("liner");
        v.put("conductivity_m_per_s", *k)
            .put("target_mm_per_day", 1000 * *target)
            .put("thickness_m", t);
        if (area) {
            v.put("clay_m3", t * *area);
        }
        io.out << v.str();
        return ok;
    }
    std::vector<std::pair<std::string, std::string>> rows{
        {"brine", brine::show_strength(s) + ", " + text::fixed(depth, 2) + " m deep"},
        {"clay", text::fixed(100 * t, 0) + " cm holds the leak to " +
                     text::fixed(1000 * *target, 2) + " mm a day"},
    };
    if (area) {
        rows.emplace_back("to bring in", text::fixed(t * *area, 0) + " m3 for " +
                                             text::fixed(*area / 1e4, 1) + " ha");
    }
    facts(io.out, rows);
    return ok;
}

int dikes_command(Args& args, Streams& io) {
    auto wind = args.quantity("wind", units::Kind::speed);
    earthworks::Section section;
    section.crest = args.quantity("crest", units::Kind::length).value_or(section.crest);
    section.slope = args.number("slope").value_or(section.slope);
    section.settlement =
        args.quantity("settlement", units::Kind::length).value_or(section.settlement);
    bool as_json = args.flag("json");
    bool csv = args.flag("csv");
    std::vector<std::string> words = args.finish(1, 1);
    if (!wind) {
        throw UsageError("give the --wind the dikes must stand");
    }
    works::Works w = works::load(words[0]);
    std::vector<earthworks::Dike> d = earthworks::dikes(w, *wind, section);
    double earth = 0;
    double length = 0;
    text::Table t({"pond", "height m", "length m", "earth m3"});
    json::Value list = json::Value::array();
    for (const earthworks::Dike& x : d) {
        earth += x.earth;
        length += x.length;
        t.row({x.pond->name, text::fixed(x.height, 2), text::fixed(x.length, 0),
               text::fixed(x.earth, 0)});
        json::Value r = json::Value::object();
        r.put("pond", x.pond->name)
            .put("height_m", x.height)
            .put("length_m", x.length)
            .put("earth_m3", x.earth);
        list.add(r);
    }
    t.row({"works", "", text::fixed(length, 0), text::fixed(earth, 0)});
    if (as_json) {
        json::Value v = document("dikes");
        v.put("works", w.name).put("earth_m3", earth).put("length_m", length).put("dikes", list);
        io.out << v.str();
        return ok;
    }
    if (csv) {
        io.out << t.csv();
        return ok;
    }
    io.out << (w.name.empty() ? words[0] : w.name) << ", dikes against a wind of "
           << text::fixed(*wind, 1) << " m/s\n\n"
           << t.str();
    return ok;
}

int lifts_command(Args& args, Streams& io) {
    auto climate_path = args.option("climate");
    auto efficiency = args.number("efficiency");
    bool as_json = args.flag("json");
    bool csv = args.flag("csv");
    std::vector<std::string> words = args.finish(1, 1);
    if (efficiency && !(*efficiency > 0 && *efficiency <= 100)) {
        throw UsageError("--efficiency is a percentage, more than nothing and at most 100");
    }
    works::Works w = works::load(words[0]);
    std::vector<lifts::Transfer> t =
        lifts::transfers(w, works_climate(w, climate_path), efficiency.value_or(70) / 100);
    double total = 0;
    text::Table table({"from", "to", "head m", "brine m3", "how", "energy kWh"});
    json::Value list = json::Value::array();
    for (const lifts::Transfer& x : t) {
        total += x.energy;
        std::string from = x.from ? x.from->name : "sea";
        table.row({from, x.to->name, text::fixed(x.head, 2), text::fixed(x.volume, 0),
                   x.head > 0 ? "pumped" : "by gravity",
                   x.head > 0 ? text::fixed(x.energy / 3.6e6, 0) : ""});
        json::Value r = json::Value::object();
        r.put("from", from)
            .put("to", x.to->name)
            .put("head_m", x.head)
            .put("brine_m3", x.volume)
            .put("energy_kwh", x.energy / 3.6e6);
        list.add(r);
    }
    if (as_json) {
        json::Value v = document("lifts");
        v.put("works", w.name).put("energy_kwh", total / 3.6e6).put("transfers", list);
        io.out << v.str();
        return ok;
    }
    if (csv) {
        io.out << table.csv();
        return ok;
    }
    io.out << (w.name.empty() ? words[0] : w.name) << " at its capacity\n\n" << table.str();
    if (t.empty()) {
        io.out << "the works file gives no pond floors to set against each other\n";
        return ok;
    }
    io.out << "\n";
    facts(io.out, {{"pumping", text::fixed(total / 3.6e6, 0) + " kWh a year"}});
    return ok;
}

int survey_command(Args& args, Streams& io) {
    auto area = args.quantity("area", units::Kind::area);
    auto depth = args.quantity("depth", units::Kind::length);
    double tolerance = args.quantity("tolerance", units::Kind::length).value_or(0.02);
    bool as_json = args.flag("json");
    std::vector<std::string> words = args.finish(1, 1);
    if (!area || !depth) {
        throw UsageError("give the pond's --area and the --depth it is worked at");
    }
    std::vector<survey::Point> points = survey::load(words[0]);
    survey::Floor f = survey::of(points, *area, *depth, tolerance);
    int code = f.dry > 0 ? findings : ok;
    if (as_json) {
        json::Value v = document("survey");
        v.put("points", static_cast<int>(points.size()))
            .put("mean_m", f.mean)
            .put("spread_m", f.spread)
            .put("dry_share", f.dry)
            .put("pocket_share", f.pockets)
            .put("cut_m3", f.cut)
            .put("fill_m3", f.fill);
        io.out << v.str();
        return code;
    }
    io.out << points.size() << " points over " << text::fixed(*area / 1e4, 1) << " ha\n\n";
    auto pc = [](double share) { return text::fixed(100 * share, 0) + " per cent"; };
    facts(io.out, {
                      {"floor", text::fixed(f.mean, 3) + " m on average, spread " +
                                    text::fixed(100 * f.spread, 1) + " cm, from " +
                                    text::fixed(f.lowest, 3) + " to " + text::fixed(f.highest, 3)},
                      {"dry at " + text::fixed(100 * *depth, 0) + " cm", pc(f.dry)},
                      {"pockets", pc(f.pockets) + " more than " + text::fixed(100 * tolerance, 0) +
                                      " cm below the mean"},
                      {"to level it", text::fixed(f.cut, 0) + " m3 cut and " +
                                          text::fixed(f.fill, 0) + " m3 filled"},
                  });
    return code;
}

int settling_command(Args& args, Streams& io) {
    auto area = args.quantity("area", units::Kind::area);
    auto flow = args.quantity("flow", units::Kind::flow);
    std::string list = args.option("sizes").value_or("1,2,5,10,20,50,100");
    double density = args.number("density").value_or(2650);
    double s = brine::seawater_salinity;
    if (auto w = args.option("strength")) {
        s = strength_word(*w, "--strength");
    }
    double at = args.quantity("at", units::Kind::temperature).value_or(20);
    bool as_json = args.flag("json");
    args.finish(0, 0);
    if (!area || !flow) {
        throw UsageError("give the basin's --area and the --flow through it");
    }
    std::vector<double> sizes;
    for (const std::string& w : text::split(list, ',')) {
        auto v = text::number(w);
        if (!v) {
            throw UsageError("--sizes is a list of micrometres, not " + list);
        }
        sizes.push_back(*v * 1e-6);
    }
    auto kind = [](double size) { return size < 2e-6 ? "clay" : size < 63e-6 ? "silt" : "sand"; };
    json::Value list_json = json::Value::array();
    text::Table t({"grain um", "kind", "sinks mm/h", "held %"});
    for (double size : sizes) {
        double v = settling::speed(size, density, s, at);
        double held = settling::held(v, *area, *flow);
        t.row({text::fixed(size * 1e6, 0), kind(size), text::fixed(v * 3.6e6, 2),
               text::fixed(100 * held, 0)});
        json::Value r = json::Value::object();
        r.put("size_um", size * 1e6).put("speed_mm_per_h", v * 3.6e6).put("held", held);
        list_json.add(r);
    }
    if (as_json) {
        json::Value v = document("settling");
        v.put("area_ha", *area / 1e4)
            .put("flow_m3_per_h", *flow * 3600)
            .put("overflow_mm_per_h", *flow / *area * 3.6e6)
            .put("grains", list_json);
        io.out << v.str();
        return ok;
    }
    io.out << "a basin of " << text::fixed(*area / 1e4, 1) << " ha passing "
           << text::fixed(*flow * 3600, 0) << " m3 an hour, an overflow of "
           << text::fixed(*flow / *area * 3.6e6, 2) << " mm an hour\n\n"
           << t.str();
    return ok;
}

}  // namespace bl::cli
