#include "bitternline/iodize.hpp"

#include <string>

#include "bitternline/error.hpp"
#include "bitternline/text.hpp"

namespace bl::iodize {

std::optional<Form> form_named(std::string_view name) {
    std::string w = text::lower(text::trim(name));
    if (w == "kio3" || w == "iodate") {
        return Form::iodate;
    }
    if (w == "ki" || w == "iodide") {
        return Form::iodide;
    }
    return std::nullopt;
}

double iodine_share(Form f) {
    constexpr double iodine = 126.904;
    return f == Form::iodate ? iodine / 214.001 : iodine / 166.003;
}

double usual_loss(Form f) {
    return f == Form::iodate ? 0.1 : 0.4;
}

Dose plan(double ppm, Form f, double strength, double tonnes_an_hour, double hours,
          std::optional<double> loss) {
    if (!(ppm > 0 && ppm <= 200)) {
        throw DesignError("salt is iodized to more than nothing and at most 200 ppm, not " +
                          text::fixed(ppm, 1));
    }
    if (!(strength > 0 && strength <= 0.3)) {
        throw DesignError("a dosing solution holds more than nothing and at most 30 per cent");
    }
    if (!(tonnes_an_hour > 0 && hours > 0 && hours <= 24)) {
        throw DesignError("a plant passes more than no salt for up to 24 hours a day");
    }
    double lost = loss.value_or(usual_loss(f));
    if (!(lost >= 0 && lost < 1)) {
        throw DesignError("a loss is a share from 0 up to 1");
    }
    Dose d{};
    // grams of iodine a tonne is the ppm; more goes on to make good what is lost
    double iodine_kg = ppm / 1000 / (1 - lost);
    d.compound = iodine_kg / iodine_share(f);
    // the solution's weight at about a kilogram a litre for so weak a solution
    d.solution = d.compound / strength;
    d.litres_an_hour = d.solution * tonnes_an_hour;
    d.compound_a_day = d.compound * tonnes_an_hour * hours;
    return d;
}

}  // namespace bl::iodize
