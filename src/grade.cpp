#include "bitternline/grade.hpp"

#include "bitternline/text.hpp"

namespace bl::grade {
namespace {

std::string pc(double share, int places) {
    return text::fixed(100 * share, places) + " %";
}

}  // namespace

const std::vector<Grade>& all() {
    static const std::vector<Grade> grades{
        {"stock and hides", 0.94, 1, 1, 1, 0.01},
        {"road de-icing", 0.95, 1, 1, 1, 1},
        {"food", 0.97, 1, 1, 1, 1},
        {"water softener", 0.995, 1, 1, 1, 0.001},
        {"chlor-alkali feed", 0.99, 0.001, 0.0005, 0.003, 1},
    };
    return grades;
}

std::vector<std::string> short_of(const purity::Salt& s, const Grade& g) {
    std::vector<std::string> out;
    if (s.sodium_chloride < g.least_sodium_chloride) {
        out.push_back("sodium chloride " + pc(s.sodium_chloride, 2) + " under " +
                      pc(g.least_sodium_chloride, 1));
    }
    auto most = [&](double v, double limit, const char* what) {
        if (limit < 1 && v > limit) {
            out.push_back(std::string(what) + " " + pc(v, 3) + " over " + pc(limit, 2));
        }
    };
    most(s.calcium, g.most_calcium, "calcium");
    most(s.magnesium, g.most_magnesium, "magnesium");
    most(s.sulphate, g.most_sulphate, "sulphate");
    most(s.insoluble, g.most_insoluble, "insoluble");
    return out;
}

}  // namespace bl::grade
