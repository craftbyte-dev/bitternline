#include "bitternline/topics.hpp"

#include "bitternline/text.hpp"

namespace bl::topics {

const std::vector<Topic>& all() {
    static const std::vector<Topic> topics{
        {"baume", "degrees Baume",
         "A saltworks reads its brine with a hydrometer marked in degrees Baume. On the American\n"
         "scale, used here, degrees are 145 less 145 over the specific gravity, so seawater reads\n"
         "about 3.5 and a brine that starts to lay down salt about 25.5. The continental rational\n"
         "scale uses 144.3 and reads a little lower. A hydrometer is made true at one "
         "temperature;\n"
         "read in warmer brine it shows less than the brine's strength, about a twentieth of a\n"
         "degree for each degree warmer, which the correct command puts right."},
        {"sequence", "the order salts come out",
         "Evaporating seawater lays down its salts in an order fixed by how soluble each is. A\n"
         "little carbonate first, at about twice seawater's strength; gypsum from about 3.8 "
         "times,\n"
         "near 12 Be; salt itself from about 10.6 times, near 25.4 Be; and then, from some 70\n"
         "times, the magnesium and potassium salts of the bittern. A works keeps each in its own\n"
         "ponds: the gypsum in the concentrators, the salt in the crystallizers, the bittern let\n"
         "out before its salts spoil the crop. Here each mineral comes out once the product of "
         "its\n"
         "ions passes a solubility product fitted to where McCaffrey, Lazar and Holland saw it."},
        {"activity", "water activity",
         "A strong brine holds its water harder than fresh water: its vapour pressure is less, by\n"
         "the share called its water activity. Seawater is at 0.98, a brine saturated with salt\n"
         "near 0.75, and a far bittern below 0.5. A pond stops drying when the air is as humid as\n"
         "its water activity, and takes water from damper air, which is why bittern ponds dry so\n"
         "slowly and why the crystallizers dry more slowly than the first concentrators."},
        {"penman", "evaporation by Penman's equation",
         "The sun's energy and the wind's drying together take water from a pond. Penman's\n"
         "equation weighs the two by the slope of the vapour pressure curve and the psychrometric\n"
         "constant. The net radiation comes from sunshine hours or measured radiation by FAO 56,\n"
         "less what the water reflects and what it radiates back at night. For brine, the vapour\n"
         "pressure over the water and its slope are both scaled by the water activity, as Calder\n"
         "and Neal did; the sun's share falls less than the wind's, so a brine dries at well over\n"
         "half the rate of fresh water even near saturation."},
        {"train", "the pond train",
         "Seawater is let into an intake pond and passed on, pond to pond, each a little\n"
         "stronger, until it reaches the strength salt starts at. Most of the water goes in the\n"
         "first ponds, so they are the largest: a works is mostly concentrator, with "
         "crystallizers\n"
         "a tenth of it or less. Each stage needs the area its share of the water takes the sun\n"
         "to dry, less what the rain gives back. The band of strengths with the least room for "
         "its\n"
         "share limits the whole works, and the capacity command finds it."},
        {"crystallizer", "running a crystallizer",
         "A crystallizer is filled with brine just short of laying down salt, about 25 Be, and\n"
         "kept shallow, a quarter of a metre or so, while the salt grows on its floor. When its\n"
         "brine reaches about 29 Be the magnesium salts are near, so it is let out as bittern\n"
         "and the crystallizer filled again. The first season lays a floor of salt the machines\n"
         "run on; after that the crust above the floor is lifted at harvest, washed of the\n"
         "bittern it holds, and stacked to drain."},
        {"seepage", "seepage through the floor",
         "Brine seeps through a pond's clay floor by Darcy's law: the faster the clay passes "
         "water\n"
         "and the deeper the brine, the more is lost. A strong brine is heavier, which drives it,\n"
         "and more viscous, which slows it more. What seeps out of a concentrator is brine the "
         "sun\n"
         "has already worked on, and its salts are lost to every pond after it; what seeps out of\n"
         "a crystallizer takes salt the works had nearly made. Old crystallizers seal themselves\n"
         "with their salt floor."},
        {"heat", "how warm a pond runs",
         "A pond takes in sunlight and the sky's long wave radiation, and gives heat back by its\n"
         "own radiation, by evaporating and to the air. It settles at the temperature where these\n"
         "balance. A strong brine evaporates less, so less of its heat goes that way and it runs\n"
         "warmer: a crystallizer stands a few degrees above the air in summer. The warmth matters\n"
         "because warm brine holds more salt, and the simulation takes each pond's temperature\n"
         "from its own balance month by month."},
        {"washing", "washing the salt",
         "Salt lifted from a crystallizer carries the bittern its crust held, and with it the\n"
         "magnesium and sulphate that make it bitter and damp. Rinsing it displaces most of that\n"
         "bittern and carries off fine gypsum. Brine already saturated with salt washes without\n"
         "dissolving any; seawater or fresh water dissolve salt on the way and leave their own\n"
         "salts in the film the crystals keep, so a works washes with its own saturated brine."},
        {"outfall", "letting the bittern out",
         "Bittern let straight into the sea is far denser than it and runs along the bed as a\n"
         "heavy plume. Mixed into enough seawater first, a hundred and more parts for a bittern\n"
         "near 30 Be, it comes within a gram or two a kilogram of the sea and is still a little\n"
         "heavier, so the mixing is done where currents carry the plume away."},
        {"settling", "the intake as a settling basin",
         "The sea brings in silt and clay with every tide. Let into a broad shallow intake pond "
         "the\n"
         "brine slows, and grains that sink faster than the flow passes over the pond's area "
         "settle\n"
         "out; that rate, the flow over the area, is Hazen's overflow rate. Stokes's law gives "
         "how\n"
         "fast a grain sinks from its size and the brine's density and viscosity. What does not\n"
         "settle in the intake ends in the crystallizers as insolubles in the salt."},
        {"floors", "levelling a pond's floor",
         "A pond's floor is never quite level. Worked shallow, as a crystallizer is, its high "
         "spots\n"
         "stand out of the brine and grow no salt, and its low ones hold brine when it is drained\n"
         "and let bittern into the crop. A survey of spot heights shows how much of the floor is\n"
         "dry or pocketed at the working depth, and how much earth levelling it would move."},
        {"levels", "calibrating evaporation from pond levels",
         "With its gates shut a pond's level falls by what the sun takes and the floor lets "
         "through,\n"
         "less the rain. Read off a staff gauge each morning for a week or two, that fall checks\n"
         "Penman's equation on the works' own ponds, and the ratio of the two corrects it: brine\n"
         "darkened by its algae or warmed in a still corner often dries faster than it predicts."},
        {"costs", "what running a works costs",
         "A solar saltworks runs on sunshine, so its costs are few: power for the pumps that lift\n"
         "seawater in and brine between ponds, a harvester's hours, washing, and keeping up\n"
         "kilometres of dikes. Spread over the crop they come to a few units of money a tonne, "
         "and\n"
         "the carbon dioxide to well under a kilogram, most of it the harvester's diesel."},
        {"bittern", "the bittern",
         "The bittern is what is left when the salt has come out: a heavy brine rich in magnesium\n"
         "chloride and sulphate, potassium and bromide. Most works let it back to the sea well\n"
         "mixed. Others evaporate it on in bittern ponds for more salt and then for the magnesium\n"
         "and potassium salts, or draw bromine and magnesium from it."},
        {"tide", "filling the intake on the tide",
         "A works low on a coast need not pump its seawater: a gate in the sea dike lets it in\n"
         "whenever the tide stands above the gate's sill and the brine in the intake. The tide is\n"
         "a sum of harmonic parts, the lunar half day tide M2 the largest; with the solar S2 it\n"
         "beats over a fortnight, so at springs the gate is open longest and lets in most, at\n"
         "neaps least. A gate is sized for the neaps, or the intake made large enough to carry\n"
         "the works over them. The flow is a gate's, growing as the root of the drop across it."},
        {"haulage", "getting the salt away",
         "The salt leaves the stockpile by truck, by belt, or by ship from a jetty. A truck's day\n"
         "is its round trips, each the drive both ways and the time to load and tip; the fleet is\n"
         "what carries the crop in the working days. A troughed belt carries the salt's section,\n"
         "fixed by its width and the angles of its rolls and the salt's surcharge, at its speed,\n"
         "a little less up a slope as the surcharge slumps. A ship is loaded at the loader's\n"
         "rate; a charter allows so many tonnes a day, charging demurrage for days over and\n"
         "paying despatch for days saved."},
        {"winter", "storing brine through the wet months",
         "Where the rain outweighs the sun for months, a works stores strong brine deep in a few\n"
         "ponds rather than leave it thin in many. The rain on a deep store thins it less than\n"
         "the same rain on a shallow pond, so when the dry season comes the crystallizers are\n"
         "filled from the store and start laying salt down weeks before seawater could be\n"
         "brought up to strength. The deeper it is stored the stronger it is drawn."},
        {"expansion", "growing a works",
         "A works makes no more salt than the band of strengths with the least room allows, so\n"
         "enlarging any other pond adds nothing. To grow a works, find the band that holds it\n"
         "back, enlarge the ponds working in it, and look again, for once it has room another\n"
         "band will hold the works back. A leaking pond holds back every band after it, so\n"
         "lining it may do what enlarging others cannot."},
    };
    return topics;
}

std::vector<Topic> search(std::string_view word) {
    std::string wanted = text::lower(text::trim(word));
    std::vector<Topic> out;
    if (wanted.empty()) {
        return out;
    }
    for (const Topic& t : all()) {
        if (text::lower(t.title).find(wanted) != std::string::npos ||
            text::lower(t.text).find(wanted) != std::string::npos) {
            out.push_back(t);
        }
    }
    return out;
}

std::optional<Topic> find(std::string_view name) {
    std::string wanted = text::lower(text::trim(name));
    for (const Topic& t : all()) {
        if (t.name == wanted) {
            return t;
        }
    }
    return std::nullopt;
}

}  // namespace bl::topics
