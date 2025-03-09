#pragma once

namespace bl::sluice {

/// The flow over a broad crested weir of a width, metres, with brine so far over its crest
/// upstream, metres, m3/s. With brine over the crest downstream as well, the flow is cut by
/// Villemonte's factor for a drowned weir. Throws DesignError for a width or head that is not more
/// than nothing, or a tail at or above the head.
double weir(double width, double head, double tail = 0, double discharge = 0.9);

/// The flow through a gate's opening of an area, m2, with the brine on one side so much higher
/// than on the other, metres, m3/s.
double gate(double area, double drop, double discharge = 0.6);

/// How long, seconds, two ponds of these areas joined by a gate take to come level from a drop
/// between them, as the drop and so the flow falls away.
double level_out(double gate_area, double drop, double from_area, double to_area,
                 double discharge = 0.6);

/// How long, seconds, a pond of an area joined to a much larger one takes to fall or rise by
/// part of the drop between them.
double partly(double gate_area, double drop, double left, double from_area, double to_area,
              double discharge = 0.6);

}  // namespace bl::sluice
