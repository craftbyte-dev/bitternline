#include "bitternline/check.hpp"

#include <algorithm>

#include "bitternline/activity.hpp"
#include "bitternline/brine.hpp"
#include "bitternline/capacity.hpp"
#include "bitternline/design.hpp"
#include "bitternline/path.hpp"
#include "bitternline/season.hpp"
#include "bitternline/text.hpp"
#include "bitternline/tide.hpp"

namespace bl::check {
namespace {

std::string be(double v) {
    return text::fixed(v, 1) + " Be";
}

}  // namespace

double intake_level(const works::Works& w) {
    for (const works::Pond* p : w.train()) {
        if (p->stage == works::Stage::intake && p->floor) {
            return *p->floor + p->depth;
        }
    }
    return w.gate ? w.gate->sill : 0;
}

std::vector<Finding> review(const works::Works& w) {
    using works::Stage;
    std::vector<Finding> out;
    double salt = path::onset(Mineral::halite, {25, w.intake}).value_or(25.4);
    double bittern = path::onset(Mineral::epsomite, {25, w.intake}).value_or(35);
    for (const works::Pond* p : w.train()) {
        auto say = [&](const std::string& m) { out.push_back({p->name, m}); };
        bool before = p->stage == Stage::intake || p->stage == Stage::concentrator;
        if (before && p->out > salt + 0.1) {
            say("passes brine on at " + be(p->out) + ", past the " + be(salt) +
                " salt starts at, so it lays salt nobody harvests");
        }
        if (p->stage == Stage::crystallizer) {
            if (p->in < salt - 1.5) {
                say("takes brine in at " + be(p->in) + ", well short of the " + be(salt) +
                    " salt starts at, so gypsum comes down with its salt");
            }
            if (p->out > 30) {
                say("lets its bittern out at " + be(p->out) +
                    ", past 30 Be, where the magnesium in the brine fouls the salt");
            }
            if (p->out > bittern) {
                say("runs into the bittern salts, which start at " + be(bittern));
            }
            if (p->depth > 0.5 || p->depth < 0.1) {
                say("is worked " + text::fixed(100 * p->depth, 0) +
                    " cm deep; crystallizers work best from 10 to 50 cm");
            }
        } else if (p->depth > 1.5) {
            say("is worked " + text::fixed(p->depth, 2) +
                " m deep, which warms slowly and evaporates little more than a shallower pond");
        }
        if (p->seepage > 0.003) {
            say("loses " + text::fixed(1000 * p->seepage, 1) +
                " mm a day through its floor; a sound clay floor loses under 3");
        }
        for (const std::string& f : p->feeds) {
            const works::Pond& next = w.pond(f);
            if (static_cast<int>(next.stage) < static_cast<int>(p->stage)) {
                say("feeds " + next.name + ", a " + std::string(works::stage_name(next.stage)) +
                    ", from a later stage");
            }
        }
    }
    // ponds no other feeds, and where the crystallizers' bittern goes
    double intake = brine::baume(brine::gravity20(w.intake));
    bool idle_bittern = false;
    bool bittern_to_sea = false;
    for (const works::Pond& p : w.ponds) {
        bool fed = false;
        for (const works::Pond& q : w.ponds) {
            for (const std::string& f : q.feeds) {
                fed = fed || text::lower(f) == text::lower(p.name);
            }
        }
        if (!fed && p.stage == Stage::bittern) {
            out.push_back({p.name, "is a bittern pond no crystallizer lets its bittern into"});
            idle_bittern = true;
        } else if (!fed && p.stage != Stage::intake && p.in > intake + 1) {
            out.push_back({p.name, "takes brine in at " + be(p.in) +
                                       ", but no pond feeds it and the sea is only " + be(intake)});
        }
        if (p.stage == Stage::crystallizer && p.feeds.empty()) {
            bittern_to_sea = true;
        }
        if (p.stage == Stage::concentrator && p.depth < 0.15) {
            out.push_back({p.name, "is worked " + text::fixed(100 * p.depth, 0) +
                                       " cm deep, so a week of strong sun can dry it out"});
        }
    }
    // floor heights given for some ponds but not all
    std::size_t floored = 0;
    for (const works::Pond& p : w.ponds) {
        floored += p.floor ? 1 : 0;
    }
    if (floored > 0 && floored < w.ponds.size()) {
        for (const works::Pond& p : w.ponds) {
            if (!p.floor) {
                out.push_back({p.name, "gives no floor height, where " + std::to_string(floored) +
                                           " other ponds do"});
            }
        }
    }
    // crystallizers fed side by side should be near one size, or they fill and drain apart
    for (const works::Pond& p : w.ponds) {
        double largest = 0;
        for (const std::string& f : p.feeds) {
            const works::Pond& q = w.pond(f);
            if (q.stage == Stage::crystallizer) {
                largest = std::max(largest, q.area);
            }
        }
        for (const std::string& f : p.feeds) {
            const works::Pond& q = w.pond(f);
            if (q.stage == Stage::crystallizer && q.area < 0.5 * largest) {
                out.push_back({q.name,
                               "is under half the size of the crystallizers fed beside "
                               "it, so it fills and drains out of step with them"});
            }
        }
    }
    if (idle_bittern && bittern_to_sea) {
        out.push_back({"",
                       "crystallizers let their bittern to the sea while a bittern pond "
                       "stands idle"});
    }
    double crystallizers = w.area(Stage::crystallizer);
    if (crystallizers == 0) {
        out.push_back({"", "the works has no crystallizer, so it makes no salt"});
    } else {
        double share = crystallizers / w.total_area();
        if (share < 0.05 || share > 0.2) {
            out.push_back({"", "crystallizers are " + text::fixed(100 * share, 1) +
                                   " per cent of the works; most works keep them between 5 "
                                   "and 20"});
        }
    }
    return out;
}

std::vector<Finding> review(const works::Works& w, const climate::Climate& c) {
    std::vector<Finding> out = review(w);
    using works::Stage;
    path::Options po{25, w.intake};
    double crystal = activity::water_activity(path::brine_at(brine::from_baume(27), po));
    for (const works::Pond& p : w.ponds) {
        if (p.stage == Stage::crystallizer && design::net_evaporation(c, crystal) <= 0) {
            out.push_back({p.name, "dries less than the rain wets it over the year"});
        }
    }
    season::Season s = season::of(c, crystal);
    if (s.months > 0 && s.months < 4) {
        out.push_back(
            {"", "only " + std::to_string(s.months) + " months dry a crystallizer's brine here"});
    }
    if (w.area(Stage::crystallizer) > 0) {
        capacity::Capacity cap = capacity::of(w, c);
        if (cap.narrow_from <= brine::baume(brine::gravity20(w.intake)) + 1e-6) {
            for (const works::Pond& p : w.ponds) {
                if (p.stage == Stage::intake) {
                    out.push_back({p.name,
                                   "holds the whole works back; a larger intake would "
                                   "let it make more salt"});
                }
            }
        }
        if (w.gate) {
            double need = cap.seawater / 365;
            tide::Intake in = tide::intake(tide::of(w.sea.value_or(0), w.gate->tide), w.gate->sill,
                                           intake_level(w), w.gate->area);
            if (in.volume_mean < need) {
                out.push_back({"", "the tidal gate lets in " + text::fixed(in.volume_mean, 0) +
                                       " m3 a day and the works takes " + text::fixed(need, 0)});
            } else if (in.volume_least < need) {
                out.push_back({"", "at neaps the tidal gate lets in " +
                                       text::fixed(in.volume_least, 0) +
                                       " m3 a day, less than the works takes; the intake "
                                       "must carry it over"});
            }
        }
        // the bittern sent to each bittern pond against what the sun can take from it
        double c_out = 0;
        for (const works::Pond& p : w.ponds) {
            if (p.stage == Stage::crystallizer) {
                c_out = std::max(c_out, p.out);
            }
        }
        double bittern = path::evaporate({c_out}, po).back().volume * cap.seawater;
        double room = 0;
        for (const works::Pond& p : w.ponds) {
            if (p.stage == Stage::bittern) {
                double aw = activity::water_activity(
                    path::brine_at(brine::from_baume((p.in + p.out) / 2), po));
                room += std::max(0.0, design::net_evaporation(c, aw)) * p.area;
            }
        }
        if (room > 0 && room < 0.5 * bittern) {
            out.push_back({"", "has bittern ponds that dry only " + text::fixed(room, 0) +
                                   " of the " + text::fixed(bittern, 0) +
                                   " m3 of bittern a year; the rest spills to the sea"});
        }
    }
    return out;
}

}  // namespace bl::check
