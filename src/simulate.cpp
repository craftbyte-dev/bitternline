#include "bitternline/simulate.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <string>

#include "bitternline/activity.hpp"
#include "bitternline/brine.hpp"
#include "bitternline/error.hpp"
#include "bitternline/evaporation.hpp"
#include "bitternline/harvest.hpp"
#include "bitternline/heat.hpp"
#include "bitternline/path.hpp"
#include "bitternline/text.hpp"

namespace bl::simulate {
namespace {

constexpr std::size_t halite = static_cast<std::size_t>(Mineral::halite);

// the depth under which a pond is taken to be dry, metres
constexpr double dry_depth = 0.005;

void count(std::array<double, ion_count>& into, const Brine& b) {
    for (std::size_t i = 0; i < ion_count; ++i) {
        into[i] += b.moles(static_cast<Ion>(i));
    }
}

// takes a volume of brine out of a pond, as a parcel of its own
Brine draw(Pond& p, double volume, double celsius) {
    double share = std::clamp(volume / p.volume(celsius), 0.0, 1.0);
    Brine out = p.brine.portion(std::max(share, 1e-12));
    p.brine = p.brine.portion(std::max(1 - share, 1e-12));
    return out;
}

// the salt on the floors of the crystallizers, or of the ponds before them
double halite_on(const std::vector<Pond>& ponds, bool crystallizers) {
    double kg = 0;
    for (const Pond& p : ponds) {
        works::Stage s = p.pond->stage;
        bool before = s == works::Stage::intake || s == works::Stage::concentrator;
        if (crystallizers ? s == works::Stage::crystallizer : before) {
            kg += p.floor[halite] * molar_mass(Mineral::halite) / 1000;
        }
    }
    return kg;
}

class Runner {
  public:
    Runner(const works::Works& w, const climate::Climate& c, const Options& o)
        : works_(w), climate_(c), options_(o), train_(w.train()) {
        // the brine each pond starts with: its own working brine, or seawater
        std::vector<double> marks;
        double intake_be = brine::baume(brine::gravity20(w.intake));
        for (const works::Pond* p : train_) {
            marks.push_back(std::max(intake_be, (p->in + p->out) / 2));
        }
        std::vector<double> sorted = marks;
        std::sort(sorted.begin(), sorted.end());
        std::vector<path::Stage> walk = path::evaporate(sorted, {25, w.intake});
        for (std::size_t i = 0; i < train_.size(); ++i) {
            const works::Pond* p = train_[i];
            Brine b = Brine::seawater(w.intake);
            if (o.warm) {
                for (std::size_t k = 1; k < walk.size(); ++k) {
                    if (std::abs(walk[k].baume - marks[i]) < 1e-6) {
                        b = walk[k].brine;
                    }
                }
            }
            double kg = p->area * p->depth * brine::density(b.salinity(), 25);
            ponds_.push_back(Pond{p, scaled(b, kg), {}});
            index_[p] = i;
        }
    }

    Result go() {
        Result r;
        r.train = train_;
        r.start = ponds_;
        int years =
            options_.record.empty() ? options_.years : static_cast<int>(options_.record.size());
        years_ = years;
        seeped_.assign(ponds_.size(), 0);
        for (int y = 0; y < years; ++y) {
            year_ = y;
            Month total{};
            total.month =
                options_.record.empty() ? y + 1 : options_.record[static_cast<std::size_t>(y)].year;
            for (int k = 0; k < 12; ++k) {
                int m = (options_.first_month - 1 + k) % 12 + 1;
                Month month{};
                month.month = m;
                double crystallized = halite_on(ponds_, true);
                double stray = halite_on(ponds_, false);
                warm(m);
                for (int d = 0; d < climate::days_in(m); ++d) {
                    day_ = d;
                    day(m, month);
                }
                month.salt = halite_on(ponds_, true) - crystallized;
                month.stray_salt = halite_on(ponds_, false) - stray;
                double t = temperature(m);
                for (const Pond& p : ponds_) {
                    month.baume.push_back(p.baume());
                    month.depth.push_back(p.depth(t));
                }
                month.celsius = brine_c_;
                if (y + 1 == years) {
                    r.months.push_back(month);
                }
                total.intake += month.intake;
                total.rain += month.rain;
                total.evaporated += month.evaporated;
                total.seeped += month.seeped;
                total.bittern += month.bittern;
                total.salt += month.salt;
                total.stray_salt += month.stray_salt;
                total.baume = month.baume;
                total.depth = month.depth;
            }
            r.years.push_back(total);
        }
        r.ponds = ponds_;
        r.taken_in = taken_in_;
        r.seeped = seeped_;
        r.let_out = let_out_;
        return r;
    }

