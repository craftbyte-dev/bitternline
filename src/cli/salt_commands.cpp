#include <optional>
#include <string>

#include "bitternline/activity.hpp"
#include "bitternline/bittern.hpp"
#include "bitternline/brine.hpp"
#include "bitternline/byproducts.hpp"
#include "bitternline/capacity.hpp"
#include "bitternline/cli.hpp"
#include "bitternline/date.hpp"
#include "bitternline/error.hpp"
#include "bitternline/harvest.hpp"
#include "bitternline/path.hpp"
#include "bitternline/purity.hpp"
#include "bitternline/season.hpp"
#include "bitternline/simulate.hpp"
#include "bitternline/svg.hpp"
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
            auto near = text::nearest(*l, {"brine", "seawater", "fresh"});
            throw UsageError("--liquor is brine, seawater or fresh, not " + *l +
                             (near ? "; did you mean " + *near + "?" : std::string()));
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

int byproducts_command(Args& args, Streams& io) {
    auto climate_path = args.option("climate");
    bool as_json = args.flag("json");
    bool csv = args.flag("csv");
    std::vector<std::string> words = args.finish(1, 1);
    works::Works w = works::load(words[0]);
    std::vector<byproducts::Product> products = byproducts::of(w, works_climate(w, climate_path));
    if (as_json) {
        json::Value v = document("byproducts");
        json::Value list = json::Value::array();
        for (const byproducts::Product& p : products) {
            json::Value r = json::Value::object();
            r.put("product", p.name).put("tonnes", p.tonnes);
            list.add(r);
        }
        v.put("works", w.name).put("products", list);
        io.out << v.str();
        return ok;
    }
    text::Table t({"product", "t a year"});
    for (const byproducts::Product& p : products) {
        t.row({p.name, text::fixed(p.tonnes, p.tonnes < 10 ? 2 : 0)});
    }
    if (csv) {
        io.out << t.csv();
        return ok;
    }
    io.out << (w.name.empty() ? words[0] : w.name) << " at its capacity, besides its salt\n\n"
           << t.str();
    return ok;
}

}  // namespace bl::cli
