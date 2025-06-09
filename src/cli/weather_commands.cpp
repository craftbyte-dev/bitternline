#include <algorithm>
#include <array>
#include <cmath>
#include <string>

#include "bitternline/activity.hpp"
#include "bitternline/cli.hpp"
#include "bitternline/climate.hpp"
#include "bitternline/evaporation.hpp"
#include "bitternline/heat.hpp"
#include "bitternline/risk.hpp"
#include "bitternline/season.hpp"
#include "bitternline/svg.hpp"
#include "bitternline/text.hpp"
#include "commands.hpp"

namespace bl::cli {

int season_command(Args& args, Streams& io) {
    auto strength = args.option("strength");
    double albedo = args.number("albedo").value_or(0.08);
    bool as_json = args.flag("json");
    bool csv = args.flag("csv");
    auto drawing = args.option("svg");
    std::vector<std::string> words = args.finish(1, 1);
    if (!(albedo >= 0 && albedo < 1)) {
        throw UsageError("--albedo is a share from 0 up to 1");
    }
    climate::Climate c = climate::load(words[0]);
    double aw = strength
                    ? activity::water_activity(brine_at(strength_word(*strength, "--strength"), 25))
                    : 1;
    season::Season s = season::of(c, aw, albedo);
    if (drawing) {
        svg::Chart chart = month_chart(
            "the drying season at " + (c.site.empty() ? words[0] : c.site), "mm in the month");
        std::array<double, 12> e{};
        std::array<double, 12> r{};
        for (std::size_t i = 0; i < 12; ++i) {
            e[i] = 1000 * s.evaporation[i];
            r[i] = 1000 * s.rain[i];
        }
        chart.series = {month_series("evaporation", e, 2, true), month_series("rain", r, 0, true)};
        save(*drawing, chart.str());
    }
    if (as_json) {
        json::Value v = document("season");
        v.put("site", c.site)
            .put("water_activity", aw)
            .put("first_month", s.first)
            .put("last_month", s.last)
            .put("months", s.months)
            .put("season_net_mm", 1000 * s.net)
            .put("year_net_mm", 1000 * s.year);
        json::Value months = json::Value::array();
        for (int m = 1; m <= 12; ++m) {
            auto i = static_cast<std::size_t>(m - 1);
            json::Value r = json::Value::object();
            r.put("month", m)
                .put("evaporation_mm", 1000 * s.evaporation[i])
                .put("rain_mm", 1000 * s.rain[i])
                .put("in_season", season::within(s, m));
            months.add(r);
        }
        v.put("months", months);
        io.out << v.str();
        return s.months == 0 ? findings : ok;
    }
    text::Table t({"month", "evaporation mm", "rain mm", "net mm", "season"});
    for (int m = 1; m <= 12; ++m) {
        auto i = static_cast<std::size_t>(m - 1);
        t.row({std::string(climate::month_name(m)), mm(s.evaporation[i]), mm(s.rain[i]),
               mm(s.evaporation[i] - s.rain[i]), season::within(s, m) ? "drying" : ""});
    }
    if (csv) {
        io.out << t.csv();
        return ok;
    }
    io.out << "the drying season at " << (c.site.empty() ? words[0] : c.site);
    if (strength) {
        io.out << " for brine of water activity " << text::fixed(aw, 3);
    }
    io.out << "\n\n" << t.str() << "\n";
    if (s.months == 0) {
        io.out << "no month dries the pond: the rain gives more than the sun takes all year\n";
        return findings;
    }
    facts(io.out, {
                      {"season", std::string(climate::month_name(s.first)) + " to " +
                                     std::string(climate::month_name(s.last)) + ", " +
                                     std::to_string(s.months) + " months"},
                      {"net over it", mm(s.net) + " mm"},
                      {"net over the year", mm(s.year) + " mm"},
                  });
    return ok;
}

int temperature_command(Args& args, Streams& io) {
    auto strength = args.option("strength");
    double albedo = args.number("albedo").value_or(0.08);
    bool as_json = args.flag("json");
    auto drawing = args.option("svg");
    std::vector<std::string> words = args.finish(1, 1);
    if (!(albedo >= 0 && albedo < 1)) {
        throw UsageError("--albedo is a share from 0 up to 1");
    }
    climate::Climate c = climate::load(words[0]);
    double aw = strength
                    ? activity::water_activity(brine_at(strength_word(*strength, "--strength"), 25))
                    : 1;
    text::Table t({"month", "air C", "brine C", "warmer K", "sunlight MJ/m2", "evaporation MJ/m2",
                   "to the air MJ/m2"});
    json::Value months = json::Value::array();
    std::array<double, 12> air_c{};
    std::array<double, 12> brine_c{};
    for (int m = 1; m <= 12; ++m) {
        heat::Balance b = heat::equilibrium(c, m, aw, albedo);
        double air = c.months[static_cast<std::size_t>(m - 1)].temperature;
        air_c[static_cast<std::size_t>(m - 1)] = air;
        brine_c[static_cast<std::size_t>(m - 1)] = b.celsius;
        t.row({std::string(climate::month_name(m)), text::fixed(air, 1), text::fixed(b.celsius, 1),
               text::fixed(b.celsius - air, 1), text::fixed(b.solar, 1), text::fixed(b.latent, 1),
               text::fixed(b.sensible, 1)});
        json::Value r = json::Value::object();
        r.put("month", m)
            .put("air_c", air)
            .put("brine_c", b.celsius)
            .put("solar_mj_per_m2", b.solar)
            .put("latent_mj_per_m2", b.latent)
            .put("sensible_mj_per_m2", b.sensible);
        months.add(r);
    }
    if (drawing) {
        svg::Chart chart = month_chart(
            "the air and a pond's brine at " + (c.site.empty() ? words[0] : c.site), "C");
        chart.series = {month_series("air", air_c, 0, false),
                        month_series("brine", brine_c, 1, false)};
        save(*drawing, chart.str());
    }
    if (as_json) {
        json::Value v = document("temperature");
        v.put("site", c.site).put("water_activity", aw).put("months", months);
        io.out << v.str();
        return ok;
    }
    io.out << "brine temperature at " << (c.site.empty() ? words[0] : c.site);
    if (strength) {
        io.out << " for water activity " << text::fixed(aw, 3);
    }
    io.out << "\n\n" << t.str();
    return ok;
}

int pan_command(Args& args, Streams& io) {
    double albedo = args.number("albedo").value_or(0.08);
    bool as_json = args.flag("json");
    std::vector<std::string> words = args.finish(1, 1);
    if (!(albedo >= 0 && albedo < 1)) {
        throw UsageError("--albedo is a share from 0 up to 1");
    }
    climate::Climate c = climate::load(words[0]);
    evaporation::PanFit f = evaporation::fit_pan(c, albedo);
    if (as_json) {
        json::Value v = document("pan");
        json::Value months = json::Value::array();
        for (int m = 1; m <= 12; ++m) {
            auto i = static_cast<std::size_t>(m - 1);
            json::Value r = json::Value::object();
            r.put("month", m).put("penman_mm", 1000 * f.penman[i]).put("pan_mm", 1000 * f.pan[i]);
            months.add(r);
        }
        v.put("site", c.site)
            .put("coefficient", f.coefficient)
            .put("scatter_mm", 1000 * f.scatter)
            .put("months", months);
        io.out << v.str();
        return ok;
    }
    text::Table t({"month", "penman mm", "pan mm", "ratio"});
    for (int m = 1; m <= 12; ++m) {
        auto i = static_cast<std::size_t>(m - 1);
        t.row({std::string(climate::month_name(m)), mm(f.penman[i]), mm(f.pan[i]),
               f.pan[i] > 0 ? text::fixed(f.penman[i] / f.pan[i], 2) : ""});
    }
    io.out << "Penman beside the pan at " << (c.site.empty() ? words[0] : c.site) << "\n\n"
           << t.str() << "\n";
    facts(io.out, {
                      {"pan coefficient", text::fixed(f.coefficient, 3) + " over the year"},
                      {"scatter", text::fixed(1000 * f.scatter, 1) + " mm a month"},
                  });
    return ok;
}

int risk_command(Args& args, Streams& io) {
    auto strength = args.option("strength");
    auto below = args.quantity("below", units::Kind::depth);
    bool as_json = args.flag("json");
    bool csv = args.flag("csv");
    auto drawing = args.option("svg");
    std::vector<std::string> words = args.finish(2, 2);
    climate::Climate c = climate::load(words[0]);
    std::vector<risk::Year> record = risk::load(words[1]);
    double aw = strength
                    ? activity::water_activity(brine_at(strength_word(*strength, "--strength"), 25))
                    : 1;
    risk::Spread s = risk::spread(c, record, aw);
    if (drawing) {
        svg::Chart chart;
        chart.title = "each year's net evaporation at " + (c.site.empty() ? words[0] : c.site);
        chart.y_label = "mm";
        svg::Series net{"net evaporation", {}, {}, svg::colour(0), false, true};
        for (std::size_t i = 0; i < s.years.size(); ++i) {
            chart.x_names.push_back(std::to_string(s.years[i].year % 100));
            net.x.push_back(static_cast<double>(i + 1));
            net.y.push_back(1000 * s.years[i].net);
        }
        chart.series = {net};
        chart.levels.push_back({1000 * s.median, "half the years"});
        save(*drawing, chart.str());
    }
    std::vector<double> nets;
    for (const risk::Outcome& o : s.years) {
        nets.push_back(o.net);
    }
    std::sort(nets.begin(), nets.end());
    auto driest = std::max_element(s.years.begin(), s.years.end(),
                                   [](const auto& a, const auto& b) { return a.net < b.net; });
    auto wettest = std::min_element(s.years.begin(), s.years.end(),
                                    [](const auto& a, const auto& b) { return a.net < b.net; });
    double short_share = below ? risk::share_below(nets, *below) : 0;
    int code = below && short_share > 0 ? findings : ok;
    if (as_json) {
        json::Value v = document("risk");
        json::Value years = json::Value::array();
        for (const risk::Outcome& o : s.years) {
            json::Value r = json::Value::object();
            r.put("year", o.year).put("rain_mm", 1000 * o.rain).put("net_mm", 1000 * o.net);
            years.add(r);
        }
        v.put("site", c.site)
            .put("water_activity", aw)
            .put("tenth_mm", 1000 * s.tenth)
            .put("median_mm", 1000 * s.median)
            .put("ninth_mm", 1000 * s.ninth)
            .put("years", years);
        if (below) {
            v.put("below_mm", 1000 * *below).put("share_below", short_share);
        }
        io.out << v.str();
        return code;
    }
    text::Table t({"year", "rain mm", "net mm"});
    for (const risk::Outcome& o : s.years) {
        t.row({std::to_string(o.year), mm(o.rain), mm(o.net)});
    }
    if (csv) {
        io.out << t.csv();
        return code;
    }
    io.out << s.years.size() << " years of rain at " << (c.site.empty() ? words[0] : c.site)
           << "\n\n"
           << t.str() << "\n";
    std::vector<std::pair<std::string, std::string>> rows{
        {"one year in ten", "under " + mm(s.tenth) + " mm"},
        {"half the years", "under " + mm(s.median) + " mm"},
        {"nine in ten", "under " + mm(s.ninth) + " mm"},
        {"driest", std::to_string(driest->year) + ", " + mm(driest->net) + " mm"},
        {"wettest", std::to_string(wettest->year) + ", " + mm(wettest->net) + " mm"},
    };
    if (below) {
        rows.emplace_back("short of " + mm(*below) + " mm",
                          text::fixed(100 * short_share, 0) + " per cent of the years");
    }
    facts(io.out, rows);
    return code;
}

}  // namespace bl::cli
