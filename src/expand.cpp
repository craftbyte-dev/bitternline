#include "bitternline/expand.hpp"

#include <algorithm>

#include "bitternline/capacity.hpp"
#include "bitternline/error.hpp"
#include "bitternline/text.hpp"

namespace bl::expand {

Plan to(const works::Works& w, const climate::Climate& c, double target, double step) {
    if (!(target > 0)) {
        throw DesignError("a works is grown to make more than no salt");
    }
    if (!(step >= 0.01 && step <= 1)) {
        throw DesignError("a works is grown by steps of 1 to 100 per cent");
    }
    Plan p{w, {}, capacity::of(w, c).salt};
    for (int n = 0; n < 100 && p.salt < target; ++n) {
        capacity::Capacity cap = capacity::of(p.grown, c);
        double mid = (cap.narrow_from + cap.narrow_to) / 2;
        bool grew = false;
        for (works::Pond& pond : p.grown.ponds) {
            // a pond nothing feeds starts at the intake's strength, whatever its file says
            double from = pond.stage == works::Stage::intake ? 0 : pond.in;
            if (pond.stage != works::Stage::bittern && from - 1e-9 <= mid &&
                mid <= pond.out + 1e-9) {
                p.added[pond.name] += pond.area * step;
                pond.area *= 1 + step;
                grew = true;
            }
        }
        if (!grew) {
            throw DesignError("no pond works the band of strengths that holds the works back");
        }
        p.salt = capacity::of(p.grown, c).salt;
    }
    if (p.salt < target) {
        throw DesignError("a hundred steps of growth do not bring the works to " +
                          text::fixed(target / 1000, 0) + " t a year");
    }
    return p;
}

std::vector<Lining> linings(const works::Works& w, const climate::Climate& c, double lined) {
    if (!(lined >= 0)) {
        throw DesignError("a lined floor loses no less than nothing");
    }
    std::vector<Lining> out;
    for (std::size_t i = 0; i < w.ponds.size(); ++i) {
        const works::Pond& p = w.ponds[i];
        if (p.stage == works::Stage::bittern || p.seepage <= lined) {
            continue;
        }
        works::Works better = w;
        better.ponds[i].seepage = lined;
        out.push_back({p.name, capacity::of(better, c).salt});
    }
    std::stable_sort(out.begin(), out.end(),
                     [](const Lining& a, const Lining& b) { return a.salt > b.salt; });
    return out;
}

}  // namespace bl::expand
