#include <cmath>
#include <string>

#include "bitternline/biology.hpp"
#include "bitternline/brine.hpp"
#include "bitternline/capacity.hpp"
#include "bitternline/check.hpp"
#include "bitternline/cli.hpp"
#include "bitternline/climate.hpp"
#include "bitternline/conveyor.hpp"
#include "bitternline/cost.hpp"
#include "bitternline/error.hpp"
#include "bitternline/harvest.hpp"
#include "bitternline/haul.hpp"
#include "bitternline/report.hpp"
#include "bitternline/sensitivity.hpp"
#include "bitternline/ship.hpp"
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

int conveyor_command(Args& args, Streams& io) {
    auto width = args.quantity("width", units::Kind::length);
    auto speed = args.quantity("speed", units::Kind::speed);
    auto length = args.quantity("length", units::Kind::length);
    double lift = args.quantity("lift", units::Kind::length).value_or(0);
    auto need = args.number("need");
    double density = args.number("density").value_or(1250);
    bool as_json = args.flag("json");
    args.finish(0, 0);
    if (!speed || !length) {
        throw UsageError("give the belt's --speed and --length");
    }
    if (!width && !need) {
        throw UsageError("give the belt's --width, or the tonnes an hour you --need it to carry");
    }
    if (need && !(*need > 0)) {
        throw UsageError("--need is tonnes an hour, more than nothing");
    }
    conveyor::Belt b{width.value_or(0.4), *speed, *length, lift};
    b.density = density;
    std::optional<double> fits;
    if (need) {
        fits = conveyor::width_for(*need / 3.6, b);
        if (!width) {
            if (!fits) {
                throw DesignError("no standard belt to 2000 mm carries " + text::fixed(*need, 0) +
                                  " t/h at that speed");
            }
            b.width = *fits;
        }
    }
    conveyor::Carry c = conveyor::of(b);
    bool narrow = need && c.rate * 3.6 < *need;
    if (as_json) {
        json::Value v = document("conveyor");
        v.put("width_m", b.width)
            .put("speed_m_per_s", b.speed)
            .put("length_m", b.length)
            .put("lift_m", b.lift)
            .put("section_m2", c.area)
            .put("incline_deg", c.incline)
            .put("rate_t_per_h", c.rate * 3.6)
            .put("power_kw", c.power / 1000);
        if (need) {
            v.put("need_t_per_h", *need).put("narrow", narrow);
            if (fits) {
                v.put("width_needed_m", *fits);
            }
        }
        io.out << v.str();
        return narrow ? findings : ok;
    }
    std::vector<std::pair<std::string, std::string>> rows{
        {"belt", text::fixed(b.width * 1000, 0) + " mm at " + text::fixed(b.speed, 2) + " m/s, " +
                     text::fixed(b.length, 0) + " m long"},
        {"slope", text::fixed(c.incline, 1) + " degrees, lifting " + text::fixed(b.lift, 1) + " m"},
        {"section", text::fixed(c.area, 4) + " m2 of salt"},
        {"carries", text::fixed(c.rate * 3.6, 0) + " t/h full"},
        {"power", text::fixed(c.power / 1000, 1) + " kW at the drive"}};
    if (need) {
        rows.emplace_back("asked for",
                          text::fixed(*need, 0) + " t/h, " +
                              (fits ? "a " + text::fixed(*fits * 1000, 0) + " mm belt carries it"
                                    : std::string("no standard belt carries it")));
        if (narrow) {
            rows.emplace_back("too narrow", "the belt carries less than is asked");
        }
    }
    facts(io.out, rows);
    return narrow ? findings : ok;
}

int ship_command(Args& args, Streams& io) {
    auto mass = args.quantity("mass", units::Kind::mass);
    auto cargo = args.quantity("cargo", units::Kind::mass);
    auto rate = args.number("rate");
    ship::Berth b{0, 0};
    b.running = args.number("running").value_or(70) / 100;
    b.warping = args.number("warping").value_or(b.warping);
    auto terms = args.number("terms");
    auto demurrage = args.number("demurrage");
    auto despatch = args.number("despatch");
    auto climate_path = args.option("climate");
    bool as_json = args.flag("json");
    std::vector<std::string> words = args.finish(0, 1);
    if (!cargo || !rate) {
        throw UsageError("give a ship's --cargo and the loader's --rate, tonnes an hour");
    }
    if (terms.has_value() != demurrage.has_value() || (despatch && !terms)) {
        throw UsageError("give the charter's --terms and its --demurrage together");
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
        throw UsageError("give a works or the --mass of salt shipped a year");
    }
    b.cargo = *cargo;
    b.rate = *rate / 3.6;
    if (terms) {
        b.terms = *terms * 1000;
        b.demurrage = *demurrage;
        b.despatch = despatch.value_or(*demurrage / 2);
    }
    ship::Year y = ship::of(*mass, b);
    if (as_json) {
        json::Value v = document("ship");
        if (!name.empty()) {
            v.put("works", name);
        }
        v.put("salt_t", *mass / 1000)
            .put("cargo_t", b.cargo / 1000)
            .put("rate_t_per_h", *rate)
            .put("ships", y.ships)
            .put("berth_d", y.berth_days)
            .put("occupancy", y.occupancy)
            .put("ready_t", y.ready / 1000);
        if (terms) {
            v.put("laytime_d", y.laytime).put("demurrage", y.demurrage);
        }
        io.out << v.str();
        return ok;
    }
    std::vector<std::pair<std::string, std::string>> rows{
        {"salt", text::fixed(*mass / 1000, 0) + " t a year in ships of " +
                     text::fixed(b.cargo / 1000, 0) + " t" +
                     (name.empty() ? "" : ", from " + name)},
        {"ships", std::to_string(y.ships) + " a year, " + text::fixed(y.berth_days, 2) +
                      " days at the berth each"},
        {"berth", "taken " + text::fixed(100 * y.occupancy, 1) + " per cent of the year"},
        {"ready", text::fixed(y.ready / 1000, 0) + " t on the stockpile when a ship comes"}};
    if (terms) {
        rows.emplace_back("laytime", text::fixed(y.laytime, 2) + " days a ship");
        rows.emplace_back(y.demurrage > 0 ? "demurrage" : "despatch",
                          text::fixed(std::abs(y.demurrage), 0) + " a year");
    }
    facts(io.out, rows);
    return ok;
}

}  // namespace bl::cli
