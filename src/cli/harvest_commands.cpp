#include <algorithm>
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
#include "bitternline/grade.hpp"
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

int harvest_command(Args& args, Streams& io) {
    harvest::Options o;
    o.loss = percent(args, "loss", o.loss);
    o.wash = percent(args, "wash", o.wash);
    // with a wash liquor named, what it dissolves comes from the washer's own reckoning
    auto liquor_word = args.option("liquor");
    std::optional<wash::Options> washer;
    if (liquor_word) {
        auto liquor = wash::liquor_named(*liquor_word);
        if (!liquor) {
            auto near = text::nearest(*liquor_word, {"brine", "seawater", "fresh"});
            throw UsageError("--liquor is brine, seawater or fresh, not " + *liquor_word +
                             (near ? "; did you mean " + *near + "?" : std::string()));
        }
        washer = wash::Options{};
        washer->liquor = *liquor;
        washer->ratio = args.number("ratio").value_or(washer->ratio);
    }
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
    double from = 25.7;
    double to = 29;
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
        // the salt's make up from the strengths the works' own crystallizers are worked at
        from = 99;
        to = 0;
        for (const works::Pond& p : w.ponds) {
            if (p.stage == works::Stage::crystallizer) {
                from = std::min(from, p.in);
                to = std::max(to, p.out);
            }
        }
        from = std::max(from, 25.5);
    } else if (!salt || !area) {
        throw UsageError("give a works file, or the season's --salt and the --area it lies on");
    }
    purity::Salt made = purity::of_crust(from, to);
    if (washer) {
        wash::Washed washed = wash::wash(made, *washer);
        o.wash = washed.dissolved / 1000;
        made = washed.salt;
    }
    // the most asked of the grades the stacked salt meets
    std::string best = "none";
    for (const grade::Grade& g : grade::all()) {
        if (grade::short_of(made, g).empty()) {
            best = std::string(g.name);
        }
    }
    harvest::Harvest h = harvest::season(*salt, *area, o);
    harvest::Stockpile st = harvest::stack(h.wet, bulk, 37, width);
    if (as_json) {
        json::Value v = document("harvest");
        v.put("liquor", liquor_word.value_or(""))
            .put("wash_share", o.wash)
            .put("sodium_chloride_percent", 100 * made.sodium_chloride)
            .put("grade", best);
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
    rows.insert(
        rows.end(),
        {
            {"lifted", t(h.lifted)},
            {"left behind", t(h.lost)},
            {"washed away", t(h.washed_away)},
            {"stacked dry", t(h.dry)},
            {"stacked wet",
             t(h.wet) + " at " + text::fixed(100 * o.moisture, 0) + " per cent moisture"},
            {"stockpile", text::fixed(st.volume, 0) + " m3, " + text::fixed(st.height, 1) +
                              " m high, " + text::fixed(st.length, 0) + " m of ridge"},
            {"grade", best + ", " + text::fixed(100 * made.sodium_chloride, 2) +
                          " per cent sodium chloride" + (washer ? ", washed" : ", unwashed")},
        });
    facts(io.out, rows);
    return ok;
}

