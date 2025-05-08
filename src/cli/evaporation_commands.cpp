#include <cmath>
#include <optional>
#include <string>

#include "bitternline/brine.hpp"
#include "bitternline/cli.hpp"
#include "bitternline/path.hpp"
#include "bitternline/svg.hpp"
#include "bitternline/text.hpp"
#include "bitternline/units.hpp"
#include "commands.hpp"

namespace bl::cli {
namespace {

std::vector<double> marks_option(Args& args, double intake) {
    std::vector<double> marks{5, 7, 10, 13, 16, 20, 23, 25.7, 27, 29, 31, 33};
    if (auto list = args.option("marks")) {
        marks.clear();
        for (const std::string& w : text::split(*list, ',')) {
            auto v = text::number(w);
            if (!v) {
                throw UsageError("--marks is a list of degrees Baume, as 10,16,25.7, not " + *list);
            }
            marks.push_back(*v);
        }
        if (marks.empty()) {
            throw UsageError("--marks needs at least one strength");
        }
        return marks;
    }
    // the default marks start above the intake
    std::vector<double> above;
    for (double m : marks) {
        if (m > intake + 0.05) {
            above.push_back(m);
        }
    }
    return above;
}

}  // namespace

int evaporate_command(Args& args, Streams& io) {
    path::Options o;
    o.celsius = args.quantity("at", units::Kind::temperature).value_or(25);
    if (auto intake = args.option("intake")) {
        o.salinity = strength_word(*intake, "--intake");
    }
    double per = args.quantity("per", units::Kind::volume).value_or(1);
    if (!(per > 0)) {
        throw UsageError("--per is a volume of seawater more than nothing");
    }
    bool as_json = args.flag("json");
    bool csv = args.flag("csv");
    bool ions = args.flag("ions");
    auto drawing = args.option("svg");
    double intake_be = brine::baume(brine::gravity20(o.salinity));
    std::vector<double> marks = marks_option(args, intake_be);
    args.finish(0, 0);
    std::vector<path::Stage> stages = path::evaporate(marks, o);
    if (drawing) {
        svg::Chart chart;
        chart.title = "a cubic metre of seawater evaporated at " + text::fixed(o.celsius, 0) + " C";
        chart.x_label = "Be";
        chart.y_label = "m3";
        chart.y_min = 0;
        chart.y_max = 1;
        svg::Series left{"brine left", {}, {}, svg::colour(0), false, false};
        svg::Series gone{"water evaporated", {}, {}, svg::colour(2), true, false};
        for (const path::Stage& s : stages) {
            left.x.push_back(s.baume);
            left.y.push_back(s.volume);
            gone.x.push_back(s.baume);
            gone.y.push_back(s.evaporated / 1000);
        }
        chart.series = {left, gone};
        save(*drawing, chart.str());
    }

    if (ions) {
        // each ion's grams in a kilogram of the brine, strength by strength
        std::vector<std::string> heading{"Be"};
        for (std::size_t i = 0; i < ion_count; ++i) {
            heading.push_back(std::string(symbol(static_cast<Ion>(i))) + " g/kg");
        }
        text::Table t(heading);
        for (const path::Stage& st : stages) {
            std::vector<std::string> row{text::fixed(st.baume, 1)};
            for (std::size_t i = 0; i < ion_count; ++i) {
                auto ion = static_cast<Ion>(i);
                row.push_back(
                    text::fixed(st.brine.moles(ion) * molar_mass(ion) / st.brine.mass(), 3));
            }
            t.row(row);
        }
        if (as_json) {
            json::Value v = document("ions");
            json::Value rows = json::Value::array();
            for (const path::Stage& st : stages) {
                json::Value r = json::Value::object();
                r.put("baume", st.baume).put("ions", ions_json(st.brine));
                rows.add(r);
            }
            v.put("temperature_c", o.celsius).put("stages", rows);
            io.out << v.str();
            return ok;
        }
        if (csv) {
            io.out << t.csv();
            return ok;
        }
        io.out << "the ions of the brine as seawater evaporates at " << text::fixed(o.celsius, 0)
               << " C\n\n"
               << t.str();
        return ok;
    }
    if (as_json) {
        json::Value v = document("evaporation");
        v.put("temperature_c", o.celsius)
            .put("intake_salinity_g_per_kg", o.salinity)
            .put("seawater_m3", per);
        json::Value rows = json::Value::array();
        for (const path::Stage& s : stages) {
            json::Value r = json::Value::object();
            r.put("baume", s.baume)
                .put("gravity_20c", s.gravity)
                .put("salinity_g_per_kg", s.salinity)
                .put("concentration", s.concentration)
                .put("brine_m3", s.volume * per)
                .put("evaporated_m3", s.evaporated / 1000 * per)
                .put("laid", deposit_json(s.laid, per));
            rows.add(r);
        }
        v.put("stages", rows);
        io.out << v.str();
        return ok;
    }
    text::Table t({"Be", "sg", "g/kg", "times", "brine m3", "water off m3", "carbonate kg",
                   "gypsum kg", "salt kg", "bittern kg"});
    for (const path::Stage& s : stages) {
        t.row({text::fixed(s.baume, 1), text::fixed(s.gravity, 4), text::fixed(s.salinity, 1),
               text::fixed(s.concentration, 2), text::fixed(s.volume * per, 3),
               text::fixed(s.evaporated / 1000 * per, 3),
               text::fixed(kg(s.laid, Mineral::calcite) * per, 3),
               text::fixed(kg(s.laid, Mineral::gypsum) * per, 3),
               text::fixed(kg(s.laid, Mineral::halite) * per, 2),
               text::fixed(bittern_kg(s.laid) * per, 2)});
    }
    if (csv) {
        io.out << t.csv();
        return ok;
    }
    io.out << units::figure(per, units::Kind::volume) << " m3 of seawater at "
           << text::fixed(intake_be, 1) << " Be evaporated at " << text::fixed(o.celsius, 0)
           << " C; what each strength lays down since the one before\n\n"
           << t.str();
    return ok;
}

namespace {

// what a cubic metre of seawater lays down in each zone of the train, kg
int zones(const path::Options& o, const std::string& word, bool as_json, Streams& io) {
    std::vector<double> cuts;
    for (const std::string& w : text::split(word, '-')) {
        auto v = text::number(w);
        if (!v) {
            throw UsageError("--cuts is three strengths, as 25.7-29-35, not " + word);
        }
        cuts.push_back(*v);
    }
    if (cuts.size() != 3) {
        throw UsageError("--cuts is three strengths, as 25.7-29-35, not " + word);
    }
    std::vector<path::Stage> s = path::evaporate(cuts, o);
    const char* names[] = {"concentrators", "crystallizers", "bittern ponds"};
    json::Value list = json::Value::array();
    text::Table t({"mineral", "concentrators kg", "crystallizers kg", "bittern ponds kg"});
    for (std::size_t k = 0; k < mineral_count; ++k) {
        auto m = static_cast<Mineral>(k);
        json::Value r = json::Value::object();
        r.put("mineral", std::string(name(m)));
        std::vector<std::string> row{std::string(name(m))};
        for (std::size_t z = 0; z < 3; ++z) {
            double laid = kg(s[z + 1].laid, m);
            row.push_back(text::fixed(laid, 3));
            r.put(std::string(names[z]) + "_kg", laid);
        }
        t.row(row);
        list.add(r);
    }
    if (as_json) {
        json::Value v = document("zones");
        v.put("cuts_baume", [&] {
            json::Value a = json::Value::array();
            for (double c : cuts) {
                a.add(c);
            }
            return a;
        }());
        v.put("minerals", list);
        io.out << v.str();
        return ok;
    }
    io.out << "where a cubic metre of seawater's minerals come down: concentrators to "
           << text::fixed(cuts[0], 1) << " Be, crystallizers to " << text::fixed(cuts[1], 1)
           << ", bittern ponds to " << text::fixed(cuts[2], 1) << "\n\n"
           << t.str();
    return ok;
}

}  // namespace

int minerals_command(Args& args, Streams& io) {
    path::Options o;
    o.celsius = args.quantity("at", units::Kind::temperature).value_or(25);
    if (auto intake = args.option("intake")) {
        o.salinity = strength_word(*intake, "--intake");
    }
    bool as_json = args.flag("json");
    bool zoned = args.flag("zones");
    std::string cuts = args.option("cuts").value_or("25.7-29-35");
    args.finish(0, 0);
    if (zoned) {
        return zones(o, cuts, as_json, io);
    }
    json::Value list = json::Value::array();
    text::Table t({"mineral", "formula", "starts at Be", "crystal kg/m3"});
    for (std::size_t i = 0; i < mineral_count; ++i) {
        auto m = static_cast<Mineral>(i);
        std::optional<double> be = path::onset(m, o);
        t.row({std::string(name(m)), std::string(formula(m)), be ? text::fixed(*be, 1) : "never",
               text::fixed(crystal_density(m), 0)});
        json::Value r = json::Value::object();
        r.put("mineral", std::string(name(m)))
            .put("formula", std::string(formula(m)))
            .put("starts_baume", be ? json::Value(*be) : json::Value(std::nan("")))
            .put("crystal_density_kg_per_m3", crystal_density(m));
        list.add(r);
    }
    if (as_json) {
        json::Value v = document("minerals");
        v.put("temperature_c", o.celsius).put("minerals", list);
        io.out << v.str();
        return ok;
    }
    io.out << "the minerals seawater lays down at " << text::fixed(o.celsius, 0)
           << " C, in the order they start\n\n"
           << t.str();
    return ok;
}

}  // namespace bl::cli
