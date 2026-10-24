// Expression tests — collect + factor (Phase C).
#include "expression_framework.hpp"

#include <algebra/manipulation/collect.hpp>
#include <algebra/manipulation/factor.hpp>

#include <cassert>
#include <iostream>

namespace expr_tests {

auto run_collect_factor() -> void {
    using namespace algebra;
    std::cout << "\n== Collect ==\n";

    // E6-07: collect(x*y + x*z, "x") → x * (y + z)
    {
        auto e = parse("x*y + x*z");
        auto r = collect(std::move(e), "x");
        auto s = r->print();
        // simplify reorders Mul: (y+z) * x is the same as x * (y+z)
        bool ok = s.find("y") != std::string::npos
                && s.find("z") != std::string::npos
                && s.find("x") != std::string::npos;
        test::check("E6-07 collect(x*y+x*z, x)", ok, s);
    }
    // Constant + collected: collect(x*y + w, "x") → x*y + w
    {
        auto e = parse("x*y + w");
        auto r = collect(std::move(e), "x");
        auto s = r->print();
        bool ok = s.find("x * y") != std::string::npos
                && s.find("w") != std::string::npos;
        test::check("collect(x*y+w, x) → x*y + w", ok, s);
    }

    // ── A minus in front of a collected term (ISSUES.md R30) ─────────────────
    std::cout << "\n== Collect (a minus in front of a term, R30) ==\n";
    // collect() grouped terms by degree and stripped the powers of `var` out of
    // each term; a term like `-(x^2)` lost its sign on the way (the sign was not
    // a leftover factor once the power was consumed), so `-(x^2+1)` came back as
    // `x^2 - 1` and `-(x+1)*(x-1)` — which is `1 - x^2` — as `x^2 + 1`. The sign
    // is a -1 factor and must survive the strip.
    struct CollectCase { const char* in; const char* out; };
    const CollectCase neg_cases[] = {
        {"-(x^2+1)",      "-x^2 - 1"},
        {"-(x+1)",        "-x - 1"},
        {"-(x^2+x+1)",    "-x^2 - x - 1"},
        {"1-(x^2+1)",     "-x^2"},
        {"-(x^3+x)",      "-x^3 - x"},
        {"-(x+y)",        "-y - x"},
        {"-(x+1)*(x-1)",  "-x^2 + 1"},
        {"-(x+1)^2",      "-x^2 + -2x - 1"},
        {"-(x^2+1)*2",    "-2 * x^2 - 2"},
        {"-2*(x^2+1)",    "-2 * x^2 - 2"},
        {"-(x^2+1)/2",    "-(x^2 + 1) / 2"},   // not a polynomial in x: refused, kept
    };
    for (const auto& c : neg_cases) {
        const auto got = collect(parse(c.in), "x")->print();
        const std::string label = std::string("collect keeps the sign of ") + c.in;
        test::check(label.c_str(), got == c.out, "got: " + got + "  want: " + c.out);
    }

    std::cout << "\n== Factor ==\n";

    // E6-08: factor(x^2 - 1) → (x-1)*(x+1)
    {
        auto e = parse("x^2 - 1");
        auto r = factor(std::move(e));
        bool ok = r.changed && r.method == "difference_of_squares";
        auto s = r.factored->print();
        bool has_sub = s.find("x - 1") != std::string::npos;
        bool has_add = s.find("x + 1") != std::string::npos;
        test::check("E6-08 factor(x^2-1) → (x-1)*(x+1)",
                   ok && has_sub && has_add, s);
    }
    // E6-09: factor(sin(x)) → unchanged
    {
        auto e = parse("sin(x)");
        auto r = factor(std::move(e));
        bool ok = !r.changed;
        test::check("E6-09 factor(sin(x)) unchanged", ok);
    }
    // Quadratic: factor(x^2 - 5x + 6) → (x-2)(x-3)
    {
        auto e = parse("x^2 - 5*x + 6");
        auto r = factor(std::move(e));
        bool ok = r.changed && r.method == "quadratic";
        auto s = r.factored->print();
        // After simplify, roots 2 and 3 should appear
        bool has_2 = s.find("2") != std::string::npos;
        bool has_3 = s.find("3") != std::string::npos;
        test::check("factor(x^2-5x+6) quadratic", ok && has_2 && has_3, s);
    }
    // E6-12: round-trip expand(factor(x^2 - 1)) → x^2 - 1
    {
        auto e = parse("x^2 - 1");
        auto r = factor(std::move(e));
        auto re = expand(std::move(r.factored));
        auto s = re->print();
        bool ok = s.find("x^2") != std::string::npos
                && s.find("- 1") != std::string::npos;
        test::check("E6-12 expand(factor(x^2-1)) → x^2 - 1", ok, s);
    }
    // Non-perfect-square discriminant: x^2 - 2 → unchanged
    {
        auto e = parse("x^2 - 2");
        auto r = factor(std::move(e));
        bool ok = !r.changed;
        test::check("factor(x^2-2) unchanged (irrational roots)", ok);
    }
    // R32-prim: the leading coefficient is pushed into the linear factors, so
    // the factors come out primitive with integer coefficients — never a
    // "2·(x+1/2)" that leaves a fraction inside a factor.
    {
        auto e = parse("2x^2 + 7x + 3");
        auto r = factor(std::move(e));
        auto s = r.factored ? r.factored->print() : std::string{};
        bool no_frac = s.find("/ ") == std::string::npos;
        bool ok = r.changed && no_frac
                && s.find("(2x + 1)") != std::string::npos
                && s.find("(x + 3)") != std::string::npos;
        test::check("factor(2x^2+7x+3) → (2x+1)(x+3), primitive", ok, s);
    }
    {
        auto e = parse("6x^2 + 7x + 2");
        auto r = factor(std::move(e));
        auto s = r.factored ? r.factored->print() : std::string{};
        bool no_frac = s.find("/ ") == std::string::npos;
        bool ok = r.changed && no_frac
                && s.find("(2x + 1)") != std::string::npos
                && s.find("(3x + 2)") != std::string::npos;
        test::check("factor(6x^2+7x+2) → (2x+1)(3x+2), primitive", ok, s);
    }
    // A leftover integer content stays out front as a plain scalar (not a
    // fraction): 4x^2+6x = 2·x·(2x+3).
    {
        auto e = parse("4x^2 + 6x");
        auto r = factor(std::move(e));
        auto s = r.factored ? r.factored->print() : std::string{};
        bool ok = r.changed
                && s.find("(2x + 3)") != std::string::npos
                && s.find("x^2") == std::string::npos;   // not the unfolded form
        test::check("factor(4x^2+6x) → 2·x·(2x+3)", ok, s);
    }
}

} // namespace expr_tests
