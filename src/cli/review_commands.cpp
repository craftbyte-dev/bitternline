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
#include "bitternline/report.hpp"
#include "bitternline/sensitivity.hpp"
#include "bitternline/svg.hpp"
#include "bitternline/text.hpp"
#include "bitternline/works.hpp"
#include "commands.hpp"

namespace bl::cli {

int check_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    bool weather = args.flag("weather");
    auto climate_path = args.option("climate");
    std::vector<std::string> words = args.finish(1, 1);
    works::Works w = works::load(words[0]);
    std::vector<check::Finding> found = weather || climate_path
                                            ? check::review(w, works_climate(w, climate_path))
                                            : check::review(w);
    std::string name = w.name.empty() ? words[0] : w.name;
    if (as_json) {
        json::Value v = document("check");
        json::Value list = json::Value::array();
        for (const check::Finding& f : found) {
            json::Value r = json::Value::object();
            r.put("pond", f.pond).put("message", f.message);
            list.add(r);
        }
        v.put("works", w.name).put("findings", list);
        io.out << v.str();
        return found.empty() ? ok : findings;
    }
    if (found.empty()) {
        io.out << name << ": nothing to look at\n";
        return ok;
    }
    io.out << name << ":\n";
    for (const check::Finding& f : found) {
        io.out << "  " << (f.pond.empty() ? "the works" : "pond " + f.pond) << " " << f.message
               << "\n";
    }
    return findings;
}

int report_command(Args& args, Streams& io) {
    auto climate_path = args.option("climate");
    auto out = args.option("out");
    std::vector<std::string> words = args.finish(1, 1);
    works::Works w = works::load(words[0]);
    std::string md = report::markdown(w, works_climate(w, climate_path));
    if (out) {
        save(*out, md);
        return ok;
    }
    io.out << md;
    return ok;
}

int biology_command(Args& args, Streams& io) {
    bool as_json = args.flag("json");
    std::vector<std::string> words = args.finish(0, 1);
    json::Value v = document("biology");
    if (words.empty()) {
        text::Table t({"life", "from Be", "to Be", "what it does"});
        json::Value list = json::Value::array();
        for (const biology::Life& l : biology::all()) {
            // grams in a litre, read back as degrees Baume at 20 C
            auto be = [](double gl) {
                return brine::baume(brine::gravity20(brine::from_grams_per_litre(gl)));
            };
            t.row({std::string(l.name), text::fixed(be(l.from), 1), text::fixed(be(l.to), 1),
                   std::string(l.role)});
            json::Value r = json::Value::object();
            r.put("life", std::string(l.name))
                .put("from_g_per_l", l.from)
                .put("to_g_per_l", l.to)
                .put("role", std::string(l.role));
            list.add(r);
        }
        if (as_json) {
            v.put("life", list);
            io.out << v.str();
            return ok;
        }
        io.out << t.str();
        return ok;
    }
    works::Works w = works::load(words[0]);
    text::Table t({"pond", "mean Be", "g/L", "life"});
    json::Value list = json::Value::array();
    for (const works::Pond* p : w.train()) {
        double be = (p->in + p->out) / 2;
        double gl = brine::grams_per_litre(brine::from_baume(be), 20);
        std::string names;
        json::Value lives = json::Value::array();
        for (const biology::Life& l : biology::living(gl)) {
            names += (names.empty() ? "" : ", ") + std::string(l.name);
            lives.add(std::string(l.name));
        }
        t.row({p->name, text::fixed(be, 1), text::fixed(gl, 0), names});
        json::Value r = json::Value::object();
        r.put("pond", p->name).put("baume", be).put("g_per_l", gl).put("life", lives);
        list.add(r);
    }
    if (as_json) {
        v.put("works", w.name).put("ponds", list);
        io.out << v.str();
        return ok;
    }
    io.out << t.str();
    return ok;
}

int sensitivity_command(Args& args, Streams& io) {
    auto climate_path = args.option("climate");
    bool as_json = args.flag("json");
    bool csv = args.flag("csv");
    std::vector<std::string> words = args.finish(1, 1);
    works::Works w = works::load(words[0]);
    std::vector<sensitivity::Case> cases = sensitivity::cases(w, works_climate(w, climate_path));
    if (as_json) {
        json::Value v = document("sensitivity");
        json::Value list = json::Value::array();
        for (const sensitivity::Case& x : cases) {
            json::Value r = json::Value::object();
            r.put("change", x.change).put("salt_t", x.salt / 1000).put("against", x.against);
            list.add(r);
        }
        v.put("works", w.name).put("cases", list);
        io.out << v.str();
        return ok;
    }
    text::Table t({"change", "salt t", "against it %"});
    for (const sensitivity::Case& x : cases) {
        t.row({x.change, text::fixed(x.salt / 1000, 0),
               x.change == cases.front().change ? "" : text::fixed(100 * x.against, 1)});
    }
    if (csv) {
        io.out << t.csv();
        return ok;
    }
    io.out << (w.name.empty() ? words[0] : w.name) << ", the salt it can make under each change\n\n"
           << t.str();
    return ok;
}

}  // namespace bl::cli
