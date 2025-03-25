#include <optional>
#include <string>

#include "bitternline/bittern.hpp"
#include "bitternline/brine.hpp"
#include "bitternline/capacity.hpp"
#include "bitternline/cli.hpp"
#include "bitternline/error.hpp"
#include "bitternline/grade.hpp"
#include "bitternline/harvest.hpp"
#include "bitternline/iodize.hpp"
#include "bitternline/purity.hpp"
#include "bitternline/text.hpp"
#include "bitternline/units.hpp"
#include "bitternline/wash.hpp"
#include "bitternline/works.hpp"
#include "commands.hpp"

namespace bl::cli {

int purity_command(Args& args, Streams& io) {
    purity::Options o;
    double from = 25.7;
    double to = 29;
    if (auto w = args.option("crystallize")) {
        std::tie(from, to) = window(*w);
    }
    if (auto p = args.number("porosity")) {
        o.porosity = *p;
    }
    o.retained = percent(args, "retained", o.retained);
    o.insoluble = percent(args, "insoluble", o.insoluble);
    o.celsius = args.quantity("at", units::Kind::temperature).value_or(25);
    bool as_json = args.flag("json");
    args.finish(0, 0);
    purity::Salt s = purity::of_crust(from, to, o);
    if (as_json) {
        json::Value v = document("purity");
        v.put("from_baume", from)
            .put("to_baume", to)
            .put("sodium_chloride_percent", 100 * s.sodium_chloride)
            .put("calcium_percent", 100 * s.calcium)
            .put("magnesium_percent", 100 * s.magnesium)
            .put("sulphate_percent", 100 * s.sulphate)
            .put("potassium_percent", 100 * s.potassium)
            .put("insoluble_percent", 100 * s.insoluble)
            .put("held_brine_percent", 100 * s.held_brine);
        io.out << v.str();
        return ok;
    }
    io.out << "salt from a crystallizer worked from " << text::fixed(from, 1) << " to "
           << text::fixed(to, 1) << " Be, dried as lifted\n\n";
    auto pc = [](double share, int places) { return text::fixed(100 * share, places) + " %"; };
    facts(io.out, {
                      {"sodium chloride", pc(s.sodium_chloride, 2)},
                      {"calcium", pc(s.calcium, 3)},
                      {"magnesium", pc(s.magnesium, 3)},
                      {"sulphate", pc(s.sulphate, 3)},
                      {"potassium", pc(s.potassium, 3)},
                      {"insoluble", pc(s.insoluble, 3)},
                      {"bittern held", pc(s.held_brine, 1) + " of the crust as lifted"},
                  });
    return ok;
}

int wash_command(Args& args, Streams& io) {
    double from = 25.7;
    double to = 29;
    if (auto w = args.option("crystallize")) {
        std::tie(from, to) = window(*w);
    }
    wash::Options o;
    if (auto l = args.option("liquor")) {
        auto liquor = wash::liquor_named(*l);
        if (!liquor) {
            throw UsageError("--liquor is brine, seawater or fresh, not " + *l);
        }
        o.liquor = *liquor;
    }
    o.ratio = args.number("ratio").value_or(o.ratio);
    o.efficiency = percent(args, "efficiency", o.efficiency);
    o.fines = percent(args, "fines", o.fines);
    bool as_json = args.flag("json");
    args.finish(0, 0);
    purity::Salt raw = purity::of_crust(from, to);
    wash::Washed w = wash::wash(raw, o);
    auto put = [](json::Value& v, const purity::Salt& s) {
        v.put("sodium_chloride_percent", 100 * s.sodium_chloride)
            .put("calcium_percent", 100 * s.calcium)
            .put("magnesium_percent", 100 * s.magnesium)
            .put("sulphate_percent", 100 * s.sulphate)
            .put("potassium_percent", 100 * s.potassium);
    };
    if (as_json) {
        json::Value v = document("wash");
        json::Value before = json::Value::object();
        json::Value after = json::Value::object();
        put(before, raw);
        put(after, w.salt);
        v.put("raw", before)
            .put("washed", after)
            .put("dissolved_kg_per_t", w.dissolved)
            .put("liquor_m3_per_t", w.liquor);
        io.out << v.str();
        return ok;
    }
    text::Table t({"", "raw %", "washed %"});
    auto row = [&](const char* name, double a, double b, int places) {
        t.row({name, text::fixed(100 * a, places), text::fixed(100 * b, places)});
    };
    row("sodium chloride", raw.sodium_chloride, w.salt.sodium_chloride, 2);
    row("calcium", raw.calcium, w.salt.calcium, 3);
    row("magnesium", raw.magnesium, w.salt.magnesium, 3);
    row("sulphate", raw.sulphate, w.salt.sulphate, 3);
    row("potassium", raw.potassium, w.salt.potassium, 3);
    io.out << t.str() << "\n";
    facts(io.out, {
                      {"liquor", text::fixed(w.liquor, 2) + " m3 a tonne"},
                      {"salt dissolved", text::fixed(w.dissolved, 0) + " kg a tonne"},
                  });
    return ok;
}

int bittern_command(Args& args, Streams& io) {
    auto volume = args.quantity("volume", units::Kind::volume);
    auto to = args.number("to");
    double at = args.quantity("at", units::Kind::temperature).value_or(25);
    bool as_json = args.flag("json");
    std::vector<std::string> words = args.finish(0, 1);
    double from = 29;
    if (!words.empty()) {
        from = brine::baume(brine::gravity20(strength_word(words[0], "the strength")));
    }
    bittern::Contents c = bittern::of(from, at);
    std::optional<bittern::Further> f;
    if (to) {
        f = bittern::evaporate(from, *to, at);
    }
    double v = volume.value_or(0);
    if (as_json) {
        json::Value doc = document("bittern");
        doc.put("baume", from)
            .put("magnesium_kg_per_m3", c.magnesium)
            .put("potassium_kg_per_m3", c.potassium)
            .put("sulphate_kg_per_m3", c.sulphate)
            .put("bromide_kg_per_m3", c.bromide)
            .put("sodium_chloride_kg_per_m3", c.sodium_chloride)
            .put("magnesium_chloride_kg_per_m3", c.magnesium_chloride)
            .put("magnesium_sulphate_kg_per_m3", c.magnesium_sulphate)
            .put("potassium_chloride_kg_per_m3", c.potassium_chloride);
        if (volume) {
            doc.put("volume_m3", v);
        }
        if (f) {
            doc.put("to_baume", *to)
                .put("left_m3_per_m3", f->left)
                .put("laid", deposit_json(f->laid));
        }
        io.out << doc.str();
        return ok;
    }
    std::vector<std::string> heading{"", "kg/m3"};
    if (volume) {
        heading.emplace_back("t a year");
    }
    text::Table t(heading);
    auto row = [&](const std::string& name, double kg_m3) {
        std::vector<std::string> cells{name, text::fixed(kg_m3, 2)};
        if (volume) {
            cells.push_back(text::fixed(kg_m3 * v / 1000, 0));
        }
        t.row(cells);
    };
    row("magnesium", c.magnesium);
    row("potassium", c.potassium);
    row("sulphate", c.sulphate);
    row("bromide", c.bromide);
    row("sodium chloride", c.sodium_chloride);
    row("as magnesium chloride", c.magnesium_chloride);
    row("as magnesium sulphate", c.magnesium_sulphate);
    row("as potassium chloride", c.potassium_chloride);
    io.out << "bittern at " << text::fixed(from, 1) << " Be";
    if (volume) {
        io.out << ", " << text::fixed(v, 0) << " m3 a year";
    }
    io.out << "\n\n" << t.str();
    if (f) {
        io.out << "\nevaporated on to " << text::fixed(*to, 1) << " Be, a cubic metre leaves "
               << text::fixed(f->left, 3) << " m3 and lays down\n\n";
        text::Table laid({"mineral", "kg/m3"});
        for (std::size_t k = 0; k < mineral_count; ++k) {
            if (f->laid[k] > 0) {
                auto m = static_cast<Mineral>(k);
                laid.row({std::string(name(m)), text::fixed(kg(f->laid, m), 2)});
            }
        }
        io.out << laid.str();
    }
    return ok;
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
int grade_command(Args& args, Streams& io) {
    double from = 25.7;
    double to = 29;
    if (auto w = args.option("crystallize")) {
        std::tie(from, to) = window(*w);
    }
    purity::Options po;
    po.retained = percent(args, "retained", po.retained);
    auto washed_in = args.option("wash");
    bool as_json = args.flag("json");
    args.finish(0, 0);
    purity::Salt s = purity::of_crust(from, to, po);
    if (washed_in) {
        auto liquor = wash::liquor_named(*washed_in);
        if (!liquor) {
            throw UsageError("--wash is brine, seawater or fresh, not " + *washed_in);
        }
        wash::Options wo;
        wo.liquor = *liquor;
        s = wash::wash(s, wo).salt;
    }
    int met = 0;
    json::Value list = json::Value::array();
    text::Table t({"grade", "meets", "short of it by"});
    for (const grade::Grade& g : grade::all()) {
        std::vector<std::string> why = grade::short_of(s, g);
        std::string joined;
        for (const std::string& w : why) {
            joined += (joined.empty() ? "" : "; ") + w;
        }
        met += why.empty() ? 1 : 0;
        t.row({std::string(g.name), why.empty() ? "yes" : "no", joined});
        json::Value r = json::Value::object();
        json::Value reasons = json::Value::array();
        for (const std::string& w : why) {
            reasons.add(w);
        }
        r.put("grade", std::string(g.name)).put("meets", why.empty()).put("short_of", reasons);
        list.add(r);
    }
    if (as_json) {
        json::Value v = document("grade");
        v.put("sodium_chloride_percent", 100 * s.sodium_chloride)
            .put("washed", washed_in ? *washed_in : std::string("no"))
            .put("grades", list);
        io.out << v.str();
        return met ? ok : findings;
    }
    io.out << "salt of " << text::fixed(100 * s.sodium_chloride, 2) << " per cent sodium chloride"
           << (washed_in ? ", washed in " + *washed_in : std::string(", unwashed")) << "\n\n"
           << t.str();
    return met ? ok : findings;
}

int iodize_command(Args& args, Streams& io) {
    auto ppm = args.number("iodine");
    iodize::Form form = iodize::Form::iodate;
    if (auto f = args.option("form")) {
        auto named = iodize::form_named(*f);
        if (!named) {
            throw UsageError("--form is KIO3 or KI, not " + *f);
        }
        form = *named;
    }
    double strength = percent(args, "solution", 0.05);
    double rate = args.number("rate").value_or(10);
    double hours = args.number("hours").value_or(16);
    std::optional<double> loss;
    if (auto l = args.number("loss")) {
        if (!(*l >= 0 && *l < 100)) {
            throw UsageError("--loss is a percentage from 0 up to 100");
        }
        loss = *l / 100;
    }
    bool as_json = args.flag("json");
    args.finish(0, 0);
    if (!ppm) {
        throw UsageError("give the --iodine wanted at the table, in parts per million");
    }
    iodize::Dose d = iodize::plan(*ppm, form, strength, rate, hours, loss);
    std::string compound = form == iodize::Form::iodate ? "potassium iodate" : "potassium iodide";
    if (as_json) {
        json::Value v = document("iodize");
        v.put("iodine_ppm", *ppm)
            .put("form", form == iodize::Form::iodate ? "KIO3" : "KI")
            .put("compound_g_per_t", 1000 * d.compound)
            .put("solution_l_per_t", d.solution)
            .put("solution_l_per_h", d.litres_an_hour)
            .put("compound_kg_per_day", d.compound_a_day);
        io.out << v.str();
        return ok;
    }
    facts(io.out,
          {
              {"compound", text::fixed(1000 * d.compound, 1) + " g of " + compound + " a tonne"},
              {"solution", text::fixed(d.solution, 2) + " L a tonne at " +
                               text::fixed(100 * strength, 1) + " per cent"},
              {"dosing pump", text::fixed(d.litres_an_hour, 1) + " L an hour at " +
                                  text::fixed(rate, 1) + " t an hour"},
              {"a day", text::fixed(d.compound_a_day, 2) + " kg of " + compound + " in " +
                            text::fixed(hours, 0) + " hours"},
          });
    return ok;
}

}  // namespace bl::cli
