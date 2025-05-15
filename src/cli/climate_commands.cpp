#include <cmath>
#include <string>

#include "bitternline/activity.hpp"
#include "bitternline/cli.hpp"
#include "bitternline/climate.hpp"
#include "bitternline/evaporation.hpp"
#include "bitternline/svg.hpp"
#include "bitternline/text.hpp"
#include "commands.hpp"

namespace bl::cli {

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
    bool intake = !std::isnan(c.months[0].intake);
    std::vector<std::string> heading{
        "month",   "air C", "humidity %", "wind m/s", sun ? "sun h" : "solar MJ/m2",
        "rain mm", "pan mm"};
    if (intake) {
        heading.emplace_back("intake g/kg");
    }
    bool showers = !std::isnan(c.months[0].rain_days);
    if (showers) {
        heading.emplace_back("rain days");
    }
    text::Table t(heading);
    for (int m = 1; m <= 12; ++m) {
        const climate::Month& mo = c.months[static_cast<std::size_t>(m - 1)];
        std::vector<std::string> row{std::string(climate::month_name(m)),
                                     text::fixed(mo.temperature, 1),
                                     text::fixed(100 * mo.humidity, 0),
                                     text::fixed(mo.wind, 1),
                                     text::fixed(sun ? mo.sunshine : mo.radiation, 1),
                                     mm(mo.rain),
                                     mm(mo.pan)};
        if (intake) {
            row.push_back(text::fixed(mo.intake, 1));
        }
        if (showers) {
            row.push_back(text::fixed(mo.rain_days, 0));
        }
        t.row(row);
    }
    std::vector<std::string> year{"year",
                                  text::fixed(c.mean_temperature(), 1),
                                  "",
                                  "",
                                  "",
                                  mm(c.annual_rain()),
                                  mm(c.annual_pan())};
    if (intake) {
        year.emplace_back("");
    }
    if (showers) {
        double days = 0;
        for (const climate::Month& mo : c.months) {
            days += mo.rain_days;
        }
        year.push_back(text::fixed(days, 0));
    }
    t.row(year);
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

int scenario_command(Args& args, Streams& io) {
    climate::Shift shift;
    shift.warmer = args.quantity("warmer", units::Kind::difference).value_or(0);
    shift.rain = args.number("rain").value_or(1);
    shift.wind = args.number("wind").value_or(1);
    shift.sun = args.number("sun").value_or(1);
    shift.humidity = args.number("humidity").value_or(0);
    auto out = args.option("out");
    std::vector<std::string> words = args.finish(1, 1);
    climate::Climate c = climate::load(words[0]);
    climate::Climate changed = climate::shifted(c, shift);
    if (!changed.site.empty()) {
        changed.site += " changed";
    }
    std::string text = climate::str(changed);
    if (out) {
        save(*out, text);
        return ok;
    }
    io.out << text;
    return ok;
}

}  // namespace bl::cli