  private:
    static Brine scaled(const Brine& b, double kilograms) {
        double share = kilograms / b.mass();
        std::array<double, ion_count> moles{};
        for (std::size_t i = 0; i < ion_count; ++i) {
            moles[i] = b.moles(static_cast<Ion>(i)) * share;
        }
        return Brine(b.water() * share, moles);
    }

    double temperature(int month) const {
        double t =
            climate_.months[static_cast<std::size_t>(month - 1)].temperature + options_.warmer;
        return std::clamp(t, 0.0, 60.0);
    }

    bool ready(const Pond& p) const { return p.baume() >= p.pond->out - 1e-9; }

    // the share of its seepage a pond still loses through the salt it has laid on its floor
    double sealed(const Pond& p) const {
        if (!options_.seal) {
            return 1;
        }
        double kg = p.floor[halite] * molar_mass(Mineral::halite) / 1000;
        double crust = harvest::crust(kg, p.pond->area);
        return 0.1 + 0.9 * std::exp(-crust / 0.02);
    }

    // each pond's brine temperature for the month, from its heat balance or the air's
    void warm(int m) {
        brine_c_.assign(ponds_.size(), temperature(m));
        if (!options_.heat) {
            return;
        }
        for (std::size_t i = 0; i < ponds_.size(); ++i) {
            double aw = std::max(0.3, activity::water_activity(ponds_[i].brine));
            double t = heat::equilibrium(climate_, m, aw, options_.albedo).celsius;
            brine_c_[i] = std::clamp(t, 0.0, 60.0);
        }
    }

    void day(int m, Month& month) {
        intake_ = climate_.months[static_cast<std::size_t>(m - 1)].intake;
        double t = temperature(m);
        const climate::Month& weather = climate_.months[static_cast<std::size_t>(m - 1)];
        double month_rain = options_.record.empty()
                                ? weather.rain
                                : options_.record[static_cast<std::size_t>(year_)]
                                      .rain[static_cast<std::size_t>(m - 1)];
        double rain = month_rain / climate::days_in(m);
        // on rain days the month's rain falls in so many showers, spread through it
        double showers = weather.rain_days;
        if (!std::isnan(showers)) {
            int days = climate::days_in(m);
            auto before = static_cast<long>(std::floor(day_ * showers / days));
            auto after = static_cast<long>(std::floor((day_ + 1) * showers / days));
            rain = showers > 0 && after > before ? month_rain / showers : 0;
        }
        for (std::size_t i = 0; i < ponds_.size(); ++i) {
            Pond& p = ponds_[i];
            double area = p.pond->area;
            // a pond drawn down to a film is dry, and the sun has nothing more to take; a last
            // bittern holds its water at about a third of fresh water's vapour pressure
            if (p.depth(t) > dry_depth) {
                double aw = std::max(0.3, activity::water_activity(p.brine));
                double e =
                    std::max(0.0, evaporation::penman(climate_, m, aw, options_.albedo).total);
                double water = std::min(e * area * 1000, 0.5 * p.brine.water());
                p.brine.evaporate(water);
                month.evaporated += water / 1000;
            }
            p.brine.dilute(rain * area * 1000);
            month.rain += rain * area;
            if (p.pond->seepage > 0) {
                double v = std::min(p.pond->seepage * area * sealed(p), 0.5 * p.volume(t));
                count(let_out_, draw(p, v, t));
                month.seeped += v;
                if (year_ + 1 == years_) {
                    seeped_[i] += v;
                }
            }
            settle(p.brine, p.floor, brine_c_[i]);
        }
        // crystallizers at their outlet strength let their bittern out
        for (Pond& p : ponds_) {
            if (p.pond->stage == works::Stage::crystallizer && ready(p)) {
                double keep = options_.least_depth * p.pond->area;
                double v = p.volume(t) - keep;
                if (v > 0) {
                    pass_on(p, draw(p, v, t), t, month);
                }
            }
        }
        // each pond, the last first, tops itself up from those that feed it
        for (auto it = train_.rbegin(); it != train_.rend(); ++it) {
            top_up(ponds_[index_[*it]], t, month);
        }
        // bittern ponds spill what they cannot hold
        for (Pond& p : ponds_) {
            if (p.pond->stage == works::Stage::bittern) {
                double most = (p.pond->depth + options_.spill) * p.pond->area;
                if (p.volume(t) > most) {
                    double v = p.volume(t) - most;
                    count(let_out_, draw(p, v, t));
                    month.bittern += v;
                }
            }
        }
    }

