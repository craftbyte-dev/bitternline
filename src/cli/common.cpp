#include <algorithm>
#include <cmath>
#include <fstream>
#include <string>

#include "bitternline/brine.hpp"
#include "bitternline/climate.hpp"
#include "bitternline/error.hpp"
#include "bitternline/path.hpp"
#include "bitternline/text.hpp"
#include "bitternline/version.hpp"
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

json::Value document(const std::string& kind) {
    json::Value v = json::Value::object();
    v.put("generator", std::string("bitternline ") + version).put("kind", kind);
    return v;
}

Brine brine_at(double s, double celsius) {
    return path::brine_at(s, {celsius, brine::seawater_salinity});
}

std::string mm(double metres, int places) {
    return std::isnan(metres) ? "" : text::fixed(1000 * metres, places);
}

svg::Chart month_chart(const std::string& title, const std::string& y_label) {
    svg::Chart chart;
    chart.title = title;
    chart.y_label = y_label;
    for (int m = 1; m <= 12; ++m) {
        chart.x_names.emplace_back(climate::month_name(m));
    }
    return chart;
}

svg::Series month_series(const std::string& name, const std::array<double, 12>& values,
                         std::size_t colour, bool bars) {
    svg::Series s{name, {}, {}, svg::colour(colour), false, bars};
    for (std::size_t i = 0; i < 12; ++i) {
        s.x.push_back(static_cast<double>(i + 1));
        s.y.push_back(values[i]);
    }
    return s;
}

void save(const std::string& path, const std::string& text) {
    std::ofstream out(path, std::ios::binary);
    if (!out) {
        throw InputError("cannot write " + path);
    }
    out << text;
    if (!out) {
        throw InputError("cannot write all of " + path);
    }
}

double percent(Args& args, std::string_view name, double fallback) {
    auto v = args.number(name);
    if (!v) {
        return fallback;
    }
    if (!(*v >= 0 && *v < 100)) {
        throw UsageError("--" + std::string(name) + " is a percentage from 0 up to 100");
    }
    return *v / 100;
}

double kg(const Deposit& d, Mineral m) {
    return d[static_cast<std::size_t>(m)] * molar_mass(m) / 1000;
}

double bittern_kg(const Deposit& d) {
    return kg(d, Mineral::epsomite) + kg(d, Mineral::sylvite) + kg(d, Mineral::carnallite) +
           kg(d, Mineral::bischofite);
}

json::Value deposit_json(const Deposit& d, double scale) {
    json::Value v = json::Value::object();
    for (std::size_t i = 0; i < mineral_count; ++i) {
        auto m = static_cast<Mineral>(i);
        if (d[i] > 0) {
            v.put(std::string(name(m)) + "_kg", kg(d, m) * scale);
        }
    }
    return v;
}

json::Value ions_json(const Brine& b) {
    json::Value v = json::Value::object();
    for (std::size_t i = 0; i < ion_count; ++i) {
        auto ion = static_cast<Ion>(i);
        v.put(std::string(symbol(ion)) + "_g_per_kg",
              1000 * b.moles(ion) * molar_mass(ion) / 1000 / b.mass());
    }
    return v;
}

double strength_word(const std::string& word, std::string_view what) {
    try {
        return brine::parse_strength(word);
    } catch (const InputError& e) {
        throw UsageError(std::string(what) + ": " + e.detail());
    }
}

}  // namespace bl::cli
