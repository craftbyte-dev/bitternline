#include <string>

#include "bitternline/activity.hpp"
#include "bitternline/bittern.hpp"
#include "bitternline/brine.hpp"
#include "bitternline/cli.hpp"
#include "bitternline/error.hpp"
#include "bitternline/mixing.hpp"
#include "bitternline/purity.hpp"
#include "bitternline/seepage.hpp"
#include "bitternline/text.hpp"
#include "bitternline/units.hpp"
#include "bitternline/wash.hpp"
#include "commands.hpp"

namespace bl::cli {
namespace {

brine::Scale scale_option(Args& args) {
    std::string word = args.option("scale").value_or("american");
    if (word == "american") {
        return brine::Scale::american;
    }
    if (word == "rational") {
        return brine::Scale::rational;
    }
    throw UsageError("--scale is american or rational, not " + word);
}

}  // namespace

int convert_command(Args& args, Streams& io) {
    double at = args.quantity("at", units::Kind::temperature).value_or(20);
    brine::Scale scale = scale_option(args);
    bool as_json = args.flag("json");
    std::vector<std::string> words = args.finish(1, 1);
    double s = strength_word(words[0], "the strength");
    double g = brine::gravity20(s);
    if (as_json) {
        json::Value v = document("strength");
        v.put("baume", brine::baume(g, scale))
            .put("scale", scale == brine::Scale::american ? "american" : "rational")
            .put("gravity_20c", g)
            .put("salinity_g_per_kg", s)
            .put("temperature_c", at)
            .put("grams_per_litre", brine::grams_per_litre(s, at))
            .put("density_kg_per_m3", brine::density(s, at));
        io.out << v.str();
        return ok;
    }
    std::string where = " at " + text::fixed(at, 0) + " C";
    facts(io.out, {
                      {"strength", text::fixed(brine::baume(g, scale), 2) + " Be" +
                                       (scale == brine::Scale::rational ? " (rational)" : "")},
                      {"specific gravity", text::fixed(g, 4) + " at 20 C"},
                      {"salinity", text::fixed(s, 1) + " g/kg"},
                      {"in a litre", text::fixed(brine::grams_per_litre(s, at), 1) + " g" + where},
                      {"density", text::fixed(brine::density(s, at), 1) + " kg/m3" + where},
                  });
    return ok;
}

int activity_command(Args& args, Streams& io) {
    double at = args.quantity("at", units::Kind::temperature).value_or(25);
    auto humidity = args.number("humidity");
    bool as_json = args.flag("json");
    std::vector<std::string> words = args.finish(0, 1);
    if (humidity && !(*humidity >= 0 && *humidity < 100)) {
        throw UsageError("--humidity is a relative humidity in per cent, from 0 up to 100");
    }
    double s = words.empty() ? brine::seawater_salinity : strength_word(words[0], "the strength");
    Brine b = brine_at(s, at);
    double aw = activity::water_activity(b);
    double fresh = activity::saturation_pressure(at);
    if (as_json) {
        json::Value v = document("activity");
        v.put("baume", brine::baume(brine::gravity20(b.salinity())))
            .put("temperature_c", at)
            .put("water_activity", aw)
            .put("osmotic_coefficient", activity::osmotic_coefficient(b))
            .put("vapour_pressure_kpa", activity::vapour_pressure(b, at))
            .put("fresh_water_vapour_pressure_kpa", fresh);
        if (humidity) {
            v.put("humidity_percent", *humidity)
                .put("evaporation_ratio", activity::evaporation_ratio(b, *humidity / 100));
        }
        io.out << v.str();
        return ok;
    }
    std::vector<std::pair<std::string, std::string>> rows{
        {"strength", brine::show_strength(b.salinity())},
        {"water activity", text::fixed(aw, 3)},
        {"osmotic coefficient", text::fixed(activity::osmotic_coefficient(b), 3)},
        {"vapour pressure", text::fixed(activity::vapour_pressure(b, at), 3) + " kPa at " +
                                text::fixed(at, 0) + " C, fresh water " + text::fixed(fresh, 3)},
        {"stops drying", "in air at " + text::fixed(100 * aw, 0) + " per cent humidity"},
    };
    if (humidity) {
        double r = activity::evaporation_ratio(b, *humidity / 100);
        rows.emplace_back("in that air", r > 0 ? "dries at " + text::fixed(100 * r, 0) +
                                                     " per cent of fresh water's rate"
                                               : "takes water from the air");
    }
    facts(io.out, rows);
    return ok;
}

int composition_command(Args& args, Streams& io) {
    double at = args.quantity("at", units::Kind::temperature).value_or(25);
    bool as_json = args.flag("json");
    std::vector<std::string> words = args.finish(0, 1);
    double s = words.empty() ? brine::seawater_salinity : strength_word(words[0], "the strength");
    Brine b = brine_at(s, at);
    double g = brine::gravity20(b.salinity());
    if (as_json) {
        json::Value v = document("composition");
        v.put("baume", brine::baume(g))
            .put("salinity_g_per_kg", b.salinity())
            .put("concentration", b.concentration())
            .put("ionic_strength_mol_per_kg", b.ionic_strength())
            .put("ions", ions_json(b));
        io.out << v.str();
        return ok;
    }
    facts(io.out, {
                      {"strength", brine::show_strength(b.salinity())},
                      {"seawater", text::fixed(b.concentration(), 2) + " times"},
                      {"ionic strength", text::fixed(b.ionic_strength(), 3) + " mol/kg"},
                  });
    io.out << "\n";
    text::Table t({"ion", "g/kg", "mol/kg water", "of the salts %"});
    for (std::size_t i = 0; i < ion_count; ++i) {
        auto ion = static_cast<Ion>(i);
        double grams = b.moles(ion) * molar_mass(ion) / b.mass();
        t.row({std::string(symbol(ion)), text::fixed(grams, 3), text::fixed(b.molality(ion), 4),
               text::fixed(100 * grams / b.salinity(), 2)});
    }
    io.out << t.str();
    return ok;
}

int correct_command(Args& args, Streams& io) {
    auto at = args.quantity("at", units::Kind::temperature);
    brine::Hydrometer h;
    if (auto r = args.quantity("reference", units::Kind::temperature)) {
        h.reference = *r;
    }
    if (auto glass = args.number("glass")) {
        if (!(*glass >= 0 && *glass < 1e-4)) {
            throw UsageError("--glass is the glass's expansion per kelvin, under 0.0001");
        }
        h.glass = *glass;
    }
    std::vector<std::string> words = args.finish(1, 1);
    if (!at) {
        throw UsageError("give the brine's temperature with --at");
    }
    // the reading is what the hydrometer showed, so it is taken as a gravity on the scale itself
    double shown = 0;
    try {
        shown = brine::parse_reading(words[0]);
    } catch (const InputError& e) {
        throw UsageError("the reading: " + e.detail());
    }
    brine::Reading r = brine::correct(shown, *at, h);
    std::string ref = " at " + text::fixed(h.reference, 1) + " C";
    facts(io.out,
          {
              {"read", text::fixed(brine::baume(shown), 2) + " Be (" + text::fixed(shown, 4) +
                           " sg) at " + text::fixed(*at, 1) + " C"},
              {"corrected", text::fixed(brine::baume(r.gravity), 2) + " Be (" +
                                text::fixed(r.gravity, 4) + " sg)" + ref},
              {"correction", text::fixed(brine::baume(r.gravity) - brine::baume(shown), 2) + " Be"},
              {"salinity", text::fixed(r.salinity, 1) + " g/kg"},
              {"density", text::fixed(r.density, 1) + " kg/m3 where read"},
          });
    return ok;
}

int seepage_command(Args& args, Streams& io) {
    auto k = args.number("conductivity");
    auto liner = args.quantity("liner", units::Kind::length);
    double depth = args.quantity("depth", units::Kind::length).value_or(0.4);
    auto strength = args.option("strength");
    auto area = args.quantity("area", units::Kind::area);
    double at = args.quantity("at", units::Kind::temperature).value_or(25);
    bool as_json = args.flag("json");
    args.finish(0, 0);
    if (!k || !liner) {
        throw UsageError("give the clay's --conductivity in m/s and the --liner's thickness");
    }
    double s = strength ? strength_word(*strength, "--strength") : brine::seawater_salinity;
    double r = seepage::rate({*k, *liner}, depth, s, at);
    constexpr double year = 365.25;
    if (as_json) {
        json::Value v = document("seepage");
        v.put("conductivity_m_per_s", *k)
            .put("liner_m", *liner)
            .put("depth_m", depth)
            .put("salinity_g_per_kg", s)
            .put("temperature_c", at)
            .put("mm_per_day", 1000 * r)
            .put("mm_per_year", 1000 * r * year);
        if (area) {
            v.put("area_ha", *area / 1e4)
                .put("brine_m3_per_year", r * *area * year)
                .put("salt_t_per_year", seepage::salt_lost(r, *area, s, at) * year / 1000);
        }
        io.out << v.str();
        return ok;
    }
    std::vector<std::pair<std::string, std::string>> rows{
        {"brine", brine::show_strength(s) + " at " + text::fixed(at, 0) + " C"},
        {"viscosity", text::fixed(seepage::relative_viscosity(s), 2) + " times fresh water's"},
        {"leak",
         text::fixed(1000 * r, 2) + " mm a day, " + text::fixed(1000 * r * year, 0) + " mm a year"},
    };
    if (area) {
        rows.emplace_back("from " + text::fixed(*area / 1e4, 1) + " ha",
                          text::fixed(r * *area * year, 0) + " m3 of brine and " +
                              text::fixed(seepage::salt_lost(r, *area, s, at) * year / 1000, 0) +
                              " t of salts a year");
    }
    facts(io.out, rows);
    return ok;
}

int mix_command(Args& args, Streams& io) {
    double at = args.quantity("at", units::Kind::temperature).value_or(25);
    bool as_json = args.flag("json");
    std::vector<std::string> words = args.finish(1, 64);
    std::vector<mixing::Parcel> parcels;
    for (const std::string& w : words) {
        auto colon = w.find(':');
        if (colon == std::string::npos) {
            throw UsageError("a parcel is written STRENGTH:VOLUME, as 26:100, not " + w);
        }
        double s = strength_word(w.substr(0, colon), "a parcel's strength");
        double v = 0;
        try {
            v = units::parse(w.substr(colon + 1), units::Kind::volume);
        } catch (const InputError& e) {
            throw UsageError("a parcel's volume: " + e.detail());
        }
        parcels.push_back({s, v});
    }
    mixing::Mixed m = mixing::mix(parcels, at);
    double laid = deposit_mass(m.laid);
    if (as_json) {
        json::Value v = document("mixture");
        v.put("baume", m.baume)
            .put("salinity_g_per_kg", m.brine.salinity())
            .put("volume_m3", m.volume)
            .put("laid", deposit_json(m.laid));
        io.out << v.str();
        return ok;
    }
    text::Table t({"parcel", "strength Be", "volume m3"});
    double total = 0;
    for (std::size_t i = 0; i < parcels.size(); ++i) {
        total += parcels[i].volume;
        t.row({std::to_string(i + 1),
               text::fixed(brine::baume(brine::gravity20(parcels[i].salinity)), 1),
               text::fixed(parcels[i].volume, 1)});
    }
    io.out << t.str() << "\n";
    std::vector<std::pair<std::string, std::string>> rows{
        {"mixture", brine::show_strength(m.brine.salinity())},
        {"volume", text::fixed(m.volume, 1) + " m3 from " + text::fixed(total, 1) + " m3 poured"},
    };
    for (std::size_t k = 0; k < mineral_count; ++k) {
        auto mineral = static_cast<Mineral>(k);
        if (m.laid[k] > 0) {
            rows.emplace_back(std::string(name(mineral)),
                              text::fixed(kg(m.laid, mineral), 1) + " kg laid down");
        }
    }
    if (laid == 0) {
        rows.emplace_back("laid down", "nothing");
    }
    facts(io.out, rows);
    return ok;
}

int rain_command(Args& args, Streams& io) {
    auto depth = args.quantity("depth", units::Kind::length);
    auto rain = args.quantity("rain", units::Kind::depth);
    double crust = args.quantity("crust", units::Kind::length).value_or(0);
    double at = args.quantity("at", units::Kind::temperature).value_or(25);
    bool as_json = args.flag("json");
    std::vector<std::string> words = args.finish(1, 1);
    if (!depth || !rain) {
        throw UsageError("give the brine's --depth and the --rain that falls on it");
    }
    double s = strength_word(words[0], "the strength");
    mixing::Rained r = mixing::rain_on(s, *depth, *rain, crust, at);
    if (as_json) {
        json::Value v = document("rain");
        v.put("baume_before", r.baume_before)
            .put("baume_after", r.baume_after)
            .put("depth_m", r.depth)
            .put("dissolved_kg_per_m2", r.dissolved)
            .put("crust_m", r.crust);
        io.out << v.str();
        return ok;
    }
    std::vector<std::pair<std::string, std::string>> rows{
        {"before",
         text::fixed(r.baume_before, 2) + " Be, " + text::fixed(*depth * 100, 1) + " cm deep"},
        {"rain", text::fixed(*rain * 1000, 1) + " mm"},
        {"after",
         text::fixed(r.baume_after, 2) + " Be, " + text::fixed(r.depth * 100, 1) + " cm deep"},
    };
    if (crust > 0) {
        rows.emplace_back("salt taken back", text::fixed(r.dissolved, 1) + " kg a square metre");
        rows.emplace_back("crust left",
                          text::fixed(r.crust * 100, 2) + " cm of " + text::fixed(crust * 100, 2));
    }
    facts(io.out, rows);
    return ok;
}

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

}  // namespace bl::cli
