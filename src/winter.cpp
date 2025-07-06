#include "bitternline/winter.hpp"

#include <algorithm>
#include <cmath>
#include <string>

#include "bitternline/activity.hpp"
#include "bitternline/brine.hpp"
#include "bitternline/error.hpp"
#include "bitternline/path.hpp"
#include "bitternline/season.hpp"

namespace bl::winter {

Store over(const climate::Climate& c, double baume, double depth, int from, int to,
           double celsius) {
    if (!(baume >= 1 && baume <= saturated)) {
        throw DesignError("stored brine is from 1 to 29.5 Be");
    }
    if (!(depth >= 0.05 && depth <= 10)) {
        throw DesignError("brine is stored from 0.05 to 10 m deep");
    }
    if (from < 1 || from > 12 || to < 1 || to > 12) {
        throw DesignError("a store runs between months 1 to 12");
    }
    path::Options po{celsius};
    double cap = brine::from_baume(saturated);
    double salinity = brine::from_baume(baume);
    // kilograms a square metre of brine, and of the salts in it
    double mass = brine::density(salinity, celsius) * depth;
    double salts = mass * salinity / 1000;
    Store s{{}, baume, depth, baume, depth, 0};
    int n = (to - from + 12) % 12 + 1;
    for (int i = 0; i < n; ++i) {
        int m = (from - 1 + i) % 12 + 1;
        double aw = activity::water_activity(path::brine_at(salinity, po));
        season::Season here = season::of(c, aw);
        auto at = static_cast<std::size_t>(m - 1);
        double rain = here.rain[at];
        double sun = here.evaporation[at];
        mass += 1000 * (rain - sun);
        if (mass <= salts * 1.05) {
            throw DesignError("the sun dries the store out in " +
                              std::string(climate::month_name(m)));
        }
        salinity = 1000 * salts / mass;
        if (salinity > cap) {
            // the brine past saturation lays its excess down and stays saturated
            double keep = cap / 1000 * (mass - salts) / (1 - cap / 1000);
            s.laid += salts - keep;
            mass -= salts - keep;
            salts = keep;
            salinity = cap;
        }
        double d = mass / brine::density(salinity, celsius);
        s.months.push_back({m, rain, sun, d, brine::baume(brine::gravity20(salinity))});
    }
    s.baume_to = s.months.back().baume;
    s.depth_to = s.months.back().depth;
    return s;
}

Store over(const climate::Climate& c, double baume, double depth) {
    double aw = activity::water_activity(path::brine_at(brine::from_baume(27)));
    season::Season dry = season::of(c, aw);
    if (dry.months == 0) {
        throw DesignError("no month dries a crystallizer's brine here, so nothing is stored for");
    }
    if (dry.months == 12) {
        throw DesignError("a crystallizer's brine dries the year round here, so needs no store");
    }
    return over(c, baume, depth, dry.last % 12 + 1, (dry.first + 10) % 12 + 1);
}

double depth_for(const climate::Climate& c, double baume, double least, int from, int to,
                 double celsius) {
    if (!(least > 0 && least <= baume)) {
        throw DesignError("the strength to keep is more than nothing and no more than stored");
    }
    auto keeps = [&](double d) {
        try {
            return over(c, baume, d, from, to, celsius).baume_to >= least - 1e-9;
        } catch (const DesignError&) {
            return false;
        }
    };
    if (!keeps(10)) {
        throw DesignError("ten metres of brine do not keep its strength through the wet months");
    }
    int lo = 5;
    int hi = 1000;  // centimetres
    if (keeps(lo / 100.0)) {
        return lo / 100.0;
    }
    while (hi - lo > 1) {
        int mid = (lo + hi) / 2;
        (keeps(mid / 100.0) ? hi : lo) = mid;
    }
    return hi / 100.0;
}

}  // namespace bl::winter
