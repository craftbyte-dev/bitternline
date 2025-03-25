#include "bitternline/iodize.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include "bitternline/error.hpp"

using Catch::Matchers::ContainsSubstring;
using Catch::Matchers::WithinAbs;
using Catch::Matchers::WithinRel;
namespace io = bl::iodize;

TEST_CASE("iodine in its two salts") {
    CHECK_THAT(io::iodine_share(io::Form::iodate), WithinAbs(0.593, 0.001));
    CHECK_THAT(io::iodine_share(io::Form::iodide), WithinAbs(0.764, 0.001));
    CHECK(io::form_named("KIO3") == io::Form::iodate);
    CHECK(io::form_named("iodide") == io::Form::iodide);
    CHECK_FALSE(io::form_named("iodine").has_value());
    CHECK(io::usual_loss(io::Form::iodide) > io::usual_loss(io::Form::iodate));
}

TEST_CASE("dosing salt with potassium iodate to 30 ppm") {
    io::Dose d = io::plan(30, io::Form::iodate, 0.05, 10, 16);
    // 30 g of iodine a tonne, a tenth more lost, is 33.3 g, or 56.2 g of iodate
    CHECK_THAT(d.compound, WithinRel(0.030 / 0.9 / (126.904 / 214.001), 1e-12));
    CHECK_THAT(d.compound * 1000, WithinAbs(56.2, 0.1));
    CHECK_THAT(d.solution, WithinRel(d.compound / 0.05, 1e-12));
    CHECK_THAT(d.litres_an_hour, WithinRel(d.solution * 10, 1e-12));
    CHECK_THAT(d.compound_a_day, WithinRel(d.compound * 160, 1e-12));
    // with no loss allowed, less goes on
    CHECK(io::plan(30, io::Form::iodate, 0.05, 10, 16, 0).compound < d.compound);
}

TEST_CASE("what cannot be dosed") {
    CHECK_THROWS_WITH(io::plan(0, io::Form::iodate, 0.05, 10), ContainsSubstring("200 ppm"));
    CHECK_THROWS_WITH(io::plan(30, io::Form::iodate, 0.5, 10), ContainsSubstring("30 per cent"));
    CHECK_THROWS_AS(io::plan(30, io::Form::iodate, 0.05, 0), bl::DesignError);
    CHECK_THROWS_AS(io::plan(30, io::Form::iodate, 0.05, 10, 30), bl::DesignError);
    CHECK_THROWS_AS(io::plan(30, io::Form::iodate, 0.05, 10, 16, 1), bl::DesignError);
}
