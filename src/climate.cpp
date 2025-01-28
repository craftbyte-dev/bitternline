#include "bitternline/climate.hpp"

#include <cmath>
#include <fstream>
#include <limits>
#include <sstream>

#include "bitternline/csv.hpp"
#include "bitternline/error.hpp"
#include "bitternline/text.hpp"

namespace bl::climate {
namespace {

constexpr std::array<int, 12> month_days{31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
constexpr std::array<std::string_view, 12> names{"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                                 "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
constexpr double nan = std::numeric_limits<double>::quiet_NaN();

int month_of(const std::string& word, int line) {
    if (auto n = text::number(word)) {
        if (*n >= 1 && *n <= 12 && *n == std::floor(*n)) {
            return static_cast<int>(*n);
        }
    }
    // the three letters or the whole name, so a misspelt month is caught rather than guessed
    constexpr std::array<std::string_view, 12> whole{
        "january", "february", "march",     "april",   "may",      "june",
        "july",    "august",   "september", "october", "november", "december"};
    std::string w = text::lower(word);
    for (std::size_t i = 0; i < names.size(); ++i) {
        if (text::lower(names[i]) == w || whole[i] == w) {
            return static_cast<int>(i) + 1;
        }
    }
    throw InputError("a month is 1 to 12 or its name, not " + word, line);
}

double within(double v, double lo, double hi, const char* what, int line) {
    if (!(v >= lo && v <= hi)) {
        throw InputError(std::string(what) + " is from " + text::fixed(lo, 0) + " to " +
                             text::fixed(hi, 0) + ", not " + text::fixed(v, 1),
                         line);
    }
    return v;
}

// "# key: value" lines carry the site's particulars
void particulars(std::string_view input, Climate& c) {
    int at = 0;
    std::size_t start = 0;
    while (start < input.size()) {
        std::size_t end = input.find('\n', start);
        std::string_view line =
            text::trim(input.substr(start, end == input.npos ? input.npos : end - start));
        start = end == input.npos ? input.size() : end + 1;
        ++at;
        if (line.empty() || line[0] != '#') {
            continue;
        }
        std::string_view body = text::trim(line.substr(1));
        std::size_t colon = body.find(':');
        if (colon == body.npos) {
            continue;
        }
        std::string key = text::lower(text::trim(body.substr(0, colon)));
        std::string value(text::trim(body.substr(colon + 1)));
        auto number = [&](double lo, double hi) {
            auto v = text::number(value);
            if (!v) {
                throw InputError(key + " is a number, not " + value, at);
            }
            return within(*v, lo, hi, key.c_str(), at);
        };
        if (key == "site") {
            c.site = value;
        } else if (key == "latitude") {
            c.latitude = number(-66, 66);
        } else if (key == "elevation") {
            c.elevation = number(-430, 3000);
        } else if (key == "wind height") {
            c.wind_height = number(0.5, 50);
        }
    }
}

}  // namespace

int days_in(int month) {
    if (month < 1 || month > 12) {
        throw InputError("a month is 1 to 12, not " + std::to_string(month));
    }
    return month_days[static_cast<std::size_t>(month - 1)];
}

std::string_view month_name(int month) {
    days_in(month);
    return names[static_cast<std::size_t>(month - 1)];
}

double Climate::annual_rain() const {
    double sum = 0;
    for (const Month& m : months) {
        sum += m.rain;
    }
    return sum;
}

double Climate::annual_pan() const {
    double sum = 0;
    for (const Month& m : months) {
        sum += m.pan;
    }
    return sum;
}

double Climate::mean_temperature() const {
    double sum = 0;
    for (const Month& m : months) {
        sum += m.temperature;
    }
    return sum / 12;
}

Climate parse(std::string_view text) {
    Climate c;
    particulars(text, c);
    csv::Table t = csv::parse(text);
    std::size_t month = t.column("month");
    std::size_t temp = t.column("temperature c");
    std::size_t rh = t.column("humidity %");
    std::size_t wind = t.column("wind m/s");
    std::size_t rain = t.column("rain mm");
    bool sun = t.has("sunshine h");
    bool rad = t.has("radiation mj/m2");
    if (sun == rad) {
        throw InputError(sun ? "give sunshine h or radiation mj/m2, not both"
                             : "a climate needs a sunshine h or a radiation mj/m2 column");
    }
    std::size_t light = t.column(sun ? "sunshine h" : "radiation mj/m2");
    bool pan = t.has("pan mm");
    std::array<bool, 12> seen{};
    for (std::size_t r = 0; r < t.size(); ++r) {
        int line = t.line(r);
        int m = month_of(t.text(r, month), line);
        auto i = static_cast<std::size_t>(m - 1);
        if (seen[i]) {
            throw InputError(std::string(names[i]) + " comes twice", line);
        }
        seen[i] = true;
        Month& mo = c.months[i];
        mo.temperature = within(t.number(r, temp), -30, 50, "temperature c", line);
        mo.humidity = within(t.number(r, rh), 0, 100, "humidity %", line) / 100;
        mo.wind = within(t.number(r, wind), 0, 30, "wind m/s", line);
        double l = t.number(r, light);
        mo.sunshine = sun ? within(l, 0, 24, "sunshine h", line) : nan;
        mo.radiation = rad ? within(l, 0, 40, "radiation mj/m2", line) : nan;
        mo.rain = within(t.number(r, rain), 0, 3000, "rain mm", line) / 1000;
        mo.pan =
            pan ? within(t.number(r, t.column("pan mm")), 0, 1000, "pan mm", line) / 1000 : nan;
    }
    for (std::size_t i = 0; i < seen.size(); ++i) {
        if (!seen[i]) {
            throw InputError("a climate gives every month; " + std::string(names[i]) +
                             " is missing");
        }
    }
    return c;
}

Climate load(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        throw InputError("cannot read " + path);
    }
    std::ostringstream text;
    text << in.rdbuf();
    try {
        return parse(text.str());
    } catch (const InputError& e) {
        throw e.from(path);
    }
}

}  // namespace bl::climate