    // bittern goes to the ponds the crystallizer feeds, or to the sea when it feeds none
    void pass_on(const Pond& from, const Brine& b, double t, Month& month) {
        double v = b.mass() / brine::density(b.salinity(), t);
        if (from.pond->feeds.empty()) {
            month.bittern += v;
            count(let_out_, b);
            return;
        }
        double share = 1.0 / static_cast<double>(from.pond->feeds.size());
        for (const std::string& name : from.pond->feeds) {
            Pond& to = ponds_[index_[&works_.pond(name)]];
            to.brine.add(b.portion(share));
        }
    }

    void top_up(Pond& p, double t, Month& month) {
        double want = p.pond->area * p.pond->depth - p.volume(t);
        if (want <= 0 || p.pond->stage == works::Stage::bittern) {
            return;
        }
        std::vector<Pond*> sources;
        for (Pond& q : ponds_) {
            for (const std::string& f : q.pond->feeds) {
                if (text::lower(f) == text::lower(p.pond->name) &&
                    q.pond->stage != works::Stage::crystallizer) {
                    sources.push_back(&q);
                }
            }
        }
        if (sources.empty()) {
            // the month's own intake strength when the climate gives one
            double s = std::isnan(intake_) ? works_.intake : intake_;
            double kg = want * brine::density(s, t);
            Brine sea = scaled(Brine::seawater(s), kg);
            count(taken_in_, sea);
            p.brine.add(sea);
            month.intake += want;
            return;
        }
        // brine runs on through the concentrators as they draw down, but a crystallizer takes
        // only brine that has reached the strength its feeder passes it on at, unless it is
        // nearly dry, when a salt maker would rather feed it brine a little short of that
        bool nearly_dry = p.depth(t) < 2 * options_.least_depth;
        for (Pond* q : sources) {
            bool near = q->baume() >= q->pond->out - options_.slack;
            if (p.pond->stage == works::Stage::crystallizer && !ready(*q) &&
                !(nearly_dry && near)) {
                continue;
            }
            double spare = q->volume(t) - options_.least_depth * q->pond->area;
            double v = std::min(want / static_cast<double>(sources.size()), spare);
            if (v > 0) {
                p.brine.add(draw(*q, v, t));
            }
        }
    }

    const works::Works& works_;
    const climate::Climate& climate_;
    Options options_;
    std::vector<const works::Pond*> train_;
    std::vector<Pond> ponds_;
    std::map<const works::Pond*, std::size_t> index_;
    std::array<double, ion_count> taken_in_{};
    std::array<double, ion_count> let_out_{};
    std::vector<double> brine_c_;
    int year_ = 0;
    int day_ = 0;
    double intake_ = std::numeric_limits<double>::quiet_NaN();
    int years_ = 1;
    std::vector<double> seeped_;
};

}  // namespace

double Pond::volume(double celsius) const {
    return brine.mass() / brine::density(brine.salinity(), celsius);
}

double Pond::depth(double celsius) const {
    return volume(celsius) / pond->area;
}

double Pond::baume() const {
    return brine::baume(brine::gravity20(brine.salinity()));
}

Month Result::year() const {
    Month y{};
    for (const Month& m : months) {
        y.intake += m.intake;
        y.rain += m.rain;
        y.evaporated += m.evaporated;
        y.seeped += m.seeped;
        y.bittern += m.bittern;
        y.salt += m.salt;
        y.stray_salt += m.stray_salt;
    }
    if (!months.empty()) {
        y.baume = months.back().baume;
        y.depth = months.back().depth;
        // the year's mean temperature of each pond's brine
        y.celsius.assign(months.front().celsius.size(), 0);
        for (const Month& m : months) {
            for (std::size_t i = 0; i < m.celsius.size(); ++i) {
                y.celsius[i] += m.celsius[i] / static_cast<double>(months.size());
            }
        }
    }
    return y;
}

Result run(const works::Works& w, const climate::Climate& c, const Options& options) {
    if (options.years < 1 || options.years > 50) {
        throw DesignError("a run is from 1 to 50 years, not " + std::to_string(options.years));
    }
    if (options.first_month < 1 || options.first_month > 12) {
        throw DesignError("a year starts in a month from 1 to 12, not " +
                          std::to_string(options.first_month));
    }
    return Runner(w, c, options).go();
}

}  // namespace bl::simulate
