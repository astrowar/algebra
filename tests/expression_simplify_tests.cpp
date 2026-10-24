// Expression tests — simplify sections (identities, folding, combining)
// and the sqrt constant-folding fold.
#include "expression_framework.hpp"

#include <iostream>

namespace expr_tests {

auto run_simplify() -> void {
    std::cout << "\n== Zero / One identities ==\n";
    test::expect_simplify("x+0", "x");
    test::expect_simplify("0+x", "x");
    test::expect_simplify("x-0", "x");
    test::expect_simplify("0-x", "-x");
    test::expect_simplify("0*x", "0");
    test::expect_simplify("x*0", "0");
    test::expect_simplify("1*x", "x");
    test::expect_simplify("x*1", "x");
    test::expect_simplify("-1*x", "-x");
    test::expect_simplify("x*-1", "-x");
    test::expect_simplify("x^0", "1");
    test::expect_simplify("x^1", "x");
    test::expect_simplify("1^5", "1");
    test::expect_simplify("0^3", "0");

    std::cout << "\n== Constant folding ==\n";
    test::expect_simplify("2+3", "5");
    test::expect_simplify("2-3", "-1");
    test::expect_simplify("2*3", "6");
    test::expect_simplify("-(-1)", "1");
    test::expect_simplify("-(-(-1))", "-1");
    test::expect_simplify("2--1", "3");

    std::cout << "\n== Like terms + polynomial order ==\n";
    test::expect_simplify("2+x+x+x*x", "x^2 + 2x + 2");
    test::expect_simplify("3*x+2*x+x*x", "x^2 + 5x");
    test::expect_simplify("0*x+x", "x");
    test::expect_simplify("1*x+0", "x");

    std::cout << "\n== Mul combining ==\n";
    test::expect_simplify("(2*x)*(4*x)", "8 * x^2");
    test::expect_simplify("3*x*x", "3 * x^2");
    test::expect_simplify("2*x*x", "2 * x^2");
    test::expect_simplify("5*(2*x)", "10x");

    std::cout << "\n== Neg factors inside a product (R27) ==\n";
    // A Neg inside a product is a -1 factor. term_coeff already counted it as
    // one while shape_of left it inside the term, so combine_add_terms re-applied
    // a sign it had already taken: `x^2 * -(2x) + x * -(2x)` evaluated to +144 at
    // x = 3 where the input is -72 (ISSUES.md 2026-10-23 R27). These expectations
    // are pinned values, not shapes: every one keeps the value of its input.
    test::expect_simplify("x^2 * -(2x)", "-2 * x^3");
    test::expect_simplify("-(2x) * x^2", "-2 * x^3");
    test::expect_simplify("x^2 * -(2x) * -(3x)", "6 * x^4");
    test::expect_simplify("-x * -x", "x^2");
    test::expect_simplify("x^2 * -(2x) + x * -(2x)", "-2 * x^3 + -2 * x^2");
    test::expect_simplify("x^3 * -(2x) + x^3 * -(2x)", "-4 * x^4");
    test::expect_simplify("x*-(2y) + y*-(2x)", "-4 * (x * y)");
    test::expect_simplify("-(x) * -(y) + x*y", "2 * (x * y)");
    // The nested factor may be a quotient or a sum — the sign must leave it too.
    test::expect_simplify("x*-(x+1) + 2*x*-(x+1)", "-3 * (x * (x + 1))");
    test::expect_simplify("x*-(a/b) + 2*x*-(a/b)", "-3 * (x * (a / b))");

    std::cout << "\n== A minus over a nested sum (R29) ==\n";
    // The minus used to be distributed over the two children of the top Add/Sub
    // only, so a sum nested deeper survived as one opaque term — and a term that
    // carries a leading Neg of its own is read twice, once by the coefficient
    // reader and once by the shape reader. `a - (b - (c - d))` came out as
    // `a - b - c - d`, a different number at every point (ISSUES.md 2026-10-23
    // R29). The same corpus is value-checked structurally in the VP-2 gate; the
    // single-variable text oracle in that file never evaluated a form in four
    // variables, which is how this stayed hidden.
    test::expect_simplify("a - (b - (c - d))", "a - b + c - d");
    test::expect_simplify("a - ((b - c) - d)", "a - b + c + d");
    test::expect_simplify("a - (b - c - d)", "a - b + c + d");
    test::expect_simplify("-(a - (b - c))", "-(a - b + c)");
    test::expect_simplify("-(x + (y + z))", "-(x + y + z)");
    test::expect_simplify("1 - (x + (y + z))", "-x - y - z + 1");
    test::expect_simplify("x - (y - (z - w))", "x - y + z - w");
    test::expect_simplify("2 - (1 - (1 - (1 - x)))", "x + 1");
    test::expect_simplify("x + -(b + c)", "x - b - c");
    test::expect_simplify("x + -(b - c)", "x - b + c");
    test::expect_simplify("3 - (x - 1) - (x - 1)", "-2x + 5");

    std::cout << "\n== Nested powers and multivariate monomials ==\n";
    // Power of power
    test::expect_simplify("(x^2)^3", "x^6");
    test::expect_simplify("((x^2)^3)^2", "x^12");
    test::expect_simplify("(x^3)^3", "x^9");
    test::expect_simplify("(x^4)^0", "1");
    test::expect_simplify("(x^0)^5", "1");
    test::expect_simplify("(x^5)^1", "x^5");
    test::expect_simplify("(x^1)^4", "x^4");
    test::expect_simplify("(y^3)^2", "y^6");
    test::expect_simplify("((-x)^2)^3", "x^6");
    test::expect_simplify("((-x)^3)^2", "x^6");

    // Multivariate monomial grouping and reordering
    test::expect_simplify("x*y*x", "x^2 * y");
    test::expect_simplify("y*x*y", "x * y^2");
    test::expect_simplify("x^2*y*x", "x^3 * y");
    test::expect_simplify("x*y*x^2", "x^3 * y");
    test::expect_simplify("x^3*y^2*x^2", "x^5 * y^2");
    test::expect_simplify("x*y*z*x*y*z", "x^2 * y^2 * z^2");
    test::expect_simplify("a*b*c*a*b*c", "a^2 * b^2 * c^2");
    test::expect_simplify("x^2*y*z*x^3*y^4", "x^5 * y^5 * z");
    test::expect_simplify("z*y*x*z*y*x", "x^2 * y^2 * z^2");
    test::expect_simplify("2*x*3*y*4*x", "24 * x^2 * y");
    test::expect_simplify("5*a*2*b*a^2", "10 * a^3 * b");
    test::expect_simplify("3*x^2*2*y^3*4*x^3", "24 * x^5 * y^3");

    // Interaction between nested powers and monomial products
    test::expect_simplify("(x^2)^3 * x^4", "x^10");
    test::expect_simplify("(x^3)^2 * y * x", "x^7 * y");
    test::expect_simplify("(x^2)^2 * (y^3)^2 * x", "x^5 * y^6");
    test::expect_simplify("2 * (x^2)^3 * 3 * x^2", "6 * x^8");

    std::cout << "\n== Fractions (common denominator, a/a) ==\n";
    test::expect_simplify("3/(x+3)", "3 / (x + 3)");
    test::expect_simplify("x/(x+3)", "x / (x + 3)");
    test::expect_simplify("(x+3)/(x+3)", "1");
    test::expect_simplify("3/(x+3) + x/(x+3)", "1");
    test::expect_simplify("1/(x+3) + 2/(x+3)", "3 / (x + 3)");

    std::cout << "\n== Simplify with assumptions (context rules) ==\n";
    // Without assumptions: domain-dependent rules must NOT fire.
    test::expect_simplify("sqrt(x / y)", "sqrt(x / y)");
    test::expect_simplify("sqrt(1 / x)", "sqrt(1 / x)");
    // Soundness: a partial assumption set must not unlock the rule.
    test::expect_simplify_assumed("sqrt(x/y)", "y > 0", "sqrt(x / y)");
    // WL: Simplify[1/Sqrt[x] - Sqrt[1/x], x > 0]  ->  0
    test::expect_simplify_assumed("1/sqrt(x) - sqrt(1/x)", "x > 0", "0");
    // WL: Simplify[Sqrt[x/y], x >= 0 && y > 0]  ->  Sqrt[x]/Sqrt[y]
    test::expect_simplify_assumed("sqrt(x/y)", "x >= 0 && y > 0",
                                  "sqrt(x) / sqrt(y)");
    // sqrt(1/u) form: x^2 > 0 is proved from x != 0 (squared sign), and the
    // context-free pass then folds sqrt(x^2) → abs(x).
    test::expect_simplify_assumed("sqrt(1 / x^2)", "x != 0", "1 / abs(x)");
    // WL: Simplify[Log[x/y], x > 0 && y > 0]  ->  Log[x] - Log[y]
    test::expect_simplify_assumed("log(x/y)", "x > 0 && y > 0",
                                  "log(x) - log(y)");
    // Contradictory assumptions are rejected (PL-04).
    bool threw = false;
    try {
        auto r = algebra::simplify(algebra::parse("x"), "x > 0 && x < 0");
        (void) r;
    } catch (const std::runtime_error&) {
        threw = true;
    }
    test::check_structure("contradictory assumptions", threw,
                          "x > 0 && x < 0 throws");
}

auto run_reciprocal_cancellation() -> void {
    using namespace algebra;
    std::cout << "\n== Reciprocal cancellation: u * (v / u) -> v ==\n";
    // A factor cancels against the reciprocal that has it exactly as denominator.
    test::expect_simplify("x*(1/x)", "1");
    test::expect_simplify("(1/x)*x", "1");
    test::expect_simplify("1/x*x", "1");
    test::expect_simplify("x*(y/x)", "y");
    test::expect_simplify("(y/x)*x", "y");
    // Must NOT cancel when no factor is structurally the denominator.
    {
        auto r = simplify(parse("x*(1/(x+1))"));
        test::check("RC-01 x*(1/(x+1)) stays", !structurally_equal(*r, *parse("1")), r->print());
    }
    {
        auto r = simplify(parse("(x+1)*(1/x)"));
        test::check("RC-02 (x+1)*(1/x) stays", !structurally_equal(*r, *parse("x+1")), r->print());
    }
}

auto run_sqrt_fold() -> void {
    std::cout << "\n== Sqrt (constant folding) ==\n";
    test::expect_simplify("sqrt(64)", "8");
    test::expect_simplify("sqrt(1)", "1");
    test::expect_simplify("sqrt(0)", "0");
    test::expect_simplify("sqrt(2)+sqrt(4)", "2 + sqrt(2)");
    test::expect_simplify("sqrt(9)*2", "6");
    // WL: {Sqrt[4^2], Sqrt[(-4)^2]} -> {4, 4}
    test::expect_simplify("sqrt(4^2)", "4");
    test::expect_simplify("sqrt((-4)^2)", "4");
}

auto run_domain_guards() -> void {
    std::cout << "\n== Simplify (domain guards) ==\n";
    using namespace algebra;

    // E3-01 variant: (1/x)/(1/x) stays (has_division blocks a/a→1)
    {
        auto e = parse("(1/x)/(1/x)");
        auto r = simplify(std::move(e));
        bool ok = (r->op == Expr::Op::Div);
        test::check("E3-01 (1/x)/(1/x) stays (has_division guard)", ok, r->print());
    }
    // x/x → 1 is allowed (x is division-free; domain x≠0 tracked by Part II)
    {
        auto e = parse("x/x");
        auto r = simplify(std::move(e));
        bool ok = (r->op == Expr::Op::Number && r->num == NumValue{std::int64_t{1}});
        test::check("x/x → 1 (division-free a)", ok, r->print());
    }
    // E3-05: 0*(1/x) stays (division in e blocks 0*e→0)
    {
        auto e = parse("0*(1/x)");
        auto r = simplify(std::move(e));
        bool ok = !(r->op == Expr::Op::Number && r->num == NumValue{std::int64_t{0}});
        test::check("E3-05 0*(1/x) stays", ok, r->print());
    }
    // E4-12: x - x → 0 (no division, safe)
    {
        auto e = parse("x - x");
        auto r = simplify(std::move(e));
        bool ok = (r->op == Expr::Op::Number && r->num == NumValue{std::int64_t{0}});
        test::check("E4-12 x-x → 0", ok, r->print());
    }
    // x*y - x*y → 0 (no division, safe)
    {
        auto e = parse("x*y - x*y");
        auto r = simplify(std::move(e));
        bool ok = (r->op == Expr::Op::Number && r->num == NumValue{std::int64_t{0}});
        test::check("x*y - x*y → 0", ok, r->print());
    }
}

}  // namespace expr_tests