int forecast_command(Args& args, Streams& io) {
    auto climate_path = args.option("climate");
    double lift = args.quantity("lift", units::Kind::length).value_or(0.08);
    bool as_json = args.flag("json");
    bool csv = args.flag("csv");
    auto drawing = args.option("svg");
    std::vector<std::string> words = args.finish(1, 1);
    works::Works w = works::load(words[0]);
    double area = w.area(works::Stage::crystallizer);
    if (!(area > 0)) {
        throw UsageError("the works has no crystallizers to harvest");
    }
    simulate::Result r = simulate::run(w, works_climate(w, climate_path));
    std::vector<double> salt;
    for (const simulate::Month& m : r.months) {
        salt.push_back(m.salt);
    }
    std::vector<harvest::Month> cal =
        harvest::calendar(salt, area, lift, 0.3, r.months.front().month);
    int harvests = 0;
    double lifted = 0;
    for (const harvest::Month& m : cal) {
        harvests += m.lifted > 0 ? 1 : 0;
        lifted += m.lifted;
    }
    if (drawing) {
        svg::Chart chart;
        chart.title = "the crust on the crystallizer floors through the year";
        chart.y_label = "cm";
        chart.y_min = 0;
        svg::Series crust{"crust at the month's end", {}, {}, svg::colour(0), false, false};
        svg::Series grown{"before lifting", {}, {}, svg::colour(2), false, true};
        double before = 0;
        for (const harvest::Month& m : cal) {
            chart.x_names.emplace_back(climate::month_name(m.month));
            crust.x.push_back(m.month);
            crust.y.push_back(100 * m.crust);
            double per_metre = crystal_density(Mineral::halite) * 0.7 * area;
            before = m.lifted > 0 ? 100 * m.lifted / per_metre : 0;
            grown.x.push_back(m.month);
            grown.y.push_back(before);
        }
        chart.series = {grown, crust};
        chart.levels.push_back({100 * lift, "lifted here"});
        save(*drawing, chart.str());
    }
    if (as_json) {
        json::Value v = document("forecast");
        json::Value months = json::Value::array();
        for (const harvest::Month& m : cal) {
            json::Value row = json::Value::object();
            row.put("month", m.month)
                .put("laid_t", m.laid / 1000)
                .put("crust_cm", 100 * m.crust)
                .put("lifted_t", m.lifted / 1000);
            months.add(row);
        }
        v.put("works", w.name)
            .put("harvests", harvests)
            .put("lifted_t", lifted / 1000)
            .put("months", months);
        io.out << v.str();
        return ok;
    }
    text::Table t({"month", "laid t", "crust cm", "lifted t"});
    for (const harvest::Month& m : cal) {
        t.row({std::string(climate::month_name(m.month)), text::fixed(m.laid / 1000, 0),
               text::fixed(100 * m.crust, 1), m.lifted > 0 ? text::fixed(m.lifted / 1000, 0) : ""});
    }
    if (csv) {
        io.out << t.csv();
        return ok;
    }
    io.out << (w.name.empty() ? words[0] : w.name) << ", its " << text::fixed(area / 1e4, 1)
           << " ha of crystallizers lifted at " << text::fixed(100 * lift, 0) << " cm\n\n"
           << t.str() << "\n";
    facts(io.out, {{"harvests", std::to_string(harvests) + ", " + text::fixed(lifted / 1000, 0) +
                                    " t lifted"}});
    return ok;
}

