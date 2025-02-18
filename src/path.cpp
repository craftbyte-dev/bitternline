#include "bitternline/path.hpp"

#include <cmath>
#include <string>

#include "bitternline/brine.hpp"
#include "bitternline/error.hpp"
#include "bitternline/text.hpp"

namespace bl::path {
namespace {

// the furthest seawater is taken, past the last of the bischofite
constexpr double furthest = 150;

double baume_of(const Brine& b) {
    return brine::baume(brine::gravity20(b.salinity()));
}

double baume_of_salinity(double s) {
    return brine::baume(brine::gravity20(s));
}

void add_to(Deposit& into, const Deposit& d) {
    for (std::size_t i = 0; i < mineral_count; ++i) {
        into[i] += d[i];
    }
}

// a parcel taken to a concentration from where it is, its crystals left behind
struct Step {
    Brine brine;
    Deposit laid;
};

Step take_to(const Brine& from, double concentration, double celsius) {
    Step s{from, {}};
    double water = from.water() * from.concentration() / concentration;
    s.brine.evaporate(from.water() - water);
    s.laid = precipitate(s.brine, celsius);
    return s;
}

class Walker {
  public:
    explicit Walker(const Options& o)
        : options_(o),
          brine_(Brine::seawater(o.salinity, brine::density(o.salinity, o.celsius))),
          start_water_(brine_.water()) {}

    Stage stage() const {
        double s = brine_.salinity();
        double g = brine::gravity20(s);
        return Stage{brine::baume(g),
                     g,
                     s,
                     brine_.concentration(),
                     brine_.mass() / brine::density(s, options_.celsius),
                     start_water_ - brine_.water() - hydrate_water(),
                     laid_,
                     total_,
                     brine_};
    }

    // walks on to a strength, landing on it by halving the last step
    void to(double mark) {
        laid_ = {};
        while (baume_of(brine_) < mark - 1e-9) {
            double cf = brine_.concentration();
            if (cf >= furthest) {
                throw DesignError("seawater brine never reaches " + text::fixed(mark, 1) +
                                  " Be; the last bittern stops at " +
                                  text::fixed(baume_of(brine_), 1));
            }
            Step next = take_to(brine_, std::min(furthest, cf * 1.005), options_.celsius);
            if (baume_of(next.brine) > mark) {
                double lo = cf;
                double hi = next.brine.concentration();
                for (int i = 0; i < 60; ++i) {
                    double mid = (lo + hi) / 2;
                    (baume_of(take_to(brine_, mid, options_.celsius).brine) < mark ? lo : hi) = mid;
                }
                next = take_to(brine_, hi, options_.celsius);
            }
            brine_ = next.brine;
            add_to(laid_, next.laid);
            add_to(total_, next.laid);
        }
    }

  private:
    // water locked in the hydrated crystals, which left the brine but not to the sun
    double hydrate_water() const {
        double kg = 0;
        for (std::size_t i = 0; i < mineral_count; ++i) {
            kg += total_[i] * waters(static_cast<Mineral>(i)) * 0.0180153;
        }
        return kg;
    }

    Options options_;
    Brine brine_;
    double start_water_;
    Deposit laid_{};
    Deposit total_{};
};

}  // namespace

std::vector<Stage> evaporate(const std::vector<double>& marks, const Options& options) {
    Walker w(options);
    std::vector<Stage> out{w.stage()};
    double last = out.front().baume;
    for (double mark : marks) {
        if (!(mark >= last - 1e-9)) {
            throw DesignError("the strengths along the path rise from the seawater's " +
                              text::fixed(out.front().baume, 1) + " Be, but " +
                              text::fixed(mark, 1) + " comes after " + text::fixed(last, 1));
        }
        w.to(mark);
        out.push_back(w.stage());
        last = mark;
    }
    return out;
}

std::optional<double> onset(Mineral m, const Options& options) {
    // walks in small steps until the mineral is first laid down, then halves back to its start
    auto k = static_cast<std::size_t>(m);
    Brine b = Brine::seawater(options.salinity);
    while (b.concentration() < furthest) {
        Step next = take_to(b, b.concentration() * 1.01, options.celsius);
        if (next.laid[k] > 0) {
            double lo = b.concentration();
            double hi = next.brine.concentration();
            for (int i = 0; i < 60; ++i) {
                double mid = (lo + hi) / 2;
                (take_to(b, mid, options.celsius).laid[k] > 0 ? hi : lo) = mid;
            }
            return baume_of(take_to(b, lo, options.celsius).brine);
        }
        b = next.brine;
    }
    return std::nullopt;
}

Brine brine_at(double salinity, const Options& options) {
    if (salinity <= options.salinity) {
        Brine b = Brine::seawater(options.salinity);
        // thinned with fresh water, its ions in the same proportions
        if (salinity < options.salinity) {
            if (!(salinity > 0)) {
                throw DesignError("a brine holds more than no salts");
            }
            b.dilute(b.salts() * 1000 / salinity - b.mass());
        }
        return b.portion(1 / b.mass());
    }
    Brine b = evaporate({baume_of_salinity(salinity)}, options).back().brine;
    return b.portion(1 / b.mass());
}

Between between(double from, double to, const Options& options) {
    if (!(to > from)) {
        throw DesignError("brine leaves stronger than it came in, not at " + text::fixed(to, 1) +
                          " Be after " + text::fixed(from, 1));
    }
    std::vector<Stage> s = evaporate({from, to}, options);
    return Between{s[2].laid, s[1].volume, s[2].volume, s[2].evaporated - s[1].evaporated};
}

}  // namespace bl::path
