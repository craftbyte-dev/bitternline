#include "bitternline/expand.hpp"

#include "bitternline/capacity.hpp"
#include "bitternline/error.hpp"
#include "bitternline/text.hpp"

namespace bl::expand {

Plan to(const works::Works& w, const climate::Climate& c, double target) {
    if (!(target > 0)) {
        throw DesignError("a works is grown to make more than no salt");
    }
    Plan p{w, {}, capacity::of(w, c).salt};
    for (int step = 0; step < 100 && p.salt < target; ++step) {
        capacity::Capacity cap = capacity::of(p.grown, c);
        double mid = (cap.narrow_from + cap.narrow_to) / 2;
        bool grew = false;
        for (works::Pond& pond : p.grown.ponds) {
            // a pond nothing feeds starts at the intake's strength, whatever its file says
            double from = pond.stage == works::Stage::intake ? 0 : pond.in;
            if (pond.stage != works::Stage::bittern && from - 1e-9 <= mid &&
                mid <= pond.out + 1e-9) {
                p.added[pond.name] += pond.area * 0.1;
                pond.area *= 1.1;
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

}  // namespace bl::expand
