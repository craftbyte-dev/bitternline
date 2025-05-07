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
        {"bittern", "the bittern",
         "The bittern is what is left when the salt has come out: a heavy brine rich in magnesium\n"
         "chloride and sulphate, potassium and bromide. Most works let it back to the sea well\n"
         "mixed. Others evaporate it on in bittern ponds for more salt and then for the magnesium\n"
         "and potassium salts, or draw bromine and magnesium from it."},
    };
    return topics;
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
