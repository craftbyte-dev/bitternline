#include <array>

#include "commands.hpp"

namespace bl::cli {
namespace {

constexpr std::array<Command, 59> commands{{
    {"activity", "how hard a brine holds its water, and when the air stops drying it",
     "[STRENGTH] [--at TEMP] [--humidity PCT] [--json]",
     "Gives the brine's water activity, its osmotic coefficient and its vapour pressure at --at,\n"
     "25 C unless given, beside pure water's. The water activity is the relative humidity at "
     "which\n"
     "the brine neither dries nor takes water from the air. With --humidity, the air's relative\n"
     "humidity in per cent, says how fast the brine dries against fresh water. With no strength it "
     "is\n"
     "seawater; a stronger one is the brine seawater leaves at it.",
     activity_command},
    {"biology", "the life each pond's brine supports, and what it does for the works",
     "[WORKS] [--json]",
     "With no works file, lists the life of a saltworks and the strengths it lives at: the sea "
     "life\n"
     "of the intake, the microbial mats that seal the concentrators' floors, the brine shrimp that "
     "keep\n"
     "the brine clear, the orange alga Dunaliella and the pink archaea of the crystallizers. With "
     "a\n"
     "works file, gives what lives in each pond at the strength halfway through it.",
     biology_command},
    {"bittern", "what the bittern carries out, and what more evaporation lays down",
     "[STRENGTH] [--volume VOLUME] [--to BE] [--at TEMP] [--json]",
     "Gives what a cubic metre of the bittern evaporating seawater leaves at a strength, 29 Be "
     "unless\n"
     "given, holds: its magnesium, potassium, sulphate, bromide and salt, and the same as "
     "magnesium\n"
     "sulphate, magnesium chloride, potassium chloride and bromine. --volume, the bittern let out "
     "in a\n"
     "year, gives the year's tonnes. --to evaporates it further in a bittern pond and gives the "
     "salts\n"
     "it lays down there and the bittern left.",
     bittern_command},
    {"budget", "a year's water and salt balance for a works", "WORKS [--climate FILE] [--json]",
     "Runs the works for a year from ponds full of their working brine, as simulate does, and "
     "sets\n"
     "what came in against what went out: seawater and rain in; evaporation, seepage and bittern "
     "out;\n"
     "and the change in the brine the ponds hold. For the salt, the sodium chloride taken in with "
     "the\n"
     "seawater against what was let out, laid in the crystallizers, laid before them, and left in "
     "the\n"
     "brine. Gives how far each balance fails to close.",
     budget_command},
    {"byproducts", "what a works could draw off besides its salt",
     "WORKS [--climate FILE] [--csv] [--json]",
     "Works out, with the works at its capacity on its climate, the tonnes a year of: the gypsum\n"
     "its concentrators lay, half of it dug out clean; dry brine shrimp cysts, 20 kg a hectare of "
     "the\n"
     "ponds whose brine holds 70 to 200 g/L; and from the bittern its crystallizers let out, "
     "magnesia\n"
     "made with lime from nine tenths of its magnesium, potash from three fifths of its "
     "potassium,\n"
     "and bromine stripped from most of its bromide.",
     byproducts_command},
    {"capacity", "the salt a works can make, and the ponds that hold it back",
     "WORKS [--climate FILE] [--season] [--csv] [--json] [--svg FILE]",
     "Works out, on the climate named in the works file or given with --climate, the seawater "
     "each\n"
     "pond could serve in a year from the water it must take off each cubic metre and what the "
     "sun\n"
     "takes from its brine less the rain. The band of strengths with the least room across its "
     "ponds\n"
     "limits the works; gives that band, the seawater and salt a year, and the share of its room "
     "each\n"
     "pond works at. Exits 3 when the works makes less than the production its file asks for.\n"
     "--svg draws the seawater each pond could serve beside what it is asked to.\n"
     "--season runs the works only in the drying season of a crystallizer's brine, resting "
     "through\n"
     "the wet months, as a works on a monsoon coast does.",
     capacity_command},
    {"carbon", "the carbon dioxide a works puts into the air, a year and a tonne",
     "WORKS [--climate FILE] [--grid KG/KWH] [--diesel KG/L] [--litres L/H] [--json]",
     "Works out, with the works at its capacity, the carbon dioxide from the electricity its "
     "pumps\n"
     "draw, at --grid kilograms a kWh (0.4 unless given), and from the diesel its harvesters "
     "burn,\n"
     "--litres an hour (35) at --diesel kilograms a litre (2.68). Gives each, the year's sum and "
     "the\n"
     "kilograms for each tonne of salt stacked.",
     carbon_command},
    {"check", "a works file reviewed for what will hurt it",
     "WORKS [--weather | --climate FILE] [--json]",
     "Reviews the ponds of a works file and names anything a salt maker should look at:\n"
     "concentrators passing brine on past the strength salt starts at, crystallizers fed brine "
     "too\n"
     "weak or run on past 30 Be, ponds worked too deep or too shallow for their stage, floors "
     "losing\n"
     "more than 3 mm a day, a crystallizer area outside a twentieth to a fifth of the works, brine "
     "run\n"
     "back to an earlier stage, ponds nothing feeds that are not intakes, a bittern pond no\n"
     "crystallizer lets into, and bittern let to the sea while a bittern pond stands idle. Exits "
     "3\n"
     "when it names anything.\n"
     "--weather adds what the works file's climate says, or --climate another's: a crystallizer\n"
     "the rain outweighs, a drying season under four months, a bittern pond too small for its\n"
     "bittern, and an intake pond that holds the works back.",
     check_command},
    {"climate", "a site's climate month by month", "FILE [--json]",
     "Reads a climate table and shows each month's temperature, humidity, wind, sunshine or\n"
     "radiation, rain and pan evaporation, with the year's rain and pan evaporation. The table's\n"
     "columns are month, temperature c, humidity %, wind m/s, sunshine h or radiation mj/m2, rain "
     "mm\n"
     "and, if measured, pan mm; lines like # latitude: 37.5 give the site.",
     climate_command},
    {"compare", "sites set side by side for making salt",
     "CLIMATE CLIMATE [...] [--production MASS] [--intake STRENGTH] [--json] [--svg FILE]",
     "Sets two or more climate tables side by side: the year's rain, the evaporation from fresh "
     "water\n"
     "and the net from a crystallizer's brine at 27 Be, the drying season, and the ponds a works\n"
     "needs there to make --production of salt, 10000 t unless given, with its crystallizers and\n"
     "the salt a hectare of ponds gives. Shows each site in the order given.",
     compare_command},
    {"completion", "a bash completion script for the program's commands and options", "[bash]",
     "Prints a script that, sourced by bash, completes the program's commands and each command's\n"
     "options, and file names where an option or word wants one, as: source <(bitternline "
     "completion).",
     completion_command},
    {"composition", "the ions of seawater, or of the brine it leaves at a strength",
     "[STRENGTH] [--at TEMP] [--json]",
     "Gives each ion's grams in a kilogram, its moles in a kilogram of water and its share of the\n"
     "salts. With no strength it is standard seawater; a weaker strength is seawater thinned, and "
     "a\n"
     "stronger one the brine seawater leaves when evaporated to it at --at, 25 C unless given, "
     "its\n"
     "carbonate, gypsum and salt left behind.",
     composition_command},
    {"convert", "a brine's strength in every measure a saltworks uses",
     "STRENGTH [--at TEMP] [--scale american|rational] [--json]",
     "Reads a strength as degrees Baume (25.7, or 25.7Be), a specific gravity (1.215sg), grams\n"
     "in a kilogram (272g/kg or 272ppt), grams in a litre (330g/L) or a density (1213kg/m3), and\n"
     "gives it in all of them. Grams in a litre and the density are at --at, 20 C unless given.\n"
     "--scale rational shows degrees Baume on the continental scale, modulus 144.3.",
     convert_command},
    {"conveyor", "the salt a belt conveyor carries, and the power it takes",
     "[--width LENGTH] --speed SPEED --length LENGTH [--lift LENGTH] [--need T/H] [--density "
     "KG/M3] [--json]",
     "Takes a troughed belt on three rolls, 35 degrees in the wings, carrying salt of --density\n"
     "(1250 kg/m3) with a 20 degree surcharge at --speed over --length, lifting it through "
     "--lift,\n"
     "and gives the salt's section, the belt's slope, the tonnes an hour it carries and the power\n"
     "its drive takes. With --need, tonnes an hour, gives the narrowest standard belt that "
     "carries\n"
     "it, and reports a --width too narrow for it.",
     conveyor_command},
    {"correct", "a hydrometer read in warm or cold brine, corrected to its reference",
     "READING --at TEMP [--reference TEMP] [--glass PER_K]",
     "Takes what the hydrometer showed, degrees Baume (25.2Be or 25.2) or a specific gravity\n"
     "(1.208sg), in brine at --at, and gives what it would read at its --reference temperature,\n"
     "20 C unless given. A warm brine is lighter and reads low, by about a twentieth of a degree\n"
     "for each degree. --glass is the expansion of the hydrometer's glass, 0.000025 per kelvin\n"
     "unless given.",
     correct_command},
    {"cost", "what running a works costs in a year, and a tonne",
     "WORKS [--climate FILE] [--energy PRICE] [--intake-lift LEN] [--harvest-rate T/H] "
     "[--harvest-hour PRICE] [--wash PRICE] [--dike-km PRICE] [--json]",
     "Works out a year's running costs with the works at its capacity: pumping the seawater in up\n"
     "--intake-lift, 2 m unless given, and lifting brine between ponds, at --energy a kWh (0.15);\n"
     "harvesting at --harvest-rate tonnes an hour (150) for --harvest-hour an hour (120); washing "
     "at\n"
     "--wash a tonne (1.5); and keeping up the dikes at --dike-km a kilometre (2000). Gives each,\n"
     "the year's sum and the cost of a tonne stacked, in the money the prices are in.",
     cost_command},
    {"design", "the ponds a year's salt needs on a site's climate",
     "CLIMATE --production MASS [--intake STRENGTH] [--marks BE,BE,... | --stages N] "
     "[--crystallize BE-BE] [--seepage LEN] [--dikes PCT] [--albedo SHARE] [--csv] [--json] [--svg "
     "FILE]",
     "Lays out a train of ponds that makes --production of salt a year, in tonnes unless given, "
     "on\n"
     "the climate table's weather. The concentrators hand brine on at each of --marks, 7, 12 and "
     "18\n"
     "Be unless given; the crystallizers take it in and let it out at --crystallize, 25.7-29 "
     "unless\n"
     "given. Each stage's area is the water it must take off over the year divided by what the "
     "sun\n"
     "takes from its brine less the rain. Gives the seawater to take in, the salt a cubic metre "
     "and a\n"
     "hectare give, the gypsum laid down with the salt and the bittern let out.\n"
     "--seepage, a depth a day lost through every floor, makes each stage pass the seawater it\n"
     "loses as well; --dikes is the share of the land dikes and channels take. --svg draws each\n"
     "stage's area.\n"
     "--stages, in place of --marks, splits the concentrators into so many stages that each take\n"
     "off an equal share of the water.",
     design_command},
    {"dikes", "the earth in the dikes of a works",
     "WORKS --wind SPEED [--crest LEN] [--slope H] [--settlement LEN] [--csv] [--json]",
     "Takes each pond of a works file as a square of its area sharing its dikes with its "
     "neighbours,\n"
     "so half its perimeter is its own, and builds them high enough for its working depth, the\n"
     "freeboard a --wind needs and --settlement, 0.1 m unless given, with a --crest 3 m wide and\n"
     "faces of --slope 3 to one unless given. Gives each pond's dike height, length and earth, "
     "and\n"
     "the whole works' earth.",
     dikes_command},
    {"evaporate", "a cubic metre of seawater taken through the strengths of a pond train",
     "[--marks BE,BE,...] [--intake STRENGTH] [--at TEMP] [--per VOLUME] [--ions] [--csv] [--json] "
     "[--svg FILE]",
     "Evaporates seawater at --at, 25 C unless given, and stops at each of --marks, degrees Baume\n"
     "rising, from 5 to 33 unless given. At each it gives the brine's gravity, salinity and how\n"
     "many times stronger than seawater it is, the brine left and the water gone, and the "
     "carbonate,\n"
     "gypsum, salt and bittern salts laid down since the strength before. --per scales it to a\n"
     "volume of seawater taken in; --intake is the strength of that seawater. --svg draws the "
     "brine\n"
     "left and the water gone against the strength.\n"
     "--ions gives instead each ion's grams in a kilogram of the brine at each strength.",
     evaporate_command},
    {"expand", "the ponds to enlarge to make more salt, and by how much",
     "WORKS --to MASS [--step PCT] [--lined DEPTH/D] [--climate FILE] [--json]",
     "Grows the works a step at a time, enlarging by a tenth every pond working in the band of\n"
     "strengths that holds it back, until it makes --to, tonnes a year unless given, on its "
     "climate.\n"
     "Gives the hectares each pond gains, the works' area before and after, and the salt it then\n"
     "makes.\n"
     "--step sets the share each pond grows by a step (10). It then gives the salt the works "
     "makes\n"
     "with each leaking pond alone lined, to --lined a day (0.2 mm), the most gained first.",
     expand_command},
    {"explain", "short notes on the ideas the program rests on",
     "[TOPIC] [--all] [--search WORD] [--json]",
     "With no topic, lists the topics. With one, prints its note; --all prints every note in "
     "turn,\n"
     "and --search lists the topics that mention a word. The topics are degrees Baume, the order "
     "salts\n"
     "come out, water activity, Penman's equation, the pond train, running a crystallizer, "
     "seepage,\n"
     "how warm a pond runs, washing the salt, letting the bittern out, the intake as a settling "
     "basin,\n"
     "levelling floors, calibrating evaporation from levels, running costs and the bittern itself.",
     explain_command},
    {"forecast", "the months a works' crystallizers will be harvested",
     "WORKS [--climate FILE] [--lift LEN] [--csv] [--json] [--svg FILE]",
     "Runs the works for a year after one to settle, as simulate does, and follows the crust the\n"
     "crystallizers' salt builds on their floors month by month, rain taking some back. Whenever "
     "it\n"
     "reaches --lift, 8 cm unless given, it is lifted. Gives each month's salt, the crust at its "
     "end\n"
     "and what was lifted, and the year's harvests.\n"
     "--svg draws the crust through the year against the depth it is lifted at.",
     forecast_command},
    {"freeboard", "how high a dike must stand above the brine in a wind",
     "(--fetch LEN --depth LEN | --works FILE) --wind SPEED [--slope H] [--roughness SHARE] "
     "[--allowance LEN] [--json]",
     "Works out how far a --wind, at 10 m, piles brine against the far dike across --fetch of "
     "water\n"
     "--depth deep, the waves it raises and how high they run up a face of --slope horizontal to "
     "one\n"
     "vertical, 3 unless given, rough by --roughness (0.8 for grass, 1 smooth, 0.6 stone), and "
     "adds\n"
     "--allowance, 0.15 m unless given. With --works, each pond's fetch is the diagonal of a "
     "square of\n"
     "its area and its depth its working depth.",
     freeboard_command},
    {"grade", "the grades of salt a crystallizer's crop is fit for",
     "[--crystallize BE-BE] [--wash brine|seawater|fresh] [--retained PCT] [--json]",
     "Works out the salt a crystallizer gives, as purity does, washed in --wash if given, and sets "
     "it\n"
     "against the grades salt is sold in: stock and hides salt, road salt for de-icing, food "
     "salt,\n"
     "water softener salt and chlor-alkali feed. For each grade it falls short of, says which "
     "limit\n"
     "it passes. Exits 3 when it meets none.",
     grade_command},
    {"harvest", "a season's salt from the crystallizer floor to the stockpile",
     "(WORKS [--climate FILE] | --salt MASS --area AREA) [--floor LEN] [--loss PCT] [--wash PCT] "
     "[--moisture PCT] [--liquor brine|seawater|fresh [--ratio M3/T]] [--first] [--bulk KG/M3] "
     "[--width LEN] [--json]",
     "Takes the salt a season lays down, from a works file's capacity on its climate or as --salt "
     "on\n"
     "--area of crystallizer, and gives the crust it makes, the salt lifted, what is left behind,\n"
     "--loss per cent (12 unless given), what the washer dissolves, --wash per cent (6), and the "
     "dry\n"
     "and wet salt stacked with --moisture per cent (3). --first lays the --floor, 8 cm unless "
     "given,\n"
     "before anything is lifted. The stockpile is a ridge on a base --width wide, 20 m unless "
     "given,\n"
     "of salt at --bulk, 1250 kg/m3 unless given.\n"
     "--liquor names what the salt is washed in, and the washer's own reckoning of what it\n"
     "dissolves at --ratio cubic metres a tonne takes the place of --wash.",
     harvest_command},
    {"haul", "the trucks to carry a year's salt from the stockpile, and their diesel",
     "[WORKS] [--mass MASS] --distance LENGTH [--payload MASS] [--speed SPEED] [--empty SPEED] "
     "[--load TIME] [--unload TIME] [--hours N] [--days N] [--trucks N] [--climate FILE] [--json]",
     "Carries --mass of salt a year, tonnes unless given, or what a works makes on its climate, a\n"
     "--distance each way in trucks of --payload (25 t) that run at --speed loaded (40 km/h) and\n"
     "--empty (50 km/h), take --load (10 min) to fill and --unload (8 min) to tip, and are worked\n"
     "--hours a day (10) for --days a year (250). Gives a round trip's time, the trips a truck\n"
     "makes a day, the loads, the trucks needed, the kilometres, the diesel and its carbon "
     "dioxide.\n"
     "With --trucks, the working days that fleet takes to carry the year's salt.",
     haul_command},
    {"iodize", "the iodate or iodide to add, and the dosing to add it",
     "--iodine PPM [--form KIO3|KI] [--solution PCT] [--rate T/H] [--hours H] [--loss PCT] "
     "[--json]",
     "Plans iodizing salt to --iodine parts per million at the table with --form, potassium "
     "iodate\n"
     "(KIO3) unless given or iodide (KI), allowing for the share of it --loss per cent lost before "
     "the\n"
     "salt is eaten, 10 for iodate and 40 for iodide unless given. The compound is sprayed as a\n"
     "--solution per cent strong, 5 unless given, on salt passing at --rate tonnes an hour, 10 "
     "unless\n"
     "given, for --hours a day, 16 unless given. Gives the compound a tonne, the solution a tonne "
     "and\n"
     "an hour, and the compound a day.",
     iodize_command},
    {"levels", "the evaporation a pond's falling level shows, beside Penman's",
     "LEVELS --works FILE [--climate FILE] [--csv] [--json] [--svg FILE]",
     "Reads a log of staff gauge levels, columns date, pond and level mm, taken with the gates "
     "shut,\n"
     "and fits each pond's fall a day. Sets it beside what Penman's equation gives the pond's "
     "brine in\n"
     "the month most readings were taken, less the rain and with the seepage the works file gives\n"
     "it, and gives the measured fall over the predicted one, to calibrate the evaporation by.\n"
     "--svg draws each pond's readings day by day.",
     levels_command},
    {"lifts", "where brine runs down between ponds and where it must be pumped up",
     "WORKS [--climate FILE] [--efficiency PCT] [--csv] [--json]",
     "For each transfer between ponds whose floors the works file gives, sets the receiving "
     "pond's\n"
     "surface against the giving one's: below it, the brine runs down by gravity; above it, it "
     "must be\n"
     "pumped. Gives the head, the brine passed in a year with the works at its capacity on its\n"
     "climate, and the energy to lift it at --efficiency per cent, 70 unless given.",
     lifts_command},
    {"liner", "the clay a pond's floor needs to hold its seepage down",
     "--conductivity M/S --target LEN [--depth LEN] [--strength STRENGTH] [--area AREA] [--at "
     "TEMP] [--json]",
     "Works out the thickness of clay of a --conductivity to fresh water that holds the leak from\n"
     "brine --depth deep, 0.4 m unless given, of --strength, seawater unless given, to --target\n"
     "millimetres a day. Says so when no thickness can: even a deep floor passes brine at its own\n"
     "conductivity. With --area, gives the clay to bring in.",
     liner_command},
    {"log", "a log of hydrometer readings, corrected and checked pond by pond",
     "READINGS [--works FILE] [--days N] [--falling BE] [--csv] [--json] [--svg FILE]",
     "Reads a log of readings, each with its date, pond, what the hydrometer showed and the "
     "brine's\n"
     "temperature, and corrects each to 20 C. For each pond gives the last reading as read and as\n"
     "corrected, and the rate its strength is rising over the last --days, 7 unless given. With\n"
     "--works, the ponds are taken in the order brine runs and checked against the strengths the "
     "works\n"
     "file gives them; a pond weakening by more than --falling degrees a day, 0.3 unless given, "
     "is\n"
     "named too. Exits 3 when anything is named.\n"
     "--svg draws each pond's readings day by day.",
     log_command},
    {"minerals", "where each mineral starts to come out of evaporating seawater",
     "[--at TEMP] [--intake STRENGTH] [--zones [--cuts IN-OUT-END]] [--json]",
     "Lists calcite, gypsum, halite and the bittern salts in the order they come out, each with "
     "the\n"
     "strength at which it starts at --at, 25 C unless given. --zones splits instead what a cubic\n"
     "metre of seawater lays down between the concentrators, the crystallizers and the bittern\n"
     "ponds, cut at the strengths of --cuts, 25.7-29-35 unless given.",
     minerals_command},
    {"mix", "brines from several ponds poured together, and what they lay down",
     "STRENGTH:VOLUME STRENGTH:VOLUME [...] [--at TEMP] [--json]",
     "Pours together parcels of brine, each written as its strength and its volume, as 26:100 for "
     "a\n"
     "hundred cubic metres at 26 Be (cubic metres unless a unit is given), each the brine "
     "evaporating\n"
     "seawater leaves at its strength. Gives the mixture's strength and volume and anything it "
     "lays\n"
     "down: a magnesium bittern run into a brine near saturation salts it out.",
     mix_command},
    {"outfall", "the mixing bittern needs before it goes back to the sea",
     "[STRENGTH] [--excess G/KG] [--sea STRENGTH] [--volume VOLUME] [--json]",
     "Works out how many parts of seawater each part of bittern, of a strength, 29 Be unless "
     "given,\n"
     "must be mixed into for the mixture to come within --excess grams a kilogram of the sea, 2\n"
     "unless given, the sea at --sea, standard seawater unless given. Gives how much denser the\n"
     "mixture still is than the sea, so how readily it sinks, and with --volume, the bittern let "
     "out\n"
     "in a year, the seawater to mix it into.",
     outfall_command},
    {"pan", "Penman's evaporation set beside a site's pan readings",
     "CLIMATE [--albedo SHARE] [--json]",
     "Sets each month's evaporation from fresh water by Penman's equation beside the class A "
     "pan's\n"
     "reading in the climate table, and fits the pan coefficient that makes the pan's year match\n"
     "Penman's: the usual 0.7 assumes a pond loses seven tenths of what the pan does. Gives each\n"
     "month's ratio and how far a month strays from the fitted coefficient.",
     pan_command},
    {"penman", "a pond's evaporation month by month by Penman's equation",
     "FILE [--strength STRENGTH] [--albedo SHARE] [--csv] [--json] [--svg FILE]",
     "Works out each month's evaporation from fresh water on the site's climate by Penman's\n"
     "equation, and, with --strength, from a brine of that strength, which holds its water "
     "harder.\n"
     "Gives the solar and net radiation, the evaporation a day and over the month, the pan's\n"
     "evaporation times 0.7 when the table has it, the rain, and what is left when the rain is "
     "taken\n"
     "from the evaporation. --albedo is the share of sunlight the pond reflects, 0.08 unless "
     "given.\n"
     "--svg draws each month's evaporation and rain as bars.",
     penman_command},
    {"ponds", "the ponds of a works file in the order brine runs through them",
     "WORKS [--tree] [--csv] [--json] [--svg FILE]",
     "Reads a works file and lists its ponds in the order brine flows through them, each with its\n"
     "stage, water surface, working depth, the strengths it takes brine in and lets it out at, "
     "the\n"
     "brine it holds and the ponds it feeds, then the area of each stage and its share of the "
     "works.\n"
     "--tree draws the train as a tree of what feeds what, with each pond's note.\n"
     "--svg draws the works as boxes joined by arrows, each pond in the column of the longest\n"
     "run of feeds that reaches it.",
     ponds_command},
    {"pump", "the head, power and energy to pump seawater or brine",
     "(--flow FLOW | --shutoff LEN --rated FLOW:HEAD) --lift LEN --length LEN --diameter LEN "
     "[--roughness LEN] [--minor K] [--strength STRENGTH] [--at TEMP] [--efficiency PCT] [--volume "
     "VOLUME] [--price PER_KWH] [--json]",
     "Works out the head a pump must give to move --flow, cubic metres an hour unless given, up\n"
     "--lift and along a pipe --length long of --diameter bore and wall --roughness, 0.05 mm "
     "unless\n"
     "given, through fittings of --minor velocity heads, 5 unless given, for brine of --strength,\n"
     "seawater unless given. Gives the velocity, the friction factor, the head lost and the power "
     "at\n"
     "the motor at --efficiency per cent, 70 unless given. --volume, the water pumped in a year, "
     "gives\n"
     "the year's energy, and --price its cost.\n"
     "--shutoff and --rated, a pump's head with its valve shut and one point of its curve, find\n"
     "the flow it gives in this pipe in place of --flow.",
     pump_command},
    {"purity", "the make up of salt as lifted from a crystallizer",
     "[--crystallize BE-BE] [--porosity SHARE] [--retained PCT] [--insoluble PCT] [--at TEMP] "
     "[--json]",
     "Works out the dry salt a crystallizer gives when worked between the strengths of\n"
     "--crystallize, 25.7-29 unless given: its halite, the gypsum and calcite laid with it, the "
     "salts\n"
     "of the bittern its drained crust still holds, --retained per cent of the brine between its\n"
     "crystals (40 unless given, the crust --porosity 0.3), and the clay lifted with it, "
     "--insoluble\n"
     "per cent (0.2). Gives the sodium chloride, calcium, magnesium, sulphate and potassium as "
     "shares\n"
     "of the dry salt.",
     purity_command},
    {"rain", "what rain does to a pond's brine, and to the salt on its floor",
     "STRENGTH --depth LEN --rain LEN [--crust LEN] [--at TEMP] [--json]",
     "Rains --rain, millimetres unless a unit is given, on brine of a strength --depth deep, "
     "metres\n"
     "unless given, and gives its strength and depth after. With --crust, the thickness of salt on "
     "the\n"
     "floor, the thinned brine takes salt back from it until it is saturated again or the crust "
     "is\n"
     "gone; gives the salt dissolved from each square metre and the crust left.",
     rain_command},
    {"report", "a works written up as a Markdown document", "WORKS [--climate FILE] [--out FILE]",
     "Writes up a works in Markdown on the climate its file names or --climate: its ponds, what "
     "the\n"
     "review names, what it can make and what holds it back, a season's harvest and the salt's "
     "make\n"
     "up, and a year run day by day after one to settle. Prints it, or writes it to --out.",
     report_command},
    {"risk", "how a record of years of rain would have gone for a pond",
     "CLIMATE RECORD [--strength STRENGTH] [--below LEN] [--csv] [--json] [--svg FILE]",
     "Takes the site's mean evaporation from a pond of fresh water, or of brine at --strength, "
     "and\n"
     "each year of a record of monthly rain, columns year, month and rain mm, and gives each "
     "year's\n"
     "rain and net evaporation, the net one year in ten falls below, half do and nine in ten do, "
     "and\n"
     "the driest and wettest years. --below, millimetres, gives the share of years whose net "
     "falls\n"
     "short of it, and exits 3 when any does.",
     risk_command},
    {"rotation", "the order and days a works' crystallizers are harvested in",
     "WORKS [--climate FILE] [--rate T/DAY] [--start DATE] [--json]",
     "Shares the salt the works can make among its crystallizers by their areas and lifts them "
     "one\n"
     "after another at --rate tonnes a day, 1200 unless given, from --start, 1 August unless "
     "given\n"
     "(written 2025-08-01). Gives each crystallizer's crop and the days it is harvested on, and\n"
     "whether the last of it is lifted before the drying season ends and the rains come; exits 3 "
     "when\n"
     "it is not.",
     rotation_command},
    {"scenario", "a site's climate changed, written as a new table",
     "CLIMATE [--warmer K] [--rain SHARE] [--wind SHARE] [--sun SHARE] [--humidity POINTS] [--out "
     "FILE]",
     "Writes the climate table with every month changed: --warmer kelvin added to the air, the\n"
     "rain, wind and sunshine multiplied by --rain, --wind and --sun, and --humidity points added "
     "to\n"
     "the relative humidity. Prints it, or writes it to --out, for the other commands to read.",
     scenario_command},
    {"season", "the months that dry a pond, and the longest run of them",
     "CLIMATE [--strength STRENGTH] [--albedo SHARE] [--csv] [--json] [--svg FILE]",
     "Works out each month's evaporation from a pond of fresh water, or of brine at --strength, "
     "and\n"
     "the rain on it, marks the months the sun takes more than the rain gives, and finds the "
     "longest\n"
     "run of them, which may cross the new year. Gives the run's first and last months, the net\n"
     "evaporation over it and over the whole year. Exits 3 when no month dries the pond.",
     season_command},
    {"seepage", "what leaks through a pond's clay floor, and the salt it takes",
     "--conductivity M/S --liner LEN [--depth LEN] [--strength STRENGTH] [--area AREA] [--at TEMP] "
     "[--json]",
     "Works out by Darcy's law the brine that leaks through a clay floor --liner thick, of\n"
     "hydraulic --conductivity to fresh water, under brine --depth deep, 0.4 m unless given, of a\n"
     "--strength, seawater unless given, at --at, 25 C unless given. The brine's weight drives it "
     "and\n"
     "its viscosity slows it. Gives the leak in millimetres a day and over a year, and with --area "
     "the\n"
     "brine and salt lost from the pond in a year.",
     seepage_command},
    {"sensitivity", "the salt a works makes when its weather or its ponds differ",
     "WORKS [--climate FILE] [--csv] [--json]",
     "Works out the salt the works can make as it stands, then under each of a set of changes: "
     "rain\n"
     "halved and half again, wind a fifth and sunshine a tenth either way, the air two degrees "
     "warmer\n"
     "and cooler and five points damper and drier, no seepage and twice it, and an intake a tenth\n"
     "weaker. Gives each change's salt and how far it moves the crop.",
     sensitivity_command},
    {"settling", "the silt and clay an intake pond holds back",
     "--area AREA --flow FLOW [--sizes UM,UM,...] [--density KG/M3] [--strength STRENGTH] [--at "
     "TEMP] [--json]",
     "Takes an intake pond as a settling basin of --area passing --flow, cubic metres an hour "
     "unless\n"
     "given, and gives for grains of each of --sizes, micrometres across (1, 2, 5, 10, 20, 50 and "
     "100\n"
     "unless given) and --density, 2650 kg/m3 unless given, how fast they sink in its brine by\n"
     "Stokes's law and the share it holds back by Hazen's overflow rate.",
     settling_command},
    {"ship", "the ships to carry a year's salt from the jetty, and their time at the berth",
     "[WORKS] [--mass MASS] --cargo MASS --rate T/H [--running PCT] [--warping H] [--terms T/D "
     "--demurrage A/D [--despatch A/D]] [--climate FILE] [--json]",
     "Loads --mass of salt a year, tonnes unless given, or what a works makes on its climate, "
     "into\n"
     "ships of --cargo under a loader of --rate tonnes an hour that runs --running per cent of "
     "the\n"
     "time at berth (70), each ship taking --warping hours (4) to come alongside and leave. Gives\n"
     "the ships a year, a ship's days at the berth, the share of the year the berth is taken and\n"
     "the salt that must stand ready. With --terms, tonnes a day the charter allows, gives the\n"
     "laytime and the year's demurrage at --demurrage a day over it, less --despatch a day saved,\n"
     "half the demurrage unless given.",
     ship_command},
    {"simulate", "a works run day by day through a year of its weather",
     "WORKS [--climate FILE] [--years N] [--start MONTH] [--record RAIN] [--cold] [--air] "
     "[--ponds] [--csv] [--json] [--svg FILE]",
     "Runs the works day by day on each month's mean weather: the sun dries every pond at its "
     "brine's\n"
     "water activity, rain falls on it, brine seeps through its floor and minerals come out or go "
     "back.\n"
     "Crystallizers let their bittern out at their outlet strength, and each pond tops itself up "
     "from\n"
     "the ponds feeding it, a crystallizer only with brine at strength. Runs --years, 2 unless "
     "given,\n"
     "and shows the last month by month: seawater taken in, rain, water evaporated and seeped, "
     "bittern\n"
     "let out and salt laid down, then each pond's strength at each month's end. --cold starts "
     "every\n"
     "pond full of seawater. Exits 3 when salt comes down in ponds before the crystallizers, a\n"
     "twentieth or more of the crop, or when a pond runs dry. --svg draws each pond's strength\n"
     "through the year. Each pond's brine is taken at the temperature its heat balance gives it;\n"
     "--air takes it two degrees above the air instead. --record runs through a record of monthly\n"
     "rain, year by year, and gives each year's rain, intake, salt and bittern.\n"
     "--ponds adds each pond's strength and depth at the year's end, the brine it lost through "
     "its\n"
     "floor over the year and its brine's mean temperature; a salt floor seals a pond, cutting "
     "its\n"
     "seepage towards a tenth.\n"
     "--start begins each year in another month, as July for a southern site whose drying\n"
     "season runs across the new year.",
     simulate_command},
    {"sluice", "brine let between ponds over a weir or through a gate",
     "(--weir WIDTH --head LEN [--tail LEN] | --gate AREA --drop LEN [--from AREA --to AREA]) "
     "[--volume VOLUME] [--json]",
     "Over a broad crested --weir of a width, with --head of brine over its crest above and "
     "--tail\n"
     "below, gives the flow, cut for a drowned weir. Through a --gate opening of an area, with a\n"
     "--drop between the two sides, gives the flow, and with the ponds' areas --from and --to, "
     "how\n"
     "long they take to come level and to halve the drop. --volume gives the time to let that "
     "much\n"
     "through at the starting flow.",
     sluice_command},
    {"stack", "a stockpile of salt, the ground it takes and what rain carries off it",
     "--salt MASS [--bulk KG/M3] [--width LEN] [--rain LEN | --climate FILE] [--covered] [--json]",
     "Lays --salt as a ridge on a base --width wide, 20 m unless given, at --bulk, 1250 kg/m3 "
     "unless\n"
     "given, standing at 37 degrees, and gives its volume, height, ridge and the ground it takes.\n"
     "With --rain, a year's rain, or the year's rain of a --climate table, gives the salt it "
     "carries\n"
     "off the uncovered pile; --covered keeps all of it.",
     stack_command},
    {"storm", "how deep to keep a crystallizer's brine against a storm",
     "STRENGTH --rain LEN --crust LEN [--depths LEN,LEN,...] [--at TEMP] [--json]",
     "Rains --rain on a crystallizer's brine of a strength standing on --crust of salt, at each "
     "of\n"
     "--depths, 10 to 50 cm unless given, and gives the strength the brine falls to and the crust "
     "it\n"
     "takes back. The rain dissolves about as much salt at any depth, as it is the rain that comes "
     "to\n"
     "saturation, but a deeper brine is thinned less and stays nearer its working strength. Exits "
     "3\n"
     "when the storm takes back more than half the crust.",
     storm_command},
    {"survey", "what a survey of a pond's floor says of working it",
     "SURVEY --area AREA --depth LEN [--tolerance LEN] [--json]",
     "Reads spot heights of a pond's floor, columns x m, y m and floor m, each standing for an "
     "equal\n"
     "share of the pond's --area, and gives the floor's mean height and spread, the share that "
     "stands\n"
     "out of brine worked --depth over the mean, the share lying more than --tolerance, 2 cm "
     "unless\n"
     "given, below it where brine stands when drained, and the earth to cut and fill to bring the\n"
     "floor within the tolerance. Exits 3 when any of the floor stands dry.",
     survey_command},
    {"temperature", "how warm a pond's brine runs, month by month",
     "CLIMATE [--strength STRENGTH] [--albedo SHARE] [--json] [--svg FILE]",
     "Finds, for each month's mean day, the temperature at which a pond of fresh water, or of "
     "brine\n"
     "at --strength, gives off by evaporation, by its own radiation and to the air all the energy "
     "it\n"
     "takes in from the sun and the sky. Gives it beside the air's temperature, with the sunlight\n"
     "taken in and the heat carried off by evaporation and by the air.\n"
     "--svg draws the air's temperature and the brine's through the year.",
     temperature_command},
    {"tide", "the hours a day the tide lets seawater into the intake, and how much",
     "[WORKS] [--m2 M] [--s2 M] [--k1 M] [--o1 M] [--mean M] [--sill M] [--pond M] [--gate AREA] "
     "[--need VOLUME] [--days N] [--day N] [--climate FILE] [--svg FILE] [--json]",
     "Runs a tide of the given amplitudes, metres, about --mean, metres above the works' datum, a\n"
     "minute at a time for --days, a lunar month unless given, past a gate whose sill stands at\n"
     "--sill into an intake held at --pond, the sill unless given. Seawater runs in while the sea\n"
     "stands above both. Gives the hours open and the seawater a --gate lets in on the mean, "
     "least\n"
     "and most day; with --need, a day's seawater, the opening that lets it in on the least day, "
     "and\n"
     "reports a --gate that falls short of it.\n"
     "A works file with a tidal gate gives the tide, the sill and the opening, the intake pond's\n"
     "level from its floor and depth, and the seawater a day the works takes on its climate.\n"
     "--day gives the times a --gate stands open on that day of the run, the first unless given,\n"
     "and --svg draws three days of the tide against the sill and the intake.",
     tide_command},
    {"units", "the units each kind of quantity may be written in", "[--json]",
     "Lists each kind of quantity the program reads, the units it may be written in, and the unit\n"
     "a bare number is taken in: metres for a length, millimetres for a depth of water, hectares,\n"
     "cubic metres, degrees Celsius, hours, tonnes and so on. Brine strengths are read on their "
     "own,\n"
     "as degrees Baume, sg, g/kg, ppt, g/L or kg/m3.",
     units_command},
    {"wash", "salt washed of its bittern, and what washing costs",
     "[--crystallize BE-BE] [--liquor brine|seawater|fresh] [--ratio M3/T] [--efficiency PCT] "
     "[--fines PCT] [--json]",
     "Takes the salt a crystallizer gives, as purity works it out, and washes it: the --liquor, "
     "brine\n"
     "saturated with salt unless given, at --ratio cubic metres a tonne, 0.5 unless given, "
     "displaces\n"
     "--efficiency per cent of the bittern on the crystals (80) and carries off --fines per cent "
     "of\n"
     "the gypsum (50). Seawater and fresh water dissolve salt on the way. Gives the salt's make "
     "up\n"
     "before and after and the salt lost a tonne.",
     wash_command},
    {"winter", "brine stored deep through the wet months, and the strength it is drawn at",
     "CLIMATE [--strength BE] [--depth M] [--from MONTH --to MONTH] [--least BE] [--area AREA | "
     "--works WORKS] [--svg FILE] [--csv] [--json]",
     "Stores brine of --strength, 28 Be unless given, --depth deep (1.5 m) from the start of "
     "--from\n"
     "to the end of --to, or through the months after the site's longest drying season for a\n"
     "crystallizer's brine until it comes again. Gives each month's rain, evaporation, depth and\n"
     "strength, the brine drawn at the end and the depth that keeps it at --least, 3 Be under the\n"
     "strength stored unless given, or stronger, and reports a store that comes out weaker. With\n"
     "--area, the brine stored and drawn, cubic metres.\n"
     "--svg draws the strength month by month against the least.\n"
     "--works sizes the store to fill that works' crystallizers once with the brine drawn.",
     winter_command},
}};

constexpr std::array<Group, 10> groups{{
    {"brine",
     {"convert", "correct", "composition", "evaporate", "minerals", "activity", "mix", "rain"}},
    {"weathering it", {"storm", "settling", "tide", "winter", "", "", "", ""}},
    {"weather",
     {"climate", "penman", "season", "temperature", "pan", "risk", "compare", "scenario"}},
    {"the works",
     {"design", "ponds", "capacity", "seepage", "simulate", "freeboard", "pump", "sluice"}},
    {"building it", {"liner", "dikes", "survey", "lifts", "cost", "carbon", "expand", ""}},
    {"salt", {"harvest", "forecast", "rotation", "stack", "purity", "wash", "grade", "iodize"}},
    {"moving it", {"haul", "conveyor", "ship", "", "", "", "", ""}},
    {"the bittern", {"bittern", "outfall", "byproducts", "", "", "", "", ""}},
    {"the log", {"log", "levels", "check", "budget", "biology", "sensitivity", "report", ""}},
    {"about", {"explain", "units", "completion", "", "", "", "", ""}},
}};

}  // namespace

std::span<const Command> command_table() {
    return commands;
}

std::span<const Group> group_table() {
    return groups;
}

}  // namespace bl::cli
