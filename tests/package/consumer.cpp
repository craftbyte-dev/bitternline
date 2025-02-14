// Works a saltworks through the installed headers and library alone, checking the answers, so a
// package that installs but cannot be used fails CI: a strength read and converted, seawater
// evaporated to salt, a pond train read from text and its capacity on a steady climate.
#include <cmath>
#include <cstdio>
#include <string>

#include "bitternline/brine.hpp"
#include "bitternline/capacity.hpp"
#include "bitternline/climate.hpp"
#include "bitternline/minerals.hpp"
#include "bitternline/path.hpp"
#include "bitternline/version.hpp"
#include "bitternline/works.hpp"

namespace {

int failures = 0;

void expect(bool ok, const char* what) {
    if (!ok) {
        std::printf("failed: %s\n", what);
        ++failures;
    }
}

}  // namespace

int main() {
    double s = bl::brine::parse_strength("25.7Be");
    expect(std::abs(bl::brine::baume(bl::brine::gravity20(s)) - 25.7) < 1e-9,
           "25.7 Be reads back as 25.7 Be");

    auto halite = bl::path::onset(bl::Mineral::halite);
    expect(halite && *halite > 25 && *halite < 26, "salt starts between 25 and 26 Be");

    bl::path::Between b = bl::path::between(25.7, 29);
    double kg = b.laid[static_cast<std::size_t>(bl::Mineral::halite)] * 58.443 / 1000;
    expect(kg > 14 && kg < 17, "a cubic metre of seawater gives 14 to 17 kg of salt");

    bl::climate::Climate c;
    c.latitude = 35;
    for (bl::climate::Month& m : c.months) {
        m = bl::climate::Month{24, 0.65, 3.5, 9, std::nan(""), 0.03, std::nan("")};
    }
    bl::works::Works w = bl::works::parse(
        "[pond A]\nstage = concentrator\narea = 100\ndepth = 0.5\nin = 3.5\nout = 25\nfeeds = K\n"
        "[pond K]\nstage = crystallizer\narea = 8\ndepth = 0.25\nin = 25\nout = 29\n");
    bl::capacity::Capacity cap = bl::capacity::of(w, c);
    expect(cap.salt > 0, "the works makes salt");
    expect(cap.narrow_from > 24.9, "its crystallizers hold it back");

    std::printf("bitternline %s: %s\n", bl::version, failures ? "FAILED" : "all checks pass");
    return failures ? 1 : 0;
}
