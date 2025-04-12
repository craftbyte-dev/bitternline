#include <optional>
#include <string>

#include "bitternline/cli.hpp"
#include "bitternline/grade.hpp"
#include "bitternline/iodize.hpp"
#include "bitternline/purity.hpp"
#include "bitternline/text.hpp"
#include "bitternline/wash.hpp"
#include "commands.hpp"

namespace bl::cli {

int grade_command(Args& args, Streams& io) {
    double from = 25.7;
    double to = 29;
    if (auto w = args.option("crystallize")) {
        std::tie(from, to) = window(*w);
    }
    purity::Options po;
    po.retained = percent(args, "retained", po.retained);
    auto washed_in = args.option("wash");
    bool as_json = args.flag("json");
    args.finish(0, 0);
    purity::Salt s = purity::of_crust(from, to, po);
    if (washed_in) {
        auto liquor = wash::liquor_named(*washed_in);
        if (!liquor) {
            throw UsageError("--wash is brine, seawater or fresh, not " + *washed_in);
        }
        wash::Options wo;
        wo.liquor = *liquor;
        s = wash::wash(s, wo).salt;
    }
    int met = 0;
    json::Value list = json::Value::array();
    text::Table t({"grade", "meets", "short of it by"});
    for (const grade::Grade& g : grade::all()) {
        std::vector<std::string> why = grade::short_of(s, g);
        std::string joined;
        for (const std::string& w : why) {
            joined += (joined.empty() ? "" : "; ") + w;
        }
        met += why.empty() ? 1 : 0;
        t.row({std::string(g.name), why.empty() ? "yes" : "no", joined});
        json::Value r = json::Value::object();
        json::Value reasons = json::Value::array();
        for (const std::string& w : why) {
            reasons.add(w);
        }
        r.put("grade", std::string(g.name)).put("meets", why.empty()).put("short_of", reasons);
        list.add(r);
    }
    if (as_json) {
        json::Value v = document("grade");
        v.put("sodium_chloride_percent", 100 * s.sodium_chloride)
            .put("washed", washed_in ? *washed_in : std::string("no"))
            .put("grades", list);
        io.out << v.str();
        return met ? ok : findings;
    }
    io.out << "salt of " << text::fixed(100 * s.sodium_chloride, 2) << " per cent sodium chloride"
           << (washed_in ? ", washed in " + *washed_in : std::string(", unwashed")) << "\n\n"
           << t.str();
    return met ? ok : findings;
}

int iodize_command(Args& args, Streams& io) {
    auto ppm = args.number("iodine");
    iodize::Form form = iodize::Form::iodate;
    if (auto f = args.option("form")) {
        auto named = iodize::form_named(*f);
        if (!named) {
            throw UsageError("--form is KIO3 or KI, not " + *f);
        }
        form = *named;
    }
    double strength = percent(args, "solution", 0.05);
    double rate = args.number("rate").value_or(10);
    double hours = args.number("hours").value_or(16);
    std::optional<double> loss;
    if (auto l = args.number("loss")) {
        if (!(*l >= 0 && *l < 100)) {
            throw UsageError("--loss is a percentage from 0 up to 100");
        }
        loss = *l / 100;
    }
    bool as_json = args.flag("json");
    args.finish(0, 0);
    if (!ppm) {
        throw UsageError("give the --iodine wanted at the table, in parts per million");
    }
    iodize::Dose d = iodize::plan(*ppm, form, strength, rate, hours, loss);
    std::string compound = form == iodize::Form::iodate ? "potassium iodate" : "potassium iodide";
    if (as_json) {
        json::Value v = document("iodize");
        v.put("iodine_ppm", *ppm)
            .put("form", form == iodize::Form::iodate ? "KIO3" : "KI")
            .put("compound_g_per_t", 1000 * d.compound)
            .put("solution_l_per_t", d.solution)
            .put("solution_l_per_h", d.litres_an_hour)
            .put("compound_kg_per_day", d.compound_a_day);
        io.out << v.str();
        return ok;
    }
    facts(io.out,
          {
              {"compound", text::fixed(1000 * d.compound, 1) + " g of " + compound + " a tonne"},
              {"solution", text::fixed(d.solution, 2) + " L a tonne at " +
                               text::fixed(100 * strength, 1) + " per cent"},
              {"dosing pump", text::fixed(d.litres_an_hour, 1) + " L an hour at " +
                                  text::fixed(rate, 1) + " t an hour"},
              {"a day", text::fixed(d.compound_a_day, 2) + " kg of " + compound + " in " +
                            text::fixed(hours, 0) + " hours"},
          });
    return ok;
}

}  // namespace bl::cli
