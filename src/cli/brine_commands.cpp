#include <string>

#include "bitternline/brine.hpp"
#include "bitternline/cli.hpp"
#include "bitternline/path.hpp"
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

int composition_command(Args& args, Streams& io) {
    double at = args.quantity("at", units::Kind::temperature).value_or(25);
    bool as_json = args.flag("json");
    std::vector<std::string> words = args.finish(0, 1);
    double s = words.empty() ? brine::seawater_salinity : strength_word(words[0], "the strength");
    // weaker than seawater is seawater thinned; stronger is seawater evaporated, its crystals gone
    Brine b = Brine::seawater(std::min(s, brine::seawater_salinity));
    if (s > brine::seawater_salinity) {
        b = path::evaporate({brine::baume(brine::gravity20(s))}, {at, brine::seawater_salinity})
                .back()
                .brine;
    }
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
    std::string word = words[0];
    auto number = text::number(word);
    double shown = 0;
    if (number) {
        shown = brine::gravity_from_baume(*number);
    } else if (word.size() > 2 && text::lower(word.substr(word.size() - 2)) == "be") {
        auto be = text::number(word.substr(0, word.size() - 2));
        if (!be) {
            throw UsageError("the reading: " + word + " is not degrees Baume");
        }
        shown = brine::gravity_from_baume(*be);
    } else if (word.size() > 2 && text::lower(word.substr(word.size() - 2)) == "sg") {
        auto sg = text::number(word.substr(0, word.size() - 2));
        if (!sg) {
            throw UsageError("the reading: " + word + " is not a specific gravity");
        }
        shown = *sg;
    } else {
        throw UsageError("the reading is degrees Baume or a specific gravity, as 25.2Be or 1.21sg");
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

}  // namespace bl::cli
