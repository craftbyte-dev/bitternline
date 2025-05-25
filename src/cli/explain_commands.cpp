#include <string>
#include <vector>

#include "bitternline/cli.hpp"
#include "bitternline/text.hpp"
#include "bitternline/topics.hpp"
#include "commands.hpp"

namespace bl::cli {

int explain_command(Args& args, Streams& io) {
    bool every = args.flag("all");
    bool as_json = args.flag("json");
    auto search = args.option("search");
    std::vector<std::string> words = args.finish(0, 1);
    std::vector<topics::Topic> chosen;
    if (search) {
        if (!words.empty()) {
            throw UsageError("give a topic or --search, not both");
        }
        chosen = topics::search(*search);
        if (chosen.empty() && !as_json) {
            io.out << "no topic mentions " << *search << "\n";
            return ok;
        }
        if (!as_json) {
            text::Table t({"topic", "about"});
            for (const topics::Topic& x : chosen) {
                t.row({std::string(x.name), std::string(x.title)});
            }
            io.out << t.str();
            return ok;
        }
    } else if (!words.empty()) {
        auto t = topics::find(words[0]);
        if (!t) {
            std::vector<std::string> names;
            for (const topics::Topic& x : topics::all()) {
                names.emplace_back(x.name);
            }
            auto near = text::nearest(words[0], names);
            throw UsageError("no topic " + words[0] +
                             (near ? "; did you mean " + *near + "?" : std::string()));
        }
        chosen.push_back(*t);
    } else if (every || as_json) {
        chosen = topics::all();
    }
    if (as_json) {
        json::Value v = document("topics");
        json::Value list = json::Value::array();
        for (const topics::Topic& t : chosen) {
            json::Value r = json::Value::object();
            r.put("name", std::string(t.name))
                .put("title", std::string(t.title))
                .put("text", std::string(t.text));
            list.add(r);
        }
        v.put("topics", list);
        io.out << v.str();
        return ok;
    }
    if (chosen.empty()) {
        text::Table t({"topic", "about"});
        for (const topics::Topic& x : topics::all()) {
            t.row({std::string(x.name), std::string(x.title)});
        }
        io.out << t.str() << "\nbitternline explain TOPIC prints a note.\n";
        return ok;
    }
    for (std::size_t i = 0; i < chosen.size(); ++i) {
        io.out << (i ? "\n" : "") << chosen[i].title << "\n\n" << chosen[i].text << "\n";
    }
    return ok;
}

}  // namespace bl::cli
