#include "bitternline/climate.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <limits>
#include <optional>
#include <sstream>
#include <vector>

#include "bitternline/csv.hpp"
#include "bitternline/error.hpp"
#include "bitternline/text.hpp"
#include "bitternline/units.hpp"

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
    // a misspelt whole name is offered its month, never taken as it
    std::vector<std::string> candidates(whole.begin(), whole.end());
    auto near = text::nearest(w, candidates);
    throw InputError("a month is 1 to 12 or its name, not " + word +
                         (near ? "; did you mean " + *near + "?" : std::string()),
                     line);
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
    // a quantity may come in any of several units, its column named for the one it is in
    struct Column {
        std::size_t at;
        std::string heading;
        std::string unit;
    };
    auto one_of = [&](const char* quantity, const std::vector<std::string>& unit_names,
                      bool needed) {
        std::optional<Column> found;
        for (const std::string& u : unit_names) {
            std::string heading = std::string(quantity) + " " + u;
            if (t.has(heading)) {
                if (found) {
                    throw InputError("give " + found->heading + " or " + heading + ", not both");
                }
                found = Column{t.column(heading), heading, u};
            }
        }
        if (!found && needed) {
            throw InputError("a climate needs a " + std::string(quantity) + " column, in one of " +
                             [&] {
                                 std::string list;
                                 for (const std::string& u : unit_names) {
                                     list += (list.empty() ? "" : ", ") + u;
                                 }
                                 return list;
                             }());
        }
        return found;
    };
    Column temp = *one_of("temperature", {"c", "f"}, true);
    std::size_t rh = t.column("humidity %");
    Column wind = *one_of("wind", {"m/s", "km/h", "kn", "mph"}, true);
    Column rain = *one_of("rain", {"mm", "in"}, true);
    std::optional<Column> pan = one_of("pan", {"mm", "in"}, false);
    std::optional<std::size_t> intake;
    if (t.has("intake ppt")) {
        intake = t.column("intake ppt");
    }
    std::optional<std::size_t> rain_days;
    if (t.has("rain days")) {
        rain_days = t.column("rain days");
    }
    bool sun = t.has("sunshine h");
    bool rad = t.has("radiation mj/m2");
    if (sun == rad) {
        throw InputError(sun ? "give sunshine h or radiation mj/m2, not both"
                             : "a climate needs a sunshine h or a radiation mj/m2 column");
    }
    std::size_t light = t.column(sun ? "sunshine h" : "radiation mj/m2");
    auto in_si = [&](std::size_t r, const Column& col, units::Kind kind) {
        return units::held(t.number(r, col.at), col.unit, kind);
    };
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
        mo.temperature =
            within(in_si(r, temp, units::Kind::temperature), -30, 50, "temperature c", line);
        mo.humidity = within(t.number(r, rh), 0, 100, "humidity %", line) / 100;
        mo.wind = within(in_si(r, wind, units::Kind::speed), 0, 30, "wind m/s", line);
        double l = t.number(r, light);
        mo.sunshine = sun ? within(l, 0, 24, "sunshine h", line) : nan;
        mo.radiation = rad ? within(l, 0, 40, "radiation mj/m2", line) : nan;
        mo.rain =
            within(1000 * in_si(r, rain, units::Kind::depth), 0, 3000, "rain mm", line) / 1000;
        mo.pan =
            pan ? within(1000 * in_si(r, *pan, units::Kind::depth), 0, 1000, "pan mm", line) / 1000
                : nan;
        if (intake) {
            mo.intake = within(t.number(r, *intake), 1, 300, "intake ppt", line);
        }
        if (rain_days) {
            double d = t.number(r, *rain_days);
            if (d != std::floor(d) || d < 0 || d > days_in(m)) {
                throw InputError("rain days is a whole number of days in the month, not " +
                                     t.text(r, *rain_days),
                                 line);
            }
            mo.rain_days = d;
        }
    }
    for (std::size_t i = 0; i < seen.size(); ++i) {
        if (!seen[i]) {
            throw InputError("a climate gives every month; " + std::string(names[i]) +
                             " is missing");
        }
    }
    return c;
}

Climate shifted(const Climate& c, const Shift& shift) {
    if (!(shift.rain >= 0 && shift.wind >= 0 && shift.sun >= 0)) {
        throw InputError("rain, wind and sun are multiplied by no less than nothing");
    }
    Climate out = c;
    for (Month& m : out.months) {
        m.temperature += shift.warmer;
        m.rain *= shift.rain;
        m.wind *= shift.wind;
        m.sunshine *= shift.sun;
        m.radiation *= shift.sun;
        m.humidity = std::clamp(m.humidity + shift.humidity / 100, 0.0, 1.0);
        m.pan = nan;
    }
    return out;
}

std::string str(const Climate& c) {
    bool sun = std::isnan(c.months[0].radiation);
    bool pan = !std::isnan(c.annual_pan());
    bool intake = !std::isnan(c.months[0].intake);
    bool showers = !std::isnan(c.months[0].rain_days);
    std::string out;
    if (!c.site.empty()) {
        out += "# site: " + c.site + "\n";
    }
    out += "# latitude: " + text::fixed(c.latitude, 2) + "\n";
    out += "# elevation: " + text::fixed(c.elevation, 1) + "\n";
    out += "# wind height: " + text::fixed(c.wind_height, 1) + "\n";
    out += std::string("month,temperature c,humidity %,wind m/s,") +
           (sun ? "sunshine h" : "radiation mj/m2") + ",rain mm" + (pan ? ",pan mm" : "") +
           (intake ? ",intake ppt" : "") + (showers ? ",rain days" : "") + "\n";
    for (int m = 1; m <= 12; ++m) {
        const Month& mo = c.months[static_cast<std::size_t>(m - 1)];
        out += std::string(month_name(m)) + "," + text::fixed(mo.temperature, 2) + "," +
               text::fixed(100 * mo.humidity, 1) + "," + text::fixed(mo.wind, 2) + "," +
               text::fixed(sun ? mo.sunshine : mo.radiation, 2) + "," +
               text::fixed(1000 * mo.rain, 1) + (pan ? "," + text::fixed(1000 * mo.pan, 1) : "") +
               (intake ? "," + text::fixed(mo.intake, 2) : "") +
               (showers ? "," + text::fixed(mo.rain_days, 0) : "") + "\n";
    }
    return out;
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
