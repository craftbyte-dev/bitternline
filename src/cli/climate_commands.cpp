#include <algorithm>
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
namespace {

std::string mm(double metres, int places = 0) {
    return std::isnan(metres) ? "" : text::fixed(1000 * metres, places);
}

}  // namespace

int climate_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    std::vector<std::string> words = args.finish(1, 1);
    climate::Climate c = climate::load(words[0]);
    bool sun = std::isnan(c.months[0].radiation);
    if (as_json) {
        json::Value v = document("climate");
        v.put("site", c.site)
            .put("latitude", c.latitude)
            .put("elevation_m", c.elevation)
            .put("wind_height_m", c.wind_height)
            .put("annual_rain_mm", 1000 * c.annual_rain())
            .put("annual_pan_mm", 1000 * c.annual_pan());
        json::Value months = json::Value::array();
        for (int m = 1; m <= 12; ++m) {
            const climate::Month& mo = c.months[static_cast<std::size_t>(m - 1)];
            json::Value r = json::Value::object();
            r.put("month", m)
                .put("temperature_c", mo.temperature)
                .put("humidity_percent", 100 * mo.humidity)
                .put("wind_m_per_s", mo.wind)
                .put(sun ? "sunshine_h" : "radiation_mj_per_m2", sun ? mo.sunshine : mo.radiation)
                .put("rain_mm", 1000 * mo.rain)
                .put("pan_mm", 1000 * mo.pan);
            months.add(r);
        }
        v.put("months", months);
        io.out << v.str();
        return ok;
    }
    text::Table t({"month", "air C", "humidity %", "wind m/s", sun ? "sun h" : "solar MJ/m2",
                   "rain mm", "pan mm"});
    for (int m = 1; m <= 12; ++m) {
        const climate::Month& mo = c.months[static_cast<std::size_t>(m - 1)];
        t.row({std::string(climate::month_name(m)), text::fixed(mo.temperature, 1),
               text::fixed(100 * mo.humidity, 0), text::fixed(mo.wind, 1),
               text::fixed(sun ? mo.sunshine : mo.radiation, 1), mm(mo.rain), mm(mo.pan)});
    }
    t.row({"year", text::fixed(c.mean_temperature(), 1), "", "", "", mm(c.annual_rain()),
           mm(c.annual_pan())});
    io.out << (c.site.empty() ? words[0] : c.site) << ", latitude " << text::fixed(c.latitude, 1)
           << ", wind measured at " << text::fixed(c.wind_height, 0) << " m\n\n"
           << t.str();
    return ok;
}

