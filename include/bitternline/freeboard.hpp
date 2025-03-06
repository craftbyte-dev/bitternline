#pragma once

namespace bl::freeboard {

/// A dike and the wind against it.
struct Exposure {
    /// The wind's speed at 10 m, m/s.
    double wind;
    /// The open water it blows across, metres.
    double fetch;
    /// The brine's mean depth, metres.
    double depth;
    /// The dike's face, so many horizontal to one vertical.
    double slope = 3;
    /// How much of a smooth face's run-up a rough one lets through: 1 for smooth clay, 0.8 for
    /// grass, 0.6 for stone.
    double roughness = 0.8;
};

/// Waves raised in shallow water by the CERC equations.
struct Waves {
    /// The significant wave height, metres, and its period, seconds.
    double height;
    double period;
};

/// How far the wind piles brine up against the far dike, metres, by the Zuider Zee formula.
double setup(double wind, double fetch, double depth);

/// The waves a wind raises across a fetch of water so deep.
Waves waves(double wind, double fetch, double depth);

/// How high a wave runs up a dike's face, metres, by Hunt's rule on its surf similarity number.
double runup(const Waves& w, double slope, double roughness = 1);

/// What a dike must stand above still brine.
struct Freeboard {
    double setup;
    Waves waves;
    double runup;
    /// The two together with an allowance for settling and the unforeseen, metres.
    double total;
};

/// The freeboard a dike needs, with `allowance` metres on top. Throws DesignError for a wind, a
/// fetch, a depth or a slope that is not more than nothing, or a roughness out of range.
Freeboard needed(const Exposure& e, double allowance = 0.15);

}  // namespace bl::freeboard
