#include "bitternline/biology.hpp"

namespace bl::biology {

const std::vector<Life>& all() {
    static const std::vector<Life> life{
        {"fish and seagrass", "the intake's ordinary sea life, gone as the brine strengthens", 0,
         60},
        {"microbial mats",
         "cyanobacteria carpeting the concentrators' floors, which seal them against seepage", 60,
         150},
        {"brine shrimp", "Artemia grazing the algae and keeping the brine clear for the sun", 70,
         200},
        {"Dunaliella",
         "an orange alga whose colour takes in more sunlight; too much of it and the salt grows "
         "fine and sticky",
         100, 350},
        {"halophilic archaea",
         "the pink of the crystallizers, which warms the brine and quickens evaporation", 250, 400},
    };
    return life;
}

std::vector<Life> living(double gl) {
    std::vector<Life> out;
    for (const Life& l : all()) {
        if (gl >= l.from && gl < l.to) {
            out.push_back(l);
        }
    }
    return out;
}

}  // namespace bl::biology
