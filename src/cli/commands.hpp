#pragma once

#include <array>
#include <istream>
#include <optional>
#include <ostream>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "args.hpp"
#include "bitternline/climate.hpp"
#include "bitternline/json.hpp"
#include "bitternline/minerals.hpp"
#include "bitternline/seawater.hpp"
#include "bitternline/svg.hpp"
#include "bitternline/works.hpp"

namespace bl::cli {

/// The streams a command reads from and writes to.
struct Streams {
    std::istream& in;
    std::ostream& out;
};

/// A command of the bitternline program.
struct Command {
    std::string_view name;
    std::string_view summary;
    std::string_view usage;
    /// What it prints and what its options do, shown by --help.
    std::string_view details;
    int (*run)(Args&, Streams&);
};

/// Commands under a title, as the overview lists them; an empty name leaves a gap.
struct Group {
    std::string_view title;
    std::array<std::string_view, 8> names;
};

/// Every command the program has, in name order, and the groups the overview lists them in.
std::span<const Command> command_table();
std::span<const Group> group_table();

/// Labels and values printed one to a line, the values lined up after the longest label.
void facts(std::ostream& out, const std::vector<std::pair<std::string, std::string>>& rows);

/// A brine strength given as a word on the command line, in any unit parse_strength reads; the
/// option's name goes into the message when it cannot be read.
double strength_word(const std::string& word, std::string_view what);

/// A JSON object that says what wrote it, for every document a command prints. Quantities in
/// documents are SI with temperatures in degrees Celsius, and each key names its unit.
json::Value document(const std::string& kind);

/// A deposit as a JSON object of mineral and kilograms, each mineral that is in it.
json::Value deposit_json(const Deposit& d, double scale = 1);

/// A brine's ions as a JSON object of symbol and grams in a kilogram of the brine.
json::Value ions_json(const Brine& b);

/// The brine at a strength: seawater thinned when it is weaker than seawater, the brine seawater
/// leaves when evaporated to it at a temperature when stronger.
Brine brine_at(double salinity, double celsius);

/// The climate a works runs under: the file given on the command line, or else the one its works
/// file names. A UsageError when neither gives one.
climate::Climate works_climate(const works::Works& w, const std::optional<std::string>& path);

/// The salt a year a command moves, kilograms: the --mass given, or what the works file named in
/// `words` makes on its climate, whose name it then sets. A UsageError for both or neither, the
/// message naming what the salt is `moved` as.
double salt_a_year(const std::vector<std::string>& words, std::optional<double> mass,
                   const std::optional<std::string>& climate_path, std::string& name,
                   const std::string& moved);

/// A crystallizer's window written as two strengths, as 25.7-29.
std::pair<double, double> window(const std::string& word);

/// A percentage option from 0 up to 100, as a share.
double percent(Args& args, std::string_view name, double fallback);

/// Metres as whole millimetres, or nothing for a figure that is not a number.
std::string mm(double metres, int places = 0);

/// A chart of the twelve months, January first, with a title and a label up its side.
svg::Chart month_chart(const std::string& title, const std::string& y_label);

/// A series of twelve monthly figures for a month chart, as bars or as a line.
svg::Series month_series(const std::string& name, const std::array<double, 12>& values,
                         std::size_t colour, bool bars);

/// Writes a file as given, an InputError naming it if it cannot be written.
void save(const std::string& path, const std::string& text);

/// The kilograms of a mineral in a deposit.
double kg(const Deposit& d, Mineral m);

/// The kilograms of the bittern salts in a deposit: epsomite, sylvite, carnallite, bischofite.
double bittern_kg(const Deposit& d);

int activity_command(Args& args, Streams& io);
int biology_command(Args& args, Streams& io);
int bittern_command(Args& args, Streams& io);
int budget_command(Args& args, Streams& io);
int byproducts_command(Args& args, Streams& io);
int capacity_command(Args& args, Streams& io);
int carbon_command(Args& args, Streams& io);
int check_command(Args& args, Streams& io);
int climate_command(Args& args, Streams& io);
int compare_command(Args& args, Streams& io);
int completion_command(Args& args, Streams& io);
int composition_command(Args& args, Streams& io);
int convert_command(Args& args, Streams& io);
int conveyor_command(Args& args, Streams& io);
int correct_command(Args& args, Streams& io);
int cost_command(Args& args, Streams& io);
int design_command(Args& args, Streams& io);
int dikes_command(Args& args, Streams& io);
int evaporate_command(Args& args, Streams& io);
int expand_command(Args& args, Streams& io);
int explain_command(Args& args, Streams& io);
int forecast_command(Args& args, Streams& io);
int freeboard_command(Args& args, Streams& io);
int grade_command(Args& args, Streams& io);
int harvest_command(Args& args, Streams& io);
int haul_command(Args& args, Streams& io);
int iodize_command(Args& args, Streams& io);
int levels_command(Args& args, Streams& io);
int lifts_command(Args& args, Streams& io);
int liner_command(Args& args, Streams& io);
int log_command(Args& args, Streams& io);
int minerals_command(Args& args, Streams& io);
int mix_command(Args& args, Streams& io);
int outfall_command(Args& args, Streams& io);
int pan_command(Args& args, Streams& io);
int penman_command(Args& args, Streams& io);
int ponds_command(Args& args, Streams& io);
int pump_command(Args& args, Streams& io);
int purity_command(Args& args, Streams& io);
int rain_command(Args& args, Streams& io);
int report_command(Args& args, Streams& io);
int risk_command(Args& args, Streams& io);
int rotation_command(Args& args, Streams& io);
int scenario_command(Args& args, Streams& io);
int season_command(Args& args, Streams& io);
int seepage_command(Args& args, Streams& io);
int sensitivity_command(Args& args, Streams& io);
int settling_command(Args& args, Streams& io);
int ship_command(Args& args, Streams& io);
int simulate_command(Args& args, Streams& io);
int sluice_command(Args& args, Streams& io);
int stack_command(Args& args, Streams& io);
int storm_command(Args& args, Streams& io);
int survey_command(Args& args, Streams& io);
int temperature_command(Args& args, Streams& io);
int tide_command(Args& args, Streams& io);
int units_command(Args& args, Streams& io);
int wash_command(Args& args, Streams& io);
int winter_command(Args& args, Streams& io);

}  // namespace bl::cli
