#include <optional>
#include <string>

#include "bitternline/brine.hpp"
#include "bitternline/cli.hpp"
#include "bitternline/error.hpp"
#include "bitternline/mixing.hpp"
#include "bitternline/text.hpp"
#include "bitternline/units.hpp"
#include "commands.hpp"

namespace bl::cli {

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
    std::vector<std::string> words = args.finish(1, 1, "the strength");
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

int outfall_command(Args& args, Streams& io) {
    double excess = args.number("excess").value_or(2);
    auto sea_word = args.option("sea");
    auto volume = args.quantity("volume", units::Kind::volume);
    bool as_json = args.flag("json");
    std::vector<std::string> words = args.finish(0, 1);
    double bittern =
        words.empty() ? brine::from_baume(29) : strength_word(words[0], "the bittern's strength");
    double sea = sea_word ? strength_word(*sea_word, "--sea") : brine::seawater_salinity;
    mixing::Outfall o = mixing::outfall(bittern, excess, sea);
    // by volume, the seawater to mix a cubic metre of bittern into
    double per_m3 = o.dilution * brine::density(bittern, 20) / brine::density(sea, 20);
    if (as_json) {
        json::Value v = document("outfall");
        v.put("bittern_g_per_kg", bittern)
            .put("excess_g_per_kg", excess)
            .put("dilution", o.dilution)
            .put("seawater_m3_per_m3", per_m3)
            .put("heavier_kg_per_m3", o.heavier);
        if (volume) {
            v.put("seawater_m3", per_m3 * *volume);
        }
        io.out << v.str();
        return ok;
    }
    std::vector<std::pair<std::string, std::string>> rows{
        {"bittern", brine::show_strength(bittern)},
        {"mixed into", text::fixed(o.dilution, 0) + " parts of seawater by weight, " +
                           text::fixed(per_m3, 0) + " m3 a m3"},
        {"comes to",
         text::fixed(o.salinity, 2) + " g/kg, " + text::fixed(excess, 1) + " over the sea"},
        {"still heavier", text::fixed(o.heavier, 2) + " kg/m3, so it sinks to the bed"},
    };
    if (volume) {
        rows.emplace_back("a year", text::fixed(per_m3 * *volume / 1e6, 1) +
                                        " million m3 of seawater for " + text::fixed(*volume, 0) +
                                        " m3 of bittern");
    }
    facts(io.out, rows);
    return ok;
}

int storm_command(Args& args, Streams& io) {
    auto rain = args.quantity("rain", units::Kind::depth);
    auto crust = args.quantity("crust", units::Kind::length);
    std::string list = args.option("depths").value_or("10cm,15cm,20cm,25cm,30cm,40cm,50cm");
    double at = args.quantity("at", units::Kind::temperature).value_or(25);
    bool as_json = args.flag("json");
    std::vector<std::string> words = args.finish(1, 1, "the strength");
    if (!rain || !crust) {
        throw UsageError("give the storm's --rain and the --crust the brine stands on");
    }
    double s = strength_word(words[0], "the strength");
    std::vector<double> depths;
    for (const std::string& w : text::split(list, ',')) {
        try {
            depths.push_back(units::parse(w, units::Kind::length));
        } catch (const InputError& e) {
            throw UsageError("--depths: " + e.detail());
        }
    }
    json::Value rows = json::Value::array();
    text::Table t({"depth cm", "after Be", "crust taken cm", "crust left cm"});
    double worst = 0;
    for (double d : depths) {
        mixing::Rained r = mixing::rain_on(s, d, *rain, *crust, at);
        double taken = *crust - r.crust;
        t.row({text::fixed(100 * d, 0), text::fixed(r.baume_after, 2), text::fixed(100 * taken, 2),
               text::fixed(100 * r.crust, 2)});
        json::Value row = json::Value::object();
        row.put("depth_m", d).put("baume_after", r.baume_after).put("crust_taken_m", taken);
        rows.add(row);
        worst = depths.back() == d ? taken : worst;
    }
    int code = worst > *crust / 2 ? findings : ok;
    if (as_json) {
        json::Value v = document("storm");
        v.put("baume", brine::baume(brine::gravity20(s)))
            .put("rain_mm", 1000 * *rain)
            .put("crust_m", *crust)
            .put("depths", rows);
        io.out << v.str();
        return code;
    }
    io.out << text::fixed(1000 * *rain, 0) << " mm of rain on brine at "
           << text::fixed(brine::baume(brine::gravity20(s)), 1) << " Be over "
           << text::fixed(100 * *crust, 1) << " cm of crust\n\n"
           << t.str();
    return code;
}

}  // namespace bl::cli
