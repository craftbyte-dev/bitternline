#include <string>

#include "bitternline/activity.hpp"
#include "bitternline/brine.hpp"
#include "bitternline/cli.hpp"
#include "bitternline/error.hpp"
#include "bitternline/seepage.hpp"
#include "bitternline/text.hpp"
#include "bitternline/units.hpp"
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
    std::vector<std::string> words = args.finish(1, 1, "the strength");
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
    std::vector<std::string> words = args.finish(1, 1, "the reading");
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

int units_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    args.finish(0, 0);
    json::Value list = json::Value::array();
    text::Table t({"kind", "a bare number is", "may be written in"});
    for (units::Kind k : units::kinds) {
        std::string names;
        json::Value spelt = json::Value::array();
        for (const std::string& n : units::spellings(k)) {
            names += (names.empty() ? "" : " ") + n;
            spelt.add(n);
        }
        t.row({units::name(k), units::bare_unit(k), names});
        json::Value r = json::Value::object();
        r.put("kind", std::string(units::name(k)))
            .put("bare", units::bare_unit(k))
            .put("units", spelt);
        list.add(r);
    }
    if (as_json) {
        json::Value v = document("units");
        v.put("kinds", list);
        io.out << v.str();
        return ok;
    }
    io.out << t.str()
           << "\nA brine's strength is written as degrees Baume (25.7 or 25.7Be), a specific "
              "gravity\n(1.215sg), grams in a kilogram (272g/kg or 272ppt), grams in a litre "
              "(330g/L) or a\ndensity (1213kg/m3).\n";
    return ok;
}

}  // namespace bl::cli
