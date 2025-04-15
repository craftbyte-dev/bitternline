#include "bitternline/sensitivity.hpp"

#include <algorithm>
#include <functional>

#include "bitternline/capacity.hpp"

namespace bl::sensitivity {
namespace {

using Change = std::function<void(works::Works&, climate::Climate&)>;

void months(climate::Climate& c, const std::function<void(climate::Month&)>& f) {
    for (climate::Month& m : c.months) {
        f(m);
    }
}

}  // namespace

std::vector<Case> cases(const works::Works& w, const climate::Climate& c) {
    std::vector<std::pair<std::string, Change>> changes{
        {"as it stands", [](works::Works&, climate::Climate&) {}},
        {"rain halved",
         [](works::Works&, climate::Climate& k) { months(k, [](auto& m) { m.rain *= 0.5; }); }},
        {"rain half again",
         [](works::Works&, climate::Climate& k) { months(k, [](auto& m) { m.rain *= 1.5; }); }},
        {"wind a fifth more",
         [](works::Works&, climate::Climate& k) { months(k, [](auto& m) { m.wind *= 1.2; }); }},
        {"wind a fifth less",
         [](works::Works&, climate::Climate& k) { months(k, [](auto& m) { m.wind *= 0.8; }); }},
        {"sun a tenth more",
         [](works::Works&, climate::Climate& k) {
             months(k, [](auto& m) {
                 m.sunshine *= 1.1;
                 m.radiation *= 1.1;
             });
         }},
        {"sun a tenth less",
         [](works::Works&, climate::Climate& k) {
             months(k, [](auto& m) {
                 m.sunshine *= 0.9;
                 m.radiation *= 0.9;
             });
         }},
        {"two degrees warmer",
         [](works::Works&, climate::Climate& k) {
             months(k, [](auto& m) { m.temperature += 2; });
         }},
        {"two degrees cooler",
         [](works::Works&, climate::Climate& k) {
             months(k, [](auto& m) { m.temperature -= 2; });
         }},
        {"five points damper",
         [](works::Works&, climate::Climate& k) {
             months(k, [](auto& m) { m.humidity = std::min(0.99, m.humidity + 0.05); });
         }},
        {"five points drier",
         [](works::Works&, climate::Climate& k) {
             months(k, [](auto& m) { m.humidity = std::max(0.0, m.humidity - 0.05); });
         }},
        {"no seepage",
         [](works::Works& x, climate::Climate&) {
             for (auto& p : x.ponds) {
                 p.seepage = 0;
             }
         }},
        {"twice the seepage",
         [](works::Works& x, climate::Climate&) {
             for (auto& p : x.ponds) {
                 p.seepage *= 2;
             }
         }},
        {"an intake a tenth weaker", [](works::Works& x, climate::Climate&) { x.intake *= 0.9; }},
    };
    std::vector<Case> out;
    double base = 0;
    for (const auto& [name, change] : changes) {
        works::Works x = w;
        climate::Climate k = c;
        change(x, k);
        double salt = capacity::of(x, k).salt;
        if (out.empty()) {
            base = salt;
        }
        out.push_back({name, salt, base > 0 ? salt / base - 1 : 0});
    }
    return out;
}

}  // namespace bl::sensitivity
