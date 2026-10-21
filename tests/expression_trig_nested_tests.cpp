// Expression tests — trig pairs nested in intermediate (parenthesized) terms.
// The tan(u)·cos(u) → sin(u) pair match is commutativity-aware: interleaved
// coefficient factors (2·tan(u)·cos(u), a·tan(u)·b·cos(u), cos(u)·(x+1)·tan(u),
// −(tan(u)·a)·cos(u)/b) must still simplify, at any nesting depth.
// The sin(u)·cos(u) double-angle rules stay root-only: a nested sin(u)·cos(u)
// factor may be part of a like-term structure the parent Add can still merge,
// and folding it first would destroy the merge (TN-08 pins the guard).
#include "expression_framework.hpp"

namespace expr_tests {

auto run_trig_nested() -> void {

    std::cout << "\n== Trig pairs in intermediate terms ==\n";
    // TN-01 (control): the exact two-factor root form.
    test::expect_simplify("tan(x)*cos(x)", "sin(x)");
    // TN-02: numeric coefficient in front.
    test::expect_simplify("2*tan(x)*cos(x)", "2 * sin(x)");
    // TN-03: two coefficients interleaved between the pair.
    test::expect_simplify("tan(x)*a*b*cos(x)", "sin(x) * a * b");
    // TN-04 (motivating case): nested pair with coefficient a, over b.
    test::expect_simplify("-(tan(x) * a) * (cos(x))/b", "-(sin(x) * a) / b");
    // TN-05: pair flanking a composite factor.
    test::expect_simplify("cos(x)*(x+1)*tan(x)", "(x + 1) * sin(x)");
    // TN-06: nested pair plus a like term — the parent Add can merge.
    test::expect_simplify("tan(x)*cos(x) + sin(x)", "2 * sin(x)");
    // TN-07: trailing variable factor.
    test::expect_simplify("tan(x)*cos(x)*y", "sin(x) * y");
    // TN-08 (guard): nested sin·cos must NOT fold — the like-term merge
    // must survive: (2·sin·cos)·sin + sin·sin·cos → 3·sin·sin·cos.
    test::expect_simplify("(2*sin(x)*cos(x))*sin(x) + sin(x)*sin(x)*cos(x)",
                          "3 * (sin(x) * cos(x) * sin(x))");
    // TN-09: different arguments — both pairs fire, no merge.
    test::expect_simplify("tan(x)*cos(x) + tan(y)*cos(y)", "sin(x) + sin(y)");
    // TN-10: nested 1/(1+tan²) with a coefficient factor.
    test::expect_simplify("c*(1/(1+tan(x)^2))", "c * cos(x)^2");
}

}  // namespace expr_tests
