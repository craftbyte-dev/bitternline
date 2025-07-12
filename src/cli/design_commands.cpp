#include <string>

#include "bitternline/activity.hpp"
#include "bitternline/brine.hpp"
#include "bitternline/cli.hpp"
#include "bitternline/climate.hpp"
#include "bitternline/design.hpp"
#include "bitternline/error.hpp"
#include "bitternline/path.hpp"
#include "bitternline/season.hpp"
#include "bitternline/svg.hpp"
#include "bitternline/text.hpp"
#include "bitternline/units.hpp"
#include "bitternline/winter.hpp"
#include "commands.hpp"

namespace bl::cli {
namespace {

std::vector<double> list_of_baume(const std::string& list, const char* option) {
    std::vector<double> out;
    for (const std::string& w : text::split(list, ',')) {
        auto v = text::number(w);
        if (!v) {
            throw UsageError(std::string(option) + " is a list of degrees Baume, not " + list);
        }
        out.push_back(*v);
    }
    return out;
}

}  // namespace

std::pair<double, double> window(const std::string& word) {
    auto parts = text::split(word, '-');
    if (parts.size() == 2) {
        auto a = text::number(parts[0]);
        auto b = text::number(parts[1]);
        if (a && b) {
            return {*a, *b};
        }
    }
    throw UsageError("--crystallize is two strengths in degrees Baume, as 25.7-29, not " + word);
}

int design_command(Args& args, Streams& io) {
    auto production = args.quantity("production", units::Kind::mass);
    design::Options o;
    if (auto intake = args.option("intake")) {
        o.intake = strength_word(*intake, "--intake");
    }
    auto given = args.option("marks");
    if (auto marks = given) {
        o.marks = marks->empty() || *marks == "none" ? std::vector<double>{}
                                                     : list_of_baume(*marks, "--marks");
    }
    if (auto w = args.option("crystallize")) {
        std::tie(o.crystallize_in, o.crystallize_out) = window(*w);
    }
    if (auto stages = args.whole("stages", 1, 12)) {
        if (given) {
            throw UsageError("give --marks or --stages, not both");
        }
        o.marks = design::even_marks(*stages, o);
    }
    if (auto albedo = args.number("albedo")) {
        if (!(*albedo >= 0 && *albedo < 1)) {
            throw UsageError("--albedo is a share from 0 up to 1");
        }
        o.albedo = *albedo;
    }
    if (auto seep = args.option("seepage")) {
        std::string w = *seep;
        if (w.size() > 2 && w.substr(w.size() - 2) == "/d") {
            w = w.substr(0, w.size() - 2);
        }
        try {
            o.seepage = units::parse(w, units::Kind::depth);
        } catch (const InputError& e) {
            throw UsageError("--seepage: " + e.detail());
        }
    }
    o.dikes = percent(args, "dikes", 0);
    bool as_json = args.flag("json");
    bool csv = args.flag("csv");
    auto drawing = args.option("svg");
    std::vector<std::string> words = args.finish(1, 1);
    if (!production) {
        throw UsageError("give the salt to make a year with --production");
    }
    climate::Climate c = climate::load(words[0]);
    design::Plan p = design::plan(c, *production, o);
    if (drawing) {
        svg::Chart chart;
        chart.title =
            "the area each stage needs for " + text::fixed(*production / 1000, 0) + " t a year";
        chart.y_label = "ha";
        svg::Series area{"water surface", {}, {}, svg::colour(0), false, true};
        for (std::size_t i = 0; i < p.stages.size(); ++i) {
            const design::Stage& s = p.stages[i];
            chart.x_names.push_back(text::fixed(s.from, 0) + "-" + text::fixed(s.to, 0) + " Be");
            area.x.push_back(static_cast<double>(i + 1));
            area.y.push_back(s.area / 1e4);
        }
        chart.series = {area};
        save(*drawing, chart.str());
    }
    double gypsum = kg(p.with_salt, Mineral::gypsum);
    double salt_per_ha = *production / (p.total_area() / 1e4);

    if (as_json) {
        json::Value v = document("design");
        v.put("site", c.site)
            .put("production_t", *production / 1000)
            .put("salt_kg_per_m3", p.salt_per_m3)
            .put("seawater_m3", p.seawater)
            .put("total_area_ha", p.total_area() / 1e4)
            .put("crystallizer_area_ha", p.crystallizer_area() / 1e4)
            .put("salt_t_per_ha", salt_per_ha / 1000)
            .put("bittern_m3", p.bittern)
            .put("seeped_m3", p.lost)
            .put("gross_area_ha", p.gross_area / 1e4)
            .put("with_salt", deposit_json(p.with_salt));
        json::Value stages = json::Value::array();
        for (const design::Stage& s : p.stages) {
            json::Value r = json::Value::object();
            r.put("stage", s.crystallizer ? "crystallizer" : "concentrator")
                .put("from_baume", s.from)
                .put("to_baume", s.to)
                .put("water_m3_per_m3", s.water)
                .put("water_activity", s.activity)
                .put("net_evaporation_mm", 1000 * s.evaporation)
                .put("area_ha", s.area / 1e4);
            stages.add(r);
        }
        v.put("stages", stages);
        io.out << v.str();
        return ok;
    }
    text::Table t({"stage", "from Be", "to Be", "water off m3/m3", "water activity",
                   "net evaporation mm", "area ha", "share %"});
    for (const design::Stage& s : p.stages) {
        t.row({s.crystallizer ? "crystallizer" : "concentrator", text::fixed(s.from, 1),
               text::fixed(s.to, 1), text::fixed(s.water, 3), text::fixed(s.activity, 3),
               text::fixed(1000 * s.evaporation, 0), text::fixed(s.area / 1e4, 1),
               text::fixed(100 * s.area / p.total_area(), 1)});
    }
    t.row({"total", "", "", "", "", "", text::fixed(p.total_area() / 1e4, 1), "100.0"});
    if (csv) {
        io.out << t.csv();
        return ok;
    }
    io.out << text::fixed(*production / 1000, 0) << " t of salt a year at "
           << (c.site.empty() ? words[0] : c.site) << "\n\n"
           << t.str() << "\n";
    std::vector<std::pair<std::string, std::string>> rows{
        {"seawater", text::fixed(p.seawater / 1e6, 2) + " million m3 a year"},
        {"salt", text::fixed(p.salt_per_m3, 2) + " kg a m3 of seawater, " +
                     text::fixed(salt_per_ha / 1000, 1) + " t a hectare of ponds"},
        {"gypsum with it", text::fixed(gypsum / 1000, 1) + " t, " +
                               text::fixed(100 * gypsum / *production, 2) +
                               " per cent of the salt"},
        {"bittern let out", text::fixed(p.bittern, 0) + " m3 a year"},
    };
    if (o.seepage > 0) {
        rows.emplace_back("seeps away", "the salts of " + text::fixed(p.lost / 1e6, 2) +
                                            " million m3 of seawater a year");
    }
    if (o.dikes > 0) {
        rows.emplace_back("land",
                          text::fixed(p.gross_area / 1e4, 1) + " ha with its dikes and channels");
    }
    facts(io.out, rows);
    std::vector<std::string> left;
    if (o.dikes == 0) {
        left.emplace_back("dikes and channels");
    }
    if (o.seepage == 0) {
        left.emplace_back("seepage");
    }
    left.emplace_back("salt lost at harvest");
    std::string said;
    for (std::size_t i = 0; i < left.size(); ++i) {
        said += (i == 0 ? "" : i + 1 == left.size() ? " and " : ", ") + left[i];
    }
    io.out << "\nThe areas are water surface; they leave out " << said << ".\n";
    return ok;
}

int compare_command(Args& args, Streams& io) {
    double production = args.quantity("production", units::Kind::mass).value_or(1e7);
    design::Options o;
    if (auto intake = args.option("intake")) {
        o.intake = strength_word(*intake, "--intake");
    }
    bool as_json = args.flag("json");
    auto drawing = args.option("svg");
    svg::Chart chart;
    chart.title = "salt a hectare of ponds, site by site";
    chart.y_label = "t a ha";
    svg::Series per_ha{"t a hectare", {}, {}, svg::colour(0), false, true};
    std::vector<std::string> words = args.finish(2, 12);
    double aw = activity::water_activity(path::brine_at(brine::from_baume(27), {25, o.intake}));
    text::Table t({"site", "rain mm", "fresh mm", "brine net mm", "season", "store m", "ponds ha",
                   "crystallizers ha", "t a ha"});
    json::Value list = json::Value::array();
    for (const std::string& path : words) {
        climate::Climate c = climate::load(path);
        season::Season s = season::of(c);
        double fresh = design::net_evaporation(c, 1) + c.annual_rain();
        double net = design::net_evaporation(c, aw);
        std::string site = c.site.empty() ? path : c.site;
        std::string months = s.months == 0 ? "none"
                                           : std::string(climate::month_name(s.first)) + "-" +
                                                 std::string(climate::month_name(s.last));
        // the depth to store 28 Be brine through the wet months and draw it at 25
        std::string store = "none";
        json::Value r = json::Value::object();
        try {
            winter::Store wet = winter::over(c, 28, 1.5);
            double d =
                winter::depth_for(c, 28, 25, wet.months.front().month, wet.months.back().month);
            store = text::fixed(d, 2);
            r.put("store_m", d);
        } catch (const DesignError&) {
            store = s.months == 12 ? "none" : "over 10";
        }
        r.put("site", site)
            .put("rain_mm", 1000 * c.annual_rain())
            .put("fresh_mm", 1000 * fresh)
            .put("brine_net_mm", 1000 * net)
            .put("season_months", s.months);
        try {
            design::Plan p = design::plan(c, production, o);
            t.row({site, text::fixed(1000 * c.annual_rain(), 0), text::fixed(1000 * fresh, 0),
                   text::fixed(1000 * net, 0), months, store, text::fixed(p.total_area() / 1e4, 1),
                   text::fixed(p.crystallizer_area() / 1e4, 1),
                   text::fixed(production / 1000 / (p.total_area() / 1e4), 1)});
            chart.x_names.push_back(site);
            per_ha.x.push_back(static_cast<double>(chart.x_names.size()));
            per_ha.y.push_back(production / 1000 / (p.total_area() / 1e4));
            r.put("ponds_ha", p.total_area() / 1e4)
                .put("crystallizers_ha", p.crystallizer_area() / 1e4);
        } catch (const DesignError&) {
            // a site whose rain outweighs its sun cannot be laid out at all
            t.row({site, text::fixed(1000 * c.annual_rain(), 0), text::fixed(1000 * fresh, 0),
                   text::fixed(1000 * net, 0), months, store, "none", "", ""});
        }
        list.add(r);
    }
    if (drawing) {
        if (per_ha.x.empty()) {
            throw UsageError("no site could be laid out, so there is nothing to draw");
        }
        chart.series = {per_ha};
        save(*drawing, chart.str());
    }
    if (as_json) {
        json::Value v = document("comparison");
        v.put("production_t", production / 1000).put("sites", list);
        io.out << v.str();
        return ok;
    }
    io.out << "sites for " << text::fixed(production / 1000, 0)
           << " t of salt a year; the brine net is for a crystallizer at 27 Be, and store m\n"
           << "is the depth that keeps 28 Be brine at 25 Be through the wet months\n\n"
           << t.str();
    return ok;
}

}  // namespace bl::cli
