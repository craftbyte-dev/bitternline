#include "bitternline/season.hpp"

#include <algorithm>

#include "bitternline/evaporation.hpp"

namespace bl::season {

Season of(const climate::Climate& c, double aw, double albedo) {
    Season s{};
    std::array<bool, 12> dry{};
    for (int m = 1; m <= 12; ++m) {
        auto i = static_cast<std::size_t>(m - 1);
        s.evaporation[i] =
            std::max(0.0, evaporation::penman(c, m, aw, albedo).total) * climate::days_in(m);
        s.rain[i] = c.months[i].rain;
        dry[i] = s.evaporation[i] > s.rain[i];
        s.year += s.evaporation[i] - s.rain[i];
    }
    // the longest run of drying months, looking twice round the year so a run may cross it
    int best = 0;
    int best_end = -1;
    int run = 0;
    for (int k = 0; k < 24; ++k) {
        if (dry[static_cast<std::size_t>(k % 12)]) {
            run = std::min(run + 1, 12);
            if (run > best) {
                best = run;
                best_end = k;
            }
        } else {
            run = 0;
        }
    }
    if (best == 0) {
        return s;
    }
    s.months = best;
    s.last = best_end % 12 + 1;
    s.first = (best_end - best + 1) % 12 + 1;
    for (int k = 0; k < best; ++k) {
        auto i = static_cast<std::size_t>((best_end - k) % 12);
        s.net += s.evaporation[i] - s.rain[i];
    }
    return s;
}

bool within(const Season& s, int month) {
    if (s.months == 0) {
        return false;
    }
    if (s.months == 12) {
        return true;
    }
    return s.first <= s.last ? month >= s.first && month <= s.last
                             : month >= s.first || month <= s.last;
}

}  // namespace bl::season
