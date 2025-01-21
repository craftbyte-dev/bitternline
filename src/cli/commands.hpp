#pragma once

#include <istream>
#include <ostream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "args.hpp"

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

/// Labels and values printed one to a line, the values lined up after the longest label.
void facts(std::ostream& out, const std::vector<std::pair<std::string, std::string>>& rows);

/// A brine strength given as a word on the command line, in any unit parse_strength reads; the
/// option's name goes into the message when it cannot be read.
double strength_word(const std::string& word, std::string_view what);

int convert_command(Args& args, Streams& io);
int correct_command(Args& args, Streams& io);

}  // namespace bl::cli
