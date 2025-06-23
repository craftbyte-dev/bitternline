#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace bl::works {

/// What a pond does in the train: takes seawater in, concentrates it, crystallizes salt from it,
/// or holds the bittern left after.
enum class Stage { intake, concentrator, crystallizer, bittern };

/// The stage's name, as "crystallizer".
std::string_view stage_name(Stage s);

/// The stage named, if it is one.
std::optional<Stage> stage_named(std::string_view name);

/// One pond of the works.
struct Pond {
    /// Its name as the file gives it, as "P3" or "C12".
    std::string name;
    Stage stage;
    /// Its water surface, square metres.
    double area;
    /// The depth of brine it is worked at, metres.
    double depth;
    /// The strength brine comes in at and is passed on at, degrees Baume.
    double in;
    double out;
    /// The ponds it passes its brine to, shared between them, or none for the last.
    std::vector<std::string> feeds;
    /// What it loses through its floor, metres of water a day.
    double seepage;
    /// The height of its floor above the works' datum, metres, if the file gives it.
    std::optional<double> floor;
    /// A word about it from whoever keeps the file, shown with it.
    std::string note;
    /// The line of the file its section starts on.
    int line;
};

/// The tidal gate a works lets seawater in by.
struct Gate {
    /// The tide's amplitudes, metres: M2, then S2, K1 and O1 as far as the file gives them.
    std::vector<double> tide;
    /// The height of the gate's sill above the works' datum, metres.
    double sill;
    /// The gate's opening, square metres.
    double area;
};

/// A saltworks: its ponds and what it is asked to make.
struct Works {
    std::string name;
    /// The climate table, its path as the file gives it, resolved against the file's folder.
    std::string climate;
    /// The salinity of the seawater taken in, g/kg.
    double intake;
    /// The salt it is asked to make in a year, kilograms, or nothing when not asked.
    double production;
    /// The sea's mean level above the works' datum, metres, if the file gives it.
    std::optional<double> sea;
    /// The tidal gate seawater comes in by, if the file gives one.
    std::optional<Gate> gate;
    std::vector<Pond> ponds;

    /// The pond of a name; an InputError when there is none.
    const Pond& pond(std::string_view called) const;

    /// The ponds in the order brine flows through them, from those nothing feeds.
    std::vector<const Pond*> train() const;

    /// The water surface of every pond of a stage, square metres.
    double area(Stage s) const;

    /// The water surface of the whole works, square metres.
    double total_area() const;
};

/// The train drawn as a tree of what feeds what, the ponds nothing feeds at its roots, each pond
/// under the first that feeds it and named again, marked as met before, where another feeds it
/// too. Each line gives the pond, its stage and its strengths, and its note.
std::string tree(const Works& w);

/// Reads a works file: one [works] section with name, climate, intake, production and sea, the
/// sea's mean level above the works' datum, tide, sill and gate, the tide's amplitudes, the
/// height of the tidal gate's sill and its opening, given all three or none, and a
/// [pond NAME] section for each pond with stage, area, depth, in, out, feeds, seepage, floor,
/// the height of its floor above the works' datum, and a note. Throws
/// InputError naming the line of anything amiss: a key it does not take, a value it cannot read,
/// two ponds of a name, a pond feeding one that is not there, brine going round in a loop, or a
/// pond taking brine in at another strength than the one before it passes it on.
Works parse(std::string_view text, const std::string& folder = "");

/// Reads a works file; an InputError names the file.
Works load(const std::string& path);

}  // namespace bl::works
