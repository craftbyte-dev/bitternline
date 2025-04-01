#include <initializer_list>
#include <string>

#include "bitternline/cli.hpp"
#include "bitternline/minerals.hpp"
#include "bitternline/simulate.hpp"
#include "bitternline/text.hpp"
#include "commands.hpp"

namespace bl::cli {
namespace {

constexpr auto na = static_cast<std::size_t>(Ion::Na);
constexpr auto halite = static_cast<std::size_t>(Mineral::halite);

// tonnes of sodium chloride in moles of sodium
double tonnes(double moles) {
    return moles * molar_mass(Mineral::halite) / 1e6;
}

double held_brine(const std::vector<simulate::Pond>& ponds) {
    double m3 = 0;
    for (const simulate::Pond& p : ponds) {
        m3 += p.volume(25);
    }
    return m3;
}

double sodium_in_brine(const std::vector<simulate::Pond>& ponds) {
    double moles = 0;
    for (const simulate::Pond& p : ponds) {
        moles += p.brine.moles(Ion::Na);
    }
    return moles;
}

// the salt on the floors of the ponds of some stages
double halite_on(const std::vector<simulate::Pond>& ponds,
                 std::initializer_list<works::Stage> stages) {
    double moles = 0;
    for (const simulate::Pond& p : ponds) {
        for (works::Stage s : stages) {
            if (p.pond->stage == s) {
                moles += p.floor[halite];
            }
        }
    }
    return moles;
}

}  // namespace

int budget_command(Args& args, Streams& io) {
    auto climate_path = args.option("climate");
    bool as_json = args.flag("json");
    std::vector<std::string> words = args.finish(1, 1);
    works::Works w = works::load(words[0]);
    climate::Climate c = works_climate(w, climate_path);
    simulate::Options o;
    o.years = 1;
    simulate::Result r = simulate::run(w, c, o);
    simulate::Month y = r.year();

    double stored = held_brine(r.ponds) - held_brine(r.start);
    double water_in = y.intake + y.rain;
    double water_out = y.evaporated + y.seeped + y.bittern + stored;
    double salt_in = tonnes(r.taken_in[na]);
    double salt_out = tonnes(r.let_out[na]);
    using works::Stage;
    auto laid = [&](std::initializer_list<Stage> stages) {
        return tonnes(halite_on(r.ponds, stages) - halite_on(r.start, stages));
    };
    double crop = laid({Stage::crystallizer});
    double stray = laid({Stage::intake, Stage::concentrator});
    double after = laid({Stage::bittern});
    double dissolved = tonnes(sodium_in_brine(r.ponds) - sodium_in_brine(r.start));
    double salt_gap = salt_in - salt_out - crop - stray - after - dissolved;

    if (as_json) {
        json::Value v = document("budget");
        json::Value water = json::Value::object();
        water.put("intake_m3", y.intake)
            .put("rain_m3", y.rain)
            .put("evaporated_m3", y.evaporated)
            .put("seeped_m3", y.seeped)
            .put("bittern_m3", y.bittern)
            .put("stored_m3", stored)
            .put("unclosed_m3", water_in - water_out);
        json::Value salt = json::Value::object();
        salt.put("taken_in_t", salt_in)
            .put("let_out_t", salt_out)
            .put("crop_t", crop)
            .put("stray_t", stray)
            .put("bittern_ponds_t", after)
            .put("into_brine_t", dissolved)
            .put("unclosed_t", salt_gap);
        v.put("works", w.name).put("water", water).put("sodium_chloride", salt);
        io.out << v.str();
        return ok;
    }
    text::Table water({"water", "in m3", "out m3"});
    water.row({"seawater taken in", text::fixed(y.intake, 0), ""});
    water.row({"rain", text::fixed(y.rain, 0), ""});
    water.row({"evaporated", "", text::fixed(y.evaporated, 0)});
    water.row({"seeped", "", text::fixed(y.seeped, 0)});
    water.row({"bittern let out", "", text::fixed(y.bittern, 0)});
    water.row({"more brine held", "", text::fixed(stored, 0)});
    water.row({"total", text::fixed(water_in, 0), text::fixed(water_out, 0)});
    text::Table salt({"sodium chloride", "t"});
    salt.row({"taken in with the seawater", text::fixed(salt_in, 0)});
    salt.row({"let out in bittern and seepage", text::fixed(salt_out, 0)});
    salt.row({"laid in the crystallizers", text::fixed(crop, 0)});
    salt.row({"laid before them", text::fixed(stray, 0)});
    salt.row({"laid in the bittern ponds", text::fixed(after, 0)});
    salt.row({"more held in the brine", text::fixed(dissolved, 0)});
    io.out << (w.name.empty() ? words[0] : w.name) << ", a year from ponds full of their brine\n\n"
           << water.str() << "\n"
           << salt.str() << "\n";
    facts(io.out, {
                      {"water unclosed", text::fixed(water_in - water_out, 0) +
                                             " m3, from the brine's density at its temperature"},
                      {"salt unclosed", text::fixed(salt_gap, 3) + " t"},
                  });
    return ok;
}

}  // namespace bl::cli
