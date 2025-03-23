#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "bitternline/purity.hpp"

namespace bl::grade {

/// What a buyer of salt asks for it, as shares of the dry salt; a limit of 1 asks nothing.
struct Grade {
    std::string_view name;
    double least_sodium_chloride;
    double most_calcium;
    double most_magnesium;
    double most_sulphate;
    double most_insoluble;
};

/// The grades salt is sold in, from the least asked to the most: stock and hides salt, road salt
/// for de-icing after ASTM D632, food salt after the Codex standard, water softener salt, and the
/// feed of a chlor-alkali plant.
const std::vector<Grade>& all();

/// Why salt of a make up falls short of a grade: one reason for each limit it passes, none when
/// it meets the grade.
std::vector<std::string> short_of(const purity::Salt& s, const Grade& g);

}  // namespace bl::grade
