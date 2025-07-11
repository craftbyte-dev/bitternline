#include <cmath>
#include <optional>
#include <string>

#include "bitternline/brine.hpp"
#include "bitternline/capacity.hpp"
#include "bitternline/check.hpp"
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
#include "bitternline/svg.hpp"
#include "bitternline/text.hpp"
#include "bitternline/tide.hpp"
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
    auto shutoff = args.quantity("shutoff", units::Kind::length);
    auto rated = args.option("rated");
    bool as_json = args.flag("json");
    args.finish(0, 0);
    std::optional<pump::Curve> curve;
    if (shutoff || rated) {
        if (!shutoff || !rated || flow) {
            throw UsageError(
                "give a pump's --shutoff head and --rated FLOW:HEAD in place of --flow");
        }
        auto colon = rated->find(':');
        if (colon == std::string::npos) {
            throw UsageError("--rated is a flow and a head, as 900:6, not " + *rated);
        }
        try {
            curve = pump::Curve{*shutoff, units::parse(rated->substr(0, colon), units::Kind::flow),
                                units::parse(rated->substr(colon + 1), units::Kind::length)};
        } catch (const InputError& e) {
            throw UsageError("--rated: " + e.detail());
        }
        flow = 1.0;  // stands in until the operating point is found
    }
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
    pump::Result r{};
    if (curve) {
        double q = 0;
        r = pump::operating_point(d, *curve, q);
        d.flow = q;
    } else {
        r = pump::work(d);
    }
    double kwh = volume ? pump::energy(d, *volume) / 3.6e6 : 0;
    if (as_json) {
        json::Value v = document("pump");
        v.put("flow_m3_per_h", d.flow * 3600)
            .put("operating_point", curve.has_value())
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
        {"flow", text::fixed(d.flow * 3600, 0) + " m3 an hour" +
                     (curve ? std::string(", where the pump's curve meets the pipe's") : "")},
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

namespace {

// hours from the start of a run as the time of day, as 06:40
std::string clock(double hours) {
    int minutes = static_cast<int>(std::lround(std::fmod(hours, 24.0) * 60));
    if (minutes == 0 && hours > 0) {
        minutes = 24 * 60;
    }
    std::string hh = std::to_string(minutes / 60);
    std::string mm = std::to_string(minutes % 60);
    return (hh.size() < 2 ? "0" : "") + hh + ":" + (mm.size() < 2 ? "0" : "") + mm;
}

}  // namespace

int tide_command(Args& args, Streams& io) {
    auto m2 = args.quantity("m2", units::Kind::length);
    double s2 = args.quantity("s2", units::Kind::length).value_or(0);
    double k1 = args.quantity("k1", units::Kind::length).value_or(0);
    double o1 = args.quantity("o1", units::Kind::length).value_or(0);
    double mean = args.quantity("mean", units::Kind::length).value_or(0);
    auto sill = args.quantity("sill", units::Kind::length);
    auto pond = args.quantity("pond", units::Kind::length);
    auto gate = args.quantity("gate", units::Kind::area);
    auto need = args.quantity("need", units::Kind::volume);
    double days = args.number("days").value_or(29.53);
    auto climate_path = args.option("climate");
    auto day = args.whole("day", 1, 3660);
    auto drawing = args.option("svg");
    bool as_json = args.flag("json");
    std::vector<std::string> words = args.finish(0, 1);
    tide::Tide t;
    double held = 0;
    if (!words.empty()) {
        works::Works w = works::load(words[0]);
        if (!w.gate) {
            throw InputError(words[0] + " gives no tidal gate: tide, sill and gate in [works]");
        }
        if (m2 || sill) {
            throw UsageError("a works file gives the tide and the sill");
        }
        t = tide::of(w.sea.value_or(0), w.gate->tide);
        sill = w.gate->sill;
        held = pond.value_or(check::intake_level(w));
        gate = gate.value_or(w.gate->area);
        if (!need) {
            need = capacity::of(w, works_climate(w, climate_path)).seawater / 365;
        }
    } else {
        if (!m2 || !sill) {
            throw UsageError("give the tide's --m2 amplitude and the gate's --sill, or a works");
        }
        if (!gate && !need) {
            throw UsageError("give a --gate's opening or the seawater a day you --need");
        }
        t = tide::of(mean, *m2, s2, k1, o1);
        held = pond.value_or(*sill);
    }
    mean = t.mean;
    json::Value v = document("tide");
    v.put("mean_m", mean).put("sill_m", *sill).put("pond_m", held).put("days", days);
    std::vector<std::pair<std::string, std::string>> rows;
    std::string parts;
    for (const tide::Constituent& c : t.parts) {
        parts += (parts.empty() ? "" : ", ") + c.name + " " + text::fixed(c.amplitude, 2) + " m";
        v.put(c.name + "_m", c.amplitude);
    }
    rows.emplace_back("tide", parts + " about " + text::fixed(mean, 2) + " m");
    rows.emplace_back("gate", "sill at " + text::fixed(*sill, 2) + " m, intake held at " +
                                  text::fixed(held, 2) + " m");
    bool short_of = false;
    if (gate) {
        tide::Intake r = tide::intake(t, *sill, held, *gate, days);
        v.put("gate_m2", *gate)
            .put("hours_open_mean", r.hours_mean)
            .put("hours_open_least", r.hours_least)
            .put("hours_open_most", r.hours_most)
            .put("volume_mean_m3", r.volume_mean)
            .put("volume_least_m3", r.volume_least)
            .put("volume_most_m3", r.volume_most)
            .put("highest_m", r.highest)
            .put("lowest_m", r.lowest);
        rows.emplace_back("sea", "from " + text::fixed(r.lowest, 2) + " to " +
                                     text::fixed(r.highest, 2) + " m over " +
                                     std::to_string(r.days) + " days");
        rows.emplace_back("hours open", text::fixed(r.hours_mean, 1) + " a day, " +
                                            text::fixed(r.hours_least, 1) + " at neaps, " +
                                            text::fixed(r.hours_most, 1) + " at springs");
        rows.emplace_back("let in", text::fixed(r.volume_mean, 0) + " m3 a day through " +
                                        text::fixed(*gate, 2) + " m2, " +
                                        text::fixed(r.volume_least, 0) + " on the least day");
        short_of = need && r.volume_least < *need;
        if (day) {
            json::Value spells = json::Value::array();
            std::string told;
            for (const tide::Window& s : tide::windows(t, *sill, held, *gate, *day - 1)) {
                json::Value one = json::Value::object();
                one.put("opens_h", s.opens).put("closes_h", s.closes).put("volume_m3", s.volume);
                spells.add(one);
                told += (told.empty() ? "" : ", ") + clock(s.opens) + " to " + clock(s.closes);
            }
            v.put("day", *day).put("open", spells);
            rows.emplace_back("on day " + std::to_string(*day),
                              told.empty() ? std::string("shut all day") : "open " + told);
        }
        if (drawing) {
            svg::Chart chart;
            chart.title = "the tide at the intake gate";
            chart.x_label = "hours";
            chart.y_label = "m above the datum";
            svg::Series sea{"the sea", {}, {}, svg::colour(0)};
            for (int m = 0; m <= 72 * 4; ++m) {
                sea.x.push_back(m / 4.0);
                sea.y.push_back(t.at(m / 4.0));
            }
            chart.series = {sea};
            chart.levels = {{*sill, "the sill"}};
            if (held > *sill) {
                chart.levels.push_back({held, "the intake"});
            }
            save(*drawing, chart.str());
        }
    }
    if (need) {
        double area = tide::gate_for(t, *sill, held, *need, days);
        v.put("need_m3", *need).put("gate_needed_m2", area);
        if (!gate) {
            v.put("gate_m2", area);
        }
        rows.emplace_back("to let in", text::fixed(*need, 0) + " m3 every day, an opening of " +
                                           text::fixed(area, 2) + " m2");
        if (short_of) {
            rows.emplace_back("short", "the gate lets in too little on the neap days");
        }
        v.put("short", short_of);
    }
    if (as_json) {
        io.out << v.str();
    } else {
        facts(io.out, rows);
    }
    return short_of ? findings : ok;
}

}  // namespace bl::cli
