#pragma once

#include <string>
#include <vector>

namespace bl::tide {

/// One harmonic part of the tide.
struct Constituent {
    /// Its name, such as M2.
    std::string name;
    /// Its period, hours.
    double period;
    /// Its amplitude, metres.
    double amplitude;
    /// Its phase at the start, degrees.
    double phase = 0;
};

/// The sea's level as a mean and a sum of harmonic parts.
struct Tide {
    /// The mean sea level above the works' datum, metres.
    double mean = 0;
    std::vector<Constituent> parts;

    /// The sea's level so many hours from the start, metres above the datum.
    double at(double hours) const;
    /// The most the parts can add to the mean, metres.
    double reach() const;
};

/// A tide of the four main parts: the principal lunar and solar half day tides, M2 and S2, and
/// the lunar and solar day tides, K1 and O1, all starting in step. Throws DesignError for an
/// amplitude below nothing.
Tide of(double mean, double m2, double s2, double k1 = 0, double o1 = 0);

/// The same from a list of amplitudes in that order, M2 first, as far as they are known. Throws
/// DesignError for a list empty or longer than four.
Tide of(double mean, const std::vector<double>& amplitudes);

/// What a tide lets into an intake pond through a gate over its sill.
struct Intake {
    /// The hours a day the sea stands above both the sill and the pond: the mean, the least and
    /// the most day.
    double hours_mean, hours_least, hours_most;
    /// The seawater let in a day, m3: the mean, the least and the most day.
    double volume_mean, volume_least, volume_most;
    /// The highest and lowest the sea stood, metres above the datum.
    double highest, lowest;
    /// The whole days counted.
    int days;
};

/// Runs a tide for `days` days, a minute at a time, past a gate of an opening's area, m2, whose
/// sill stands at `sill` metres above the datum, into a pond held at `pond` metres. Seawater runs
/// in whenever the sea stands above both, under a drop from the sea to the higher of the two.
/// Throws DesignError for an opening or a run of no more than nothing, or less than a day.
Intake intake(const Tide& t, double sill, double pond, double gate_area, double days = 29.53,
              double discharge = 0.6);

/// A spell the gate stands open.
struct Window {
    /// When it opens and closes, hours from the start of the run.
    double opens;
    double closes;
    /// The seawater it lets in, m3.
    double volume;
};

/// The spells a gate stands open on day `day`, counting from 0, a minute at a time, each cut at
/// the day's ends. Throws DesignError for an opening of no more than nothing or a day below 0.
std::vector<Window> windows(const Tide& t, double sill, double pond, double gate_area, int day,
                            double discharge = 0.6);

/// The least opening, m2, that lets in `volume` m3 of seawater on the day the tide gives least.
/// Throws DesignError when the sea never stands above the sill and the pond.
double gate_for(const Tide& t, double sill, double pond, double volume, double days = 29.53,
                double discharge = 0.6);

}  // namespace bl::tide
