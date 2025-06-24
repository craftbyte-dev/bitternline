#include <string>

#include "bitternline/biology.hpp"
#include "bitternline/brine.hpp"
#include "bitternline/capacity.hpp"
#include "bitternline/check.hpp"
#include "bitternline/cli.hpp"
#include "bitternline/climate.hpp"
#include "bitternline/cost.hpp"
#include "bitternline/error.hpp"
#include "bitternline/harvest.hpp"
#include "bitternline/haul.hpp"
#include "bitternline/report.hpp"
#include "bitternline/sensitivity.hpp"
#include "bitternline/svg.hpp"
#include "bitternline/text.hpp"
#include "bitternline/works.hpp"
#include "commands.hpp"

namespace bl::cli {

int cost_command(Args& args, Streams& io) {
    auto climate_path = args.option("climate");
    cost::Prices p;
    p.energy = args.number("energy").value_or(p.energy);
    p.intake_lift = args.quantity("intake-lift", units::Kind::length).value_or(p.intake_lift);
    p.harvest_rate = args.number("harvest-rate").value_or(p.harvest_rate);
    p.harvest_hour = args.number("harvest-hour").value_or(p.harvest_hour);
    p.wash = args.number("wash").value_or(p.wash);
    p.dike_km = args.number("dike-km").value_or(p.dike_km);
    bool as_json = args.flag("json");
    std::vector<std::string> words = args.finish(1, 1);
    works::Works w = works::load(words[0]);
    climate::Climate c = works_climate(w, climate_path);
    std::vector<cost::Item> items = cost::year(w, c, p);
    capacity::Capacity cap = capacity::of(w, c);
    double area = w.area(works::Stage::crystallizer);
    double dry = area > 0 && cap.salt > 0 ? harvest::season(cap.salt, area).dry / 1000 : 0;
    double total = 0;
    for (const cost::Item& i : items) {
        total += i.cost;
    }
    double per = dry > 0 ? total / dry : 0;
    if (as_json) {
        json::Value v = document("cost");
        json::Value list = json::Value::array();
        for (const cost::Item& i : items) {
            json::Value r = json::Value::object();
            r.put("item", i.what).put("cost", i.cost);
            list.add(r);
        }
        v.put("works", w.name)
            .put("salt_t", dry)
            .put("total", total)
            .put("per_tonne", per)
            .put("items", list);
        io.out << v.str();
        return ok;
    }
    text::Table t({"", "a year", "a tonne"});
    for (const cost::Item& i : items) {
        t.row({i.what, text::fixed(i.cost, 0), text::fixed(dry > 0 ? i.cost / dry : 0, 2)});
    }
    t.row({"all of it", text::fixed(total, 0), text::fixed(per, 2)});
    io.out << (w.name.empty() ? words[0] : w.name) << " at its capacity, " << text::fixed(dry, 0)
           << " t stacked dry a year\n\n"
           << t.str();
    return ok;
}

int carbon_command(Args& args, Streams& io) {
    auto climate_path = args.option("climate");
    cost::Emissions e;
    e.grid = args.number("grid").value_or(e.grid);
    e.diesel = args.number("diesel").value_or(e.diesel);
    e.litres_an_hour = args.number("litres").value_or(e.litres_an_hour);
    bool as_json = args.flag("json");
    std::vector<std::string> words = args.finish(1, 1);
    if (!(e.grid >= 0 && e.diesel >= 0 && e.litres_an_hour >= 0)) {
        throw UsageError("--grid, --diesel and --litres are no less than nothing");
    }
    works::Works w = works::load(words[0]);
    cost::Use u = cost::use(w, works_climate(w, climate_path));
    double pumping = (u.intake_kwh + u.lift_kwh) * e.grid;
    double harvesting = u.harvest_hours * e.litres_an_hour * e.diesel;
    double total = pumping + harvesting;
    double per = u.salt > 0 ? total / u.salt : 0;
    if (as_json) {
        json::Value v = document("carbon");
        v.put("works", w.name)
            .put("pumping_t", pumping / 1000)
            .put("harvesting_t", harvesting / 1000)
            .put("total_t", total / 1000)
            .put("kg_per_tonne", per);
        io.out << v.str();
        return ok;
    }
    io.out << (w.name.empty() ? words[0] : w.name) << " at its capacity, " << text::fixed(u.salt, 0)
           << " t stacked dry a year\n\n";
    facts(io.out, {
                      {"pumping", text::fixed(pumping / 1000, 1) + " t of carbon dioxide from " +
                                      text::fixed(u.intake_kwh + u.lift_kwh, 0) + " kWh"},
                      {"harvesting", text::fixed(harvesting / 1000, 1) + " t from " +
                                         text::fixed(u.harvest_hours * e.litres_an_hour, 0) +
                                         " litres of diesel"},
                      {"all of it", text::fixed(total / 1000, 1) + " t a year, " +
                                        text::fixed(per, 2) + " kg a tonne of salt"},
                  });
    return ok;
}

int haul_command(Args& args, Streams& io) {
    auto mass = args.quantity("mass", units::Kind::mass);
    auto distance = args.quantity("distance", units::Kind::length);
    haul::Fleet f;
    f.payload = args.quantity("payload", units::Kind::mass).value_or(f.payload);
    f.loaded_speed = args.quantity("speed", units::Kind::speed).value_or(f.loaded_speed);
    f.empty_speed = args.quantity("empty", units::Kind::speed).value_or(f.empty_speed);
    f.load = args.quantity("load", units::Kind::time).value_or(f.load);
    f.unload = args.quantity("unload", units::Kind::time).value_or(f.unload);
    f.hours = args.number("hours").value_or(f.hours);
    f.days = args.number("days").value_or(f.days);
    auto climate_path = args.option("climate");
    bool as_json = args.flag("json");
    std::vector<std::string> words = args.finish(0, 1);
    if (!distance) {
        throw UsageError("give the --distance the salt is carried, one way");
    }
    std::string name;
    if (!words.empty()) {
        if (mass) {
            throw UsageError("give a works or a --mass of salt, not both");
        }
        works::Works w = works::load(words[0]);
        mass = capacity::of(w, works_climate(w, climate_path)).salt;
        name = w.name.empty() ? words[0] : w.name;
    } else if (!mass) {
        throw UsageError("give a works or the --mass of salt carried a year");
    }
    haul::Haul h = haul::of(*mass, *distance, f);
    if (as_json) {
        json::Value v = document("haul");
        if (!name.empty()) {
            v.put("works", name);
        }
        v.put("salt_t", *mass / 1000)
            .put("distance_km", *distance / 1000)
            .put("payload_t", f.payload / 1000)
            .put("trip_s", h.trip)
            .put("trips_a_day", h.trips_a_day)
            .put("loads", h.loads)
            .put("trucks", h.trucks)
            .put("used", h.used)
            .put("km", h.kilometres)
            .put("diesel_l", h.litres)
            .put("carbon_kg", h.carbon)
            .put("carbon_kg_per_t", h.carbon_a_tonne);
        io.out << v.str();
        return ok;
    }
    facts(
        io.out,
        {{"salt", text::fixed(*mass / 1000, 0) + " t a year, " + text::fixed(*distance / 1000, 1) +
                      " km each way" + (name.empty() ? "" : ", from " + name)},
         {"round trip",
          units::duration(h.trip) + ", " + std::to_string(h.trips_a_day) + " a truck a day"},
         {"loads", std::to_string(h.loads) + " over " + text::fixed(f.days, 0) + " days"},
         {"trucks", std::to_string(h.trucks) + " of " + text::fixed(f.payload / 1000, 0) +
                        " t, worked " + text::fixed(100 * h.used, 0) + " per cent"},
         {"driven",
          text::fixed(h.kilometres, 0) + " km, " + text::fixed(h.litres, 0) + " L of diesel"},
         {"carbon", text::fixed(h.carbon / 1000, 1) + " t of carbon dioxide, " +
                        text::fixed(h.carbon_a_tonne, 2) + " kg a tonne of salt"}});
    return ok;
}

}  // namespace bl::cli
