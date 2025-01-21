#include <algorithm>
#include <string>

#include "bitternline/brine.hpp"
#include "bitternline/error.hpp"
#include "commands.hpp"

namespace bl::cli {

void facts(std::ostream& out, const std::vector<std::pair<std::string, std::string>>& rows) {
    std::size_t width = 0;
    for (const auto& r : rows) {
        width = std::max(width, r.first.size());
    }
    for (const auto& r : rows) {
        out << r.first << std::string(width - r.first.size() + 2, ' ') << r.second << "\n";
    }
}

double strength_word(const std::string& word, std::string_view what) {
    try {
        return brine::parse_strength(word);
    } catch (const InputError& e) {
        throw UsageError(std::string(what) + ": " + e.detail());
    }
}

}  // namespace bl::cli
