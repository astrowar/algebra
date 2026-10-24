// Expression tests — trig rewrite (TrigExpand / TrigReduce), fixed table.
#include "expression_framework.hpp"

#include <iostream>
#include <string>

namespace expr_tests {

auto run_trig() -> void {
    using test::expect_trig;
    test::section("Trig rewrite (fixed relation table)");

    // ── TrigReduce — the acceptance table ──
    expect_trig("reduce", "2*tan(x)/(1+tan(x)^2)", "sin(2x)");  // TR-01
    expect_trig("reduce", "2*tan(3*x)/(1+tan(3*x)^2)", "sin(6x)");  // TR-02
    expect_trig("reduce", "sin(x)^2+cos(x)^2", "1");       // TR-03
    expect_trig("reduce", "2*sin(x)*cos(x)", "sin(2x)");   // TR-04
    expect_trig("reduce", "sin(x)*cos(x)", "sin(2x) / 2");  // TR-05
    // valid on the original domain (where cos(x) != 0); a one-sided rewrite
    expect_trig("reduce", "tan(x)*cos(x)", "sin(x)");        // TR-06
    expect_trig("reduce", "1/(1+tan(x)^2)", "cos(x)^2");    // TR-07
    // no benefit → tan(x) is kept as-is
    expect_trig("reduce", "tan(x)", "tan(x)");               // TR-08
    expect_trig("reduce", "2*tan(y)/(tan(y)^2+1)", "sin(2y)");  // TR-09
    expect_trig("reduce", "sin(x)^2-cos(x)^2", "-cos(2x)");   // TR-10

    // ── TrigExpand — inverse direction of the table ──
    expect_trig("expand", "sin(2*x)", "2 * sin(x) * cos(x)");
    expect_trig("expand", "cos(2*x)", "cos(x)^2 - sin(x)^2");
    expect_trig("expand", "tan(2*x)", "2 * tan(x) / (1 - tan(x)^2)");
    // no benefit → left alone
    expect_trig("expand", "tan(x)", "tan(x)");
    expect_trig("expand", "sin(x)", "sin(x)");

    // ── Round trip: expand then reduce recovers the reduced form ──
    {
        using namespace algebra;
        auto e = trig_expand(parse("sin(2*x)"));
        auto back = trig_reduce(std::move(e));
        test::check("reduce(expand(sin(2x))) → sin(2x)  (round trip)",
                    back->print() == "sin(2x)", back->print());
    }
}

}  // namespace expr_tests
