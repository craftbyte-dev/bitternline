#include "bitternline/works.hpp"

#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>

#include "bitternline/brine.hpp"
#include "bitternline/error.hpp"
#include "bitternline/ini.hpp"
#include "bitternline/text.hpp"
#include "bitternline/units.hpp"

namespace bl::works {
namespace {

constexpr std::array<std::string_view, 4> stage_names{"intake", "concentrator", "crystallizer",
                                                      "bittern"};

double quantity(const ini::Section& s, const std::string& key, units::Kind kind) {
    try {
        return units::parse(s.get(key), kind);
    } catch (const InputError& e) {
        throw InputError(key + ": " + e.detail(), s.line(key));
    }
}

double strength(const ini::Section& s, const std::string& key) {
    try {
        return brine::parse_strength(s.get(key));
    } catch (const InputError& e) {
        throw InputError(key + ": " + e.detail(), s.line(key));
    }
}

double baume_of(double salinity) {
    return brine::baume(brine::gravity20(salinity));
}

void need(const ini::Section& s, const std::vector<std::string>& keys) {
    for (const std::string& k : keys) {
        if (!s.has(k)) {
            throw InputError("[" + s.written() + "] needs " + k, s.line());
        }
    }
}

Pond read_pond(const ini::Section& s) {
    s.only({"stage", "area", "depth", "in", "out", "feeds", "seepage", "floor", "note"});
    need(s, {"stage", "area", "depth", "in", "out"});
    Pond p;
    p.name = s.written().substr(5);
    p.line = s.line();
    auto stage = stage_named(s.get("stage"));
    if (!stage) {
        std::vector<std::string> names(stage_names.begin(), stage_names.end());
        auto near = text::nearest(s.get("stage"), names);
        throw InputError("stage is intake, concentrator, crystallizer or bittern, not " +
                             s.get("stage") +
                             (near ? "; did you mean " + *near + "?" : std::string()),
                         s.line("stage"));
    }
    p.stage = *stage;
    p.area = quantity(s, "area", units::Kind::area);
    if (!(p.area > 0)) {
        throw InputError("a pond's area is more than nothing", s.line("area"));
    }
    p.depth = quantity(s, "depth", units::Kind::length);
    if (!(p.depth > 0 && p.depth <= 3)) {
        throw InputError("a pond is worked more than nothing deep and at most 3 m",
                         s.line("depth"));
    }
    p.in = baume_of(strength(s, "in"));
    p.out = baume_of(strength(s, "out"));
    if (!(p.out > p.in)) {
        throw InputError("brine leaves a pond stronger than it came in, not at " +
                             text::fixed(p.out, 1) + " Be after " + text::fixed(p.in, 1),
                         s.line("out"));
    }
    for (const std::string& f : text::split(s.get("feeds"), ',')) {
        if (f.empty()) {
            throw InputError("feeds is a list of pond names", s.line("feeds"));
        }
        p.feeds.push_back(f);
    }
    if (s.has("floor")) {
        double f = quantity(s, "floor", units::Kind::length);
        if (!(f > -50 && f < 50)) {
            throw InputError("floor is a height from -50 to 50 m about the works' datum",
                             s.line("floor"));
        }
        p.floor = f;
    }
    p.note = s.get("note");
    p.seepage = 0;
    if (s.has("seepage")) {
        std::string w = s.get("seepage");
        if (w.size() > 2 && text::lower(w.substr(w.size() - 2)) == "/d") {
            w = w.substr(0, w.size() - 2);
        }
        try {
            p.seepage = units::parse(w, units::Kind::depth);
        } catch (const InputError& e) {
            throw InputError("seepage: " + e.detail(), s.line("seepage"));
        }
        if (!(p.seepage >= 0 && p.seepage < 0.05)) {
            throw InputError("seepage is a depth a day from nothing to 50 mm", s.line("seepage"));
        }
    }
    return p;
}

}  // namespace

std::string_view stage_name(Stage s) {
    return stage_names[static_cast<std::size_t>(s)];
}

std::optional<Stage> stage_named(std::string_view name) {
    std::string w = text::lower(text::trim(name));
    for (std::size_t i = 0; i < stage_names.size(); ++i) {
        if (stage_names[i] == w) {
            return static_cast<Stage>(i);
        }
    }
    return std::nullopt;
}

const Pond& Works::pond(std::string_view called) const {
    for (const Pond& p : ponds) {
        if (text::lower(p.name) == text::lower(called)) {
            return p;
        }
    }
    throw InputError("no pond " + std::string(called));
}

std::vector<const Pond*> Works::train() const {
    // Kahn's order: a pond comes once every pond feeding it has, ties in the file's order
    std::map<std::string, int> feeders;
    for (const Pond& p : ponds) {
        feeders[text::lower(p.name)];
        for (const std::string& f : p.feeds) {
            feeders[text::lower(f)] += 1;
        }
    }
    std::vector<const Pond*> out;
    std::vector<bool> placed(ponds.size(), false);
    while (out.size() < ponds.size()) {
        bool moved = false;
        for (std::size_t i = 0; i < ponds.size(); ++i) {
            if (placed[i] || feeders[text::lower(ponds[i].name)] > 0) {
                continue;
            }
            placed[i] = true;
            moved = true;
            out.push_back(&ponds[i]);
            for (const std::string& f : ponds[i].feeds) {
                feeders[text::lower(f)] -= 1;
            }
            break;
        }
        if (!moved) {
            for (std::size_t i = 0; i < ponds.size(); ++i) {
                if (!placed[i]) {
                    throw InputError("brine goes round in a loop through pond " + ponds[i].name,
                                     ponds[i].line);
                }
            }
        }
    }
    return out;
}

double Works::area(Stage s) const {
    double sum = 0;
    for (const Pond& p : ponds) {
        if (p.stage == s) {
            sum += p.area;
        }
    }
    return sum;
}

double Works::total_area() const {
    double sum = 0;
    for (const Pond& p : ponds) {
        sum += p.area;
    }
    return sum;
}

namespace {

void branch(const Works& w, const Pond& p, const std::string& lead, bool last,
            std::vector<std::string>& drawn, std::string& out) {
    bool seen = std::find(drawn.begin(), drawn.end(), p.name) != drawn.end();
    out += lead +
           (lead.empty() ? ""
            : last       ? "`-- "
                         : "|-- ") +
           p.name + "  " + std::string(stage_name(p.stage)) + " " + text::fixed(p.in, 1) + "-" +
           text::fixed(p.out, 1) + " Be" + (seen ? ", met above" : "") +
           (p.note.empty() || seen ? "" : "  (" + p.note + ")") + "\n";
    if (seen) {
        return;
    }
    drawn.push_back(p.name);
    std::string next = lead + (lead.empty() ? "" : last ? "    " : "|   ");
    if (lead.empty()) {
        next = "  ";
    }
    for (std::size_t i = 0; i < p.feeds.size(); ++i) {
        branch(w, w.pond(p.feeds[i]), next, i + 1 == p.feeds.size(), drawn, out);
    }
}

}  // namespace

std::string tree(const Works& w) {
    std::string out;
    std::vector<std::string> drawn;
    for (const Pond* p : w.train()) {
        bool fed = false;
        for (const Pond& q : w.ponds) {
            for (const std::string& f : q.feeds) {
                fed = fed || text::lower(f) == text::lower(p->name);
            }
        }
        if (!fed) {
            branch(w, *p, "", true, drawn, out);
        }
    }
    return out;
}

Works parse(std::string_view text, const std::string& folder) {
    Works w;
    w.intake = brine::seawater_salinity;
    w.production = 0;
    bool seen = false;
    for (const ini::Section& s : ini::parse(text)) {
        if (s.name() == "works") {
            if (seen) {
                throw InputError("[works] is given twice", s.line());
            }
            seen = true;
            s.only({"name", "climate", "intake", "production", "sea", "tide", "sill", "gate"});
            int given = s.has("tide") + s.has("sill") + s.has("gate");
            if (given > 0 && given < 3) {
                throw InputError("a tidal gate is given by its tide, sill and gate together",
                                 s.line());
            }
            if (given == 3) {
                Gate g{{},
                       quantity(s, "sill", units::Kind::length),
                       quantity(s, "gate", units::Kind::area)};
                for (const std::string& a : text::split(s.get("tide"), ',')) {
                    double v = -1;
                    try {
                        v = units::parse(a, units::Kind::length);
                    } catch (const InputError&) {
                        v = -1;
                    }
                    if (!(v >= 0 && v <= 10)) {
                        throw InputError("tide is a list of amplitudes, from 0 to 10 m",
                                         s.line("tide"));
                    }
                    g.tide.push_back(v);
                }
                if (g.tide.empty() || g.tide.size() > 4) {
                    throw InputError("tide gives the M2 amplitude, then S2, K1 and O1 if known",
                                     s.line("tide"));
                }
                if (!(g.sill > -50 && g.sill < 50)) {
                    throw InputError("sill is a level from -50 to 50 m about the works' datum",
                                     s.line("sill"));
                }
                if (!(g.area > 0)) {
                    throw InputError("gate is an opening of more than nothing", s.line("gate"));
                }
                w.gate = g;
            }
            if (s.has("sea")) {
                double sea = quantity(s, "sea", units::Kind::length);
                if (!(sea > -50 && sea < 50)) {
                    throw InputError("sea is a level from -50 to 50 m about the works' datum",
                                     s.line("sea"));
                }
                w.sea = sea;
            }
            w.name = s.get("name");
            if (s.has("climate")) {
                std::filesystem::path c(s.get("climate"));
                w.climate =
                    (c.is_relative() && !folder.empty() ? std::filesystem::path(folder) / c : c)
                        .generic_string();
            }
            if (s.has("intake")) {
                w.intake = strength(s, "intake");
            }
            if (s.has("production")) {
                w.production = quantity(s, "production", units::Kind::mass);
                if (!(w.production > 0)) {
                    throw InputError("production is more than nothing", s.line("production"));
                }
            }
        } else if (s.name().rfind("pond ", 0) == 0 && s.name().size() > 5) {
            Pond p = read_pond(s);
            for (const Pond& q : w.ponds) {
                if (text::lower(q.name) == text::lower(p.name)) {
                    throw InputError("pond " + p.name + " is given twice", s.line());
                }
            }
            w.ponds.push_back(p);
        } else {
            throw InputError(
                "a works file has [works] and [pond NAME] sections, not [" + s.written() + "]",
                s.line());
        }
    }
    if (w.ponds.empty()) {
        throw InputError("a works has at least one [pond NAME]");
    }
    for (const Pond& p : w.ponds) {
        for (const std::string& f : p.feeds) {
            const Pond* next = nullptr;
            for (const Pond& q : w.ponds) {
                if (text::lower(q.name) == text::lower(f)) {
                    next = &q;
                }
            }
            if (!next) {
                std::vector<std::string> names;
                for (const Pond& q : w.ponds) {
                    names.push_back(q.name);
                }
                auto near = text::nearest(f, names);
                throw InputError("pond " + p.name + " feeds " + f + ", which is not a pond" +
                                     (near ? "; did you mean " + *near + "?" : std::string()),
                                 p.line);
            }
            if (std::abs(next->in - p.out) > 0.5) {
                throw InputError("pond " + next->name + " takes brine in at " +
                                     text::fixed(next->in, 1) + " Be but " + p.name +
                                     " passes it on at " + text::fixed(p.out, 1),
                                 next->line);
            }
        }
    }
    w.train();
    return w;
}

Works load(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        throw InputError("cannot read " + path);
    }
    std::ostringstream text;
    text << in.rdbuf();
    try {
        return parse(text.str(), std::filesystem::path(path).parent_path().generic_string());
    } catch (const InputError& e) {
        throw e.from(path);
    }
}

}  // namespace bl::works
