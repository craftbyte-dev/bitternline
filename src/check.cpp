#include "bitternline/check.hpp"

#include "bitternline/brine.hpp"
#include "bitternline/path.hpp"
#include "bitternline/text.hpp"

namespace bl::check {
namespace {

std::string be(double v) {
    return text::fixed(v, 1) + " Be";
}

}  // namespace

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

}  // namespace bl::check