int penman_command(Args& args, Streams& io) {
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
    svg::Chart chart;
    chart.title = "evaporation and rain at " + (c.site.empty() ? words[0] : c.site);
    chart.y_label = "mm in the month";
    svg::Series evaporated{
        strength ? "brine evaporation" : "evaporation", {}, {}, "#d9822b", false, true};
    svg::Series rained{"rain", {}, {}, "#1f6f8b", false, true};
    double aw = 1;
    if (strength) {
        aw = activity::water_activity(brine_at(strength_word(*strength, "--strength"), 25));
    }
    bool pan = !std::isnan(c.annual_pan());
    std::vector<std::string> heading{"month", "solar MJ/m2", "net MJ/m2", "fresh mm/d", "fresh mm"};
    if (strength) {
        heading.emplace_back("brine mm");
    }
    if (pan) {
        heading.emplace_back("pan x0.7 mm");
    }
    heading.emplace_back("rain mm");
    heading.emplace_back("net mm");
    text::Table t(heading);
    json::Value months = json::Value::array();
    double fresh_year = 0;
    double brine_year = 0;
    double net_year = 0;
    for (int m = 1; m <= 12; ++m) {
        const climate::Month& mo = c.months[static_cast<std::size_t>(m - 1)];
        int days = climate::days_in(m);
        evaporation::Day fresh = evaporation::penman(c, m, 1, albedo);
        evaporation::Day brine = evaporation::penman(c, m, aw, albedo);
        double fresh_month = std::max(0.0, fresh.total) * days;
        double brine_month = std::max(0.0, brine.total) * days;
        double net = (strength ? brine_month : fresh_month) - mo.rain;
        chart.x_names.emplace_back(climate::month_name(m));
        evaporated.x.push_back(m);
        evaporated.y.push_back(1000 * (strength ? brine_month : fresh_month));
        rained.x.push_back(m);
        rained.y.push_back(1000 * mo.rain);
        fresh_year += fresh_month;
        brine_year += brine_month;
        net_year += net;
        std::vector<std::string> row{std::string(climate::month_name(m)),
                                     text::fixed(fresh.solar, 1), text::fixed(fresh.net, 1),
                                     mm(fresh.total, 1), mm(fresh_month)};
        if (strength) {
            row.push_back(mm(brine_month));
        }
        if (pan) {
            row.push_back(mm(mo.pan * evaporation::pan_coefficient));
        }
        row.push_back(mm(mo.rain));
        row.push_back(mm(net));
        t.row(row);
        json::Value r = json::Value::object();
        r.put("month", m)
            .put("solar_mj_per_m2", fresh.solar)
            .put("net_radiation_mj_per_m2", fresh.net)
            .put("fresh_mm", 1000 * fresh_month)
            .put("brine_mm", 1000 * brine_month)
            .put("rain_mm", 1000 * mo.rain)
            .put("net_mm", 1000 * net);
        months.add(r);
    }
    std::vector<std::string> total{"year", "", "", "", mm(fresh_year)};
    if (strength) {
        total.push_back(mm(brine_year));
    }
    if (pan) {
        total.push_back(mm(c.annual_pan() * evaporation::pan_coefficient));
    }
    total.push_back(mm(c.annual_rain()));
    total.push_back(mm(net_year));
    t.row(total);
    if (drawing) {
        chart.series = {evaporated, rained};
        save(*drawing, chart.str());
    }
    if (as_json) {
        json::Value v = document("penman");
        v.put("site", c.site)
            .put("water_activity", aw)
            .put("albedo", albedo)
            .put("fresh_mm", 1000 * fresh_year)
            .put("brine_mm", 1000 * brine_year)
            .put("rain_mm", 1000 * c.annual_rain())
            .put("net_mm", 1000 * net_year)
            .put("months", months);
        io.out << v.str();
        return ok;
    }
    if (csv) {
        io.out << t.csv();
        return ok;
    }
    io.out << "evaporation at " << (c.site.empty() ? words[0] : c.site);
    if (strength) {
        io.out << "; the brine's water activity is " << text::fixed(aw, 3);
    }
    io.out << "\n\n" << t.str();
    return ok;
}

int season_command(Args& args, Streams& io) {
    auto strength = args.option("strength");
    double albedo = args.number("albedo").value_or(0.08);
    bool as_json = args.flag("json");
    std::vector<std::string> words = args.finish(1, 1);
    if (!(albedo >= 0 && albedo < 1)) {
        throw UsageError("--albedo is a share from 0 up to 1");
    }
    climate::Climate c = climate::load(words[0]);
    double aw = strength
                    ? activity::water_activity(brine_at(strength_word(*strength, "--strength"), 25))
                    : 1;
    season::Season s = season::of(c, aw, albedo);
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
    for (int m = 1; m <= 12; ++m) {
        heat::Balance b = heat::equilibrium(c, m, aw, albedo);
        double air = c.months[static_cast<std::size_t>(m - 1)].temperature;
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
    std::vector<std::string> words = args.finish(2, 2);
    climate::Climate c = climate::load(words[0]);
    std::vector<risk::Year> record = risk::load(words[1]);
    double aw = strength
                    ? activity::water_activity(brine_at(strength_word(*strength, "--strength"), 25))
                    : 1;
    risk::Spread s = risk::spread(c, record, aw);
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
