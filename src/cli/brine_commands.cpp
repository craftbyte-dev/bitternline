#include <string>

#include "bitternline/brine.hpp"
#include "bitternline/cli.hpp"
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
    std::vector<std::string> words = args.finish(1, 1);
    double s = strength_word(words[0], "the strength");
    double g = brine::gravity20(s);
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
