#pragma once

#include <optional>
#include <string_view>

namespace bl::iodize {

/// The salt iodine is added to salt as: potassium iodate, which keeps, or potassium iodide,
/// which loses more of its iodine in damp, warm or impure salt.
enum class Form { iodate, iodide };

/// The form named, KIO3 or KI or its name, if it is one.
std::optional<Form> form_named(std::string_view name);

/// The share of the compound's weight that is iodine.
double iodine_share(Form f);

/// The share of its iodine the compound is taken to lose between the plant and the table.
double usual_loss(Form f);

/// A dosing plan.
struct Dose {
    /// Kilograms of the compound for each tonne of salt, with the loss made good.
    double compound;
    /// Litres of the dosing solution sprayed on each tonne.
    double solution;
    /// Litres of solution an hour at the plant's throughput, and kilograms of compound a day.
    double litres_an_hour;
    double compound_a_day;
};

/// Plans dosing salt to so many parts per million of iodine at the table, the compound sprayed
/// as a solution of a strength, a share of its weight, on salt passing at so many tonnes an hour
/// for so many hours a day. Throws DesignError for a target, strength or throughput out of range.
Dose plan(double ppm, Form f, double strength, double tonnes_an_hour, double hours = 16,
          std::optional<double> loss = std::nullopt);

}  // namespace bl::iodize