int rotation_command(Args& args, Streams& io) {
    auto climate_path = args.option("climate");
    double rate = args.number("rate").value_or(1200);
    std::string start_word = args.option("start").value_or("2025-08-01");
    bool as_json = args.flag("json");
    std::vector<std::string> words = args.finish(1, 1);
    date::Date start{};
    try {
        start = date::parse(start_word);
    } catch (const InputError& e) {
        throw UsageError("--start: " + e.detail());
    }
    works::Works w = works::load(words[0]);
    climate::Climate c = works_climate(w, climate_path);
    capacity::Capacity cap = capacity::of(w, c);
    double area = w.area(works::Stage::crystallizer);
    if (!(area > 0)) {
        throw UsageError("the works has no crystallizers to harvest");
    }
    std::vector<const works::Pond*> crystallizers;
    std::vector<double> crops;
    for (const works::Pond* p : w.train()) {
        if (p->stage == works::Stage::crystallizer) {
            crystallizers.push_back(p);
            crops.push_back(cap.salt * p->area / area);
        }
    }
    std::vector<harvest::Turn> turns = harvest::rotation(crops, rate * 1000);
    // the season of a crystallizer's brine ends on the last day of its last drying month
    double aw = activity::water_activity(path::brine_at(brine::from_baume(27), {25, w.intake}));
    season::Season s = season::of(c, aw);
    date::Date end = start;
    bool late = false;
    if (s.months > 0 && s.months < 12) {
        int y = start.year + (s.last < start.month ? 1 : 0);
        end = date::Date{y, s.last, date::days_in(y, s.last)};
        late = start.serial() + static_cast<long>(turns.back().to) > end.serial();
    }
    if (as_json) {
        json::Value v = document("rotation");
        json::Value list = json::Value::array();
        for (std::size_t i = 0; i < turns.size(); ++i) {
            json::Value r = json::Value::object();
            r.put("pond", crystallizers[i]->name)
                .put("crop_t", turns[i].crop / 1000)
                .put("from",
                     date::from_serial(start.serial() + static_cast<long>(turns[i].from)).str())
                .put("to",
                     date::from_serial(start.serial() + static_cast<long>(turns[i].to)).str());
            list.add(r);
        }
        v.put("works", w.name).put("rate_t_per_day", rate).put("late", late).put("turns", list);
        io.out << v.str();
        return late ? findings : ok;
    }
    text::Table t({"crystallizer", "crop t", "from", "to"});
    for (std::size_t i = 0; i < turns.size(); ++i) {
        t.row({crystallizers[i]->name, text::fixed(turns[i].crop / 1000, 0),
               date::from_serial(start.serial() + static_cast<long>(turns[i].from)).str(),
               date::from_serial(start.serial() + static_cast<long>(turns[i].to)).str()});
    }
    io.out << (w.name.empty() ? words[0] : w.name) << ", lifted at " << text::fixed(rate, 0)
           << " t a day from " << start.str() << "\n\n"
           << t.str() << "\n";
    if (s.months > 0 && s.months < 12) {
        io.out << (late ? "finding: the harvest runs past " : "done before ") << end.str()
               << ", the end of the drying season\n";
    }
    return late ? findings : ok;
}

int stack_command(Args& args, Streams& io) {
    auto salt = args.quantity("salt", units::Kind::mass);
    double bulk = args.number("bulk").value_or(1250);
    double width = args.quantity("width", units::Kind::length).value_or(20);
    auto rain = args.quantity("rain", units::Kind::depth);
    auto climate_path = args.option("climate");
    bool covered = args.flag("covered");
    bool as_json = args.flag("json");
    args.finish(0, 0);
    if (!salt) {
        throw UsageError("give the --salt to stack");
    }
    if (rain && climate_path) {
        throw UsageError("give the --rain or a --climate, not both");
    }
    if (climate_path) {
        rain = climate::load(*climate_path).annual_rain();
    }
    harvest::Stockpile st = harvest::stack(*salt, bulk, 37, width);
    double ground = harvest::footprint(st, width);
    double lost = rain && !covered ? harvest::rain_loss(st, *rain, width) : 0;
    if (as_json) {
        json::Value v = document("stockpile");
        v.put("salt_t", *salt / 1000)
            .put("volume_m3", st.volume)
            .put("height_m", st.height)
            .put("length_m", st.length)
            .put("footprint_m2", ground)
            .put("covered", covered)
            .put("rain_loss_t", lost / 1000);
        io.out << v.str();
        return ok;
    }
    std::vector<std::pair<std::string, std::string>> rows{
        {"salt", text::fixed(*salt / 1000, 0) + " t, " + text::fixed(st.volume, 0) + " m3"},
        {"stockpile", text::fixed(st.height, 1) + " m high, " + text::fixed(st.length, 0) +
                          " m of ridge on a " + text::fixed(width, 0) + " m base"},
        {"ground", text::fixed(ground, 0) + " m2"},
    };
    if (rain) {
        rows.emplace_back("rain", text::fixed(1000 * *rain, 0) + " mm a year");
        rows.emplace_back("carried off", covered ? std::string("nothing, the pile is covered")
                                                 : text::fixed(lost / 1000, 0) + " t, " +
                                                       text::fixed(100 * lost / *salt, 1) +
                                                       " per cent of the pile");
    }
    facts(io.out, rows);
    return ok;
}

}  // namespace bl::cli
