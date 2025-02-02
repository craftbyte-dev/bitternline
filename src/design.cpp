#include "bitternline/design.hpp"

#include <string>

#include "bitternline/activity.hpp"
#include "bitternline/brine.hpp"
#include "bitternline/error.hpp"
#include "bitternline/evaporation.hpp"
#include "bitternline/path.hpp"
#include "bitternline/text.hpp"

namespace bl::design {

double net_evaporation(const climate::Climate& c, double aw, double albedo) {
    double sum = 0;
    for (int m = 1; m <= 12; ++m) {
        double e = evaporation::penman(c, m, aw, albedo).total;
        sum += std::max(0.0, e) * climate::days_in(m);
    }
    return sum - c.annual_rain();
}

double Plan::total_area() const {
    double sum = 0;
    for (const Stage& s : stages) {
        sum += s.area;
    }
    return sum;
}

double Plan::crystallizer_area() const {
    double sum = 0;
    for (const Stage& s : stages) {
        if (s.crystallizer) {
            sum += s.area;
        }
    }
    return sum;
}

Plan plan(const climate::Climate& c, double production, const Options& o) {
    if (!(production > 0)) {
        throw DesignError("a works is laid out to make more than no salt");
    }
    path::Options po{o.celsius, o.intake};
    double intake_be = brine::baume(brine::gravity20(o.intake));
    // every boundary of the train, with the strength halfway through each stage between them
    std::vector<double> bounds{intake_be};
    for (double m : o.marks) {
        bounds.push_back(m);
    }
    bounds.push_back(o.crystallize_in);
    bounds.push_back(o.crystallize_out);
    for (std::size_t i = 1; i < bounds.size(); ++i) {
        if (!(bounds[i] > bounds[i - 1])) {
            throw DesignError("the train's strengths rise from the intake's " +
                              text::fixed(intake_be, 1) + " Be, but " + text::fixed(bounds[i], 1) +
                              " comes after " + text::fixed(bounds[i - 1], 1));
        }
    }
    std::vector<double> marks;
    for (std::size_t i = 1; i < bounds.size(); ++i) {
        marks.push_back((bounds[i - 1] + bounds[i]) / 2);
        marks.push_back(bounds[i]);
    }
    std::vector<path::Stage> walk = path::evaporate(marks, po);
    // walk[0] is the intake; walk[2i+1] is halfway through stage i and walk[2i+2] its end
    const path::Stage& last = walk.back();
    Deposit laid{};
    for (std::size_t k = 0; k < mineral_count; ++k) {
        laid[k] = walk[walk.size() - 2].laid[k] + last.laid[k];
    }
    double salt =
        laid[static_cast<std::size_t>(Mineral::halite)] * molar_mass(Mineral::halite) / 1000;
    if (!(salt > 0)) {
        throw DesignError("no salt comes out between " + text::fixed(o.crystallize_in, 1) +
                          " and " + text::fixed(o.crystallize_out, 1) + " Be");
    }
    Plan p;
    p.salt_per_m3 = salt;
    p.seawater = production / salt;
    for (std::size_t k = 0; k < mineral_count; ++k) {
        p.with_salt[k] = laid[k] * p.seawater;
    }
    p.with_salt[static_cast<std::size_t>(Mineral::halite)] = 0;
    p.bittern = last.volume * p.seawater;
    for (std::size_t i = 0; i + 1 < bounds.size(); ++i) {
        const path::Stage& mid = walk[2 * i + 1];
        const path::Stage& end = walk[2 * i + 2];
        double start_water = walk[2 * i].evaporated;
        Stage s;
        s.from = bounds[i];
        s.to = bounds[i + 1];
        s.crystallizer = i + 2 == bounds.size();
        s.water = (end.evaporated - start_water) / 1000;
        s.activity = activity::water_activity(mid.brine);
        s.evaporation = net_evaporation(c, s.activity, o.albedo);
        if (!(s.evaporation > 0)) {
            throw DesignError("rain on the ponds from " + text::fixed(s.from, 1) + " to " +
                              text::fixed(s.to, 1) +
                              " Be outweighs what the sun takes from them over the year");
        }
        s.area = s.water * p.seawater / s.evaporation;
        p.stages.push_back(s);
    }
    return p;
}

}  // namespace bl::design
