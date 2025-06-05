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
    std::array<bool, 12> all{};
    all.fill(true);
    return net_evaporation(c, aw, albedo, all);
}

double net_evaporation(const climate::Climate& c, double aw, double albedo,
                       const std::array<bool, 12>& months) {
    double sum = 0;
    for (int m = 1; m <= 12; ++m) {
        auto i = static_cast<std::size_t>(m - 1);
        if (!months[i]) {
            continue;
        }
        double e = evaporation::penman(c, m, aw, albedo).total;
        sum += std::max(0.0, e) * climate::days_in(m) - c.months[i].rain;
    }
    return sum;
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

std::vector<double> even_marks(int stages, const Options& o) {
    if (stages < 1 || stages > 12) {
        throw DesignError("a train has from 1 to 12 concentrator stages, not " +
                          std::to_string(stages));
    }
    double intake = brine::baume(brine::gravity20(o.intake));
    // the water gone at fine steps of strength, read between them for each share
    std::vector<double> steps;
    for (double be = intake + 0.25; be < o.crystallize_in; be += 0.25) {
        steps.push_back(be);
    }
    steps.push_back(o.crystallize_in);
    std::vector<path::Stage> walk = path::evaporate(steps, {o.celsius, o.intake});
    double total = walk.back().evaporated;
    std::vector<double> marks;
    for (int k = 1; k < stages; ++k) {
        double want = total * k / stages;
        for (std::size_t i = 1; i < walk.size(); ++i) {
            if (walk[i].evaporated >= want) {
                double f =
                    (want - walk[i - 1].evaporated) / (walk[i].evaporated - walk[i - 1].evaporated);
                marks.push_back(walk[i - 1].baume + f * (walk[i].baume - walk[i - 1].baume));
                break;
            }
        }
    }
    return marks;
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
    if (!(o.seepage >= 0 && o.seepage < 0.05)) {
        throw DesignError("seepage is a depth a day from nothing to 50 mm");
    }
    if (!(o.dikes >= 0 && o.dikes < 0.6)) {
        throw DesignError("dikes and channels take a share of the land from 0 up to 0.6");
    }
    Plan p;
    p.salt_per_m3 = salt;
    double crop = production / salt;
    for (std::size_t k = 0; k < mineral_count; ++k) {
        p.with_salt[k] = laid[k] * crop;
    }
    p.with_salt[static_cast<std::size_t>(Mineral::halite)] = 0;
    p.bittern = last.volume * crop;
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
        p.stages.push_back(s);
    }
    // work back from the crystallizers: each stage passes what the next takes in, and what its
    // own floor loses on the way, the brine through it being the mean of what comes and goes
    constexpr double year = 365.25;
    double out = crop;
    for (std::size_t k = p.stages.size(); k-- > 0;) {
        Stage& s = p.stages[k];
        double volume = walk[2 * k + 1].volume;
        double leak = o.seepage * year / volume;
        double keep = 1 - leak * s.water / (2 * s.evaporation);
        if (!(keep > 0)) {
            throw DesignError("the ponds from " + text::fixed(s.from, 1) + " to " +
                              text::fixed(s.to, 1) +
                              " Be lose brine through their floors as fast as the sun can "
                              "concentrate it");
        }
        // the crystallizers must pass the seawater the crop needs; the rest what comes out
        s.through = s.crystallizer ? crop : out / keep;
        s.area = s.water * s.through / s.evaporation;
        s.lost = leak * s.area;
        out = s.through + s.lost / 2;
    }
    p.seawater = out;
    p.lost = 0;
    for (const Stage& s : p.stages) {
        p.lost += s.lost;
    }
    p.gross_area = p.total_area() / (1 - o.dikes);
    return p;
}

}  // namespace bl::design
