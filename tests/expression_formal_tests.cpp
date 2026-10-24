// Expression tests — formal conversions (TODO_FUNCOES_CAS §1): PowerExpand,
// TrigToExp, ExpToTrig, ExpandAll. Pure rewrites, checked by exact print.
#include "expression_framework.hpp"

#include <algebra/formal/formal.hpp>

#include <iostream>
#include <string>

namespace expr_tests {

auto run_formal() -> void {
    using namespace algebra;
    std::cout << "\n== Formal conversions (PowerExpand / TrigToExp / ExpToTrig / ExpandAll) ==\n";

    auto expect = [](const char* tag, UExpr (*f)(UExpr),
                     const char* in, const char* out) {
        auto r = f(parse(in));
        auto got = r ? r->print() : std::string{};
        test::check((std::string(tag) + " " + in).c_str(), got == out,
                   got + " (want " + out + ")");
    };

    // ── PowerExpand (relaxed power/log rewrites) ──
    expect("PE", PowerExpand, "log(x^2)", "2 * log(x)");
    expect("PE", PowerExpand, "(x*y)^3", "x^3 * y^3");
    expect("PE", PowerExpand, "(x^2)^3", "x^(2 * 3)");
    expect("PE", PowerExpand, "log(x^3)", "3 * log(x)");

    // ── TrigToExp (Euler form) ──
    expect("T2E", TrigToExp, "sin(x)", "(exp(i * x) - exp(-(i * x))) / (2i)");
    expect("T2E", TrigToExp, "cos(x)", "(exp(i * x) + exp(-(i * x))) / 2");

    // ── ExpToTrig (the inverse; round-trip is the property) ──
    {
        auto r = ExpToTrig(TrigToExp(parse("sin(x)")));
        test::check("E2T round-trip sin(x)", r && r->print() == "sin(x)",
                    r ? r->print() : "");
    }
    {
        auto r = ExpToTrig(TrigToExp(parse("cos(x)")));
        test::check("E2T round-trip cos(x)", r && r->print() == "cos(x)",
                    r ? r->print() : "");
    }

    // ── ExpandAll (expand to a fixpoint) ──
    expect("EA", ExpandAll, "(x+y)^2", "x^2 + 2 * (x * y) + y^2");
    expect("EA", ExpandAll, "(x+1)*(x+2)", "x^2 + 3x + 2");

    // Idempotence: a second ExpandAll pass leaves the result alone.
    {
        auto once = ExpandAll(parse("(x+1)*(x+2)"));
        auto twice = ExpandAll(once->clone());
        test::check("EA idempotent on (x+1)*(x+2)",
                   once->print() == twice->print(),
                   once->print() + " != " + twice->print());
    }
}

}  // namespace expr_tests
