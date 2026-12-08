// Expression tests — numeric sections (Rational exact arithmetic, Real).
#include "expression_framework.hpp"

#include <algebra/derivative/derivative.hpp>
#include <algebra/numeric/numeric.hpp>
#include <algebra/parser/parser.hpp>

#include <cassert>
#include <cmath>
#include <iostream>

namespace expr_tests {

auto run_numeric() -> void {
    std::cout << "\n== Rational ==\n";
    {
        using namespace algebra;
        // Basic arithmetic
        auto a = Rational{1, 3} + Rational{1, 6};
        TEST_ASSERT((a == Rational{1, 2}));
        auto b = Rational{1, 2} - Rational{1, 3};
        TEST_ASSERT((b == Rational{1, 6}));
        auto c = Rational{2, 3} * Rational{3, 4};
        TEST_ASSERT((c == Rational{1, 2}));
        auto d = Rational{1, 2} / Rational{1, 3};
        TEST_ASSERT((d == Rational{3, 2}));
        auto e = -Rational{3, 4};
        TEST_ASSERT((e == Rational{-3, 4}));
        // Comparison
        TEST_ASSERT((Rational{1, 3} < Rational{1, 2}));
        TEST_ASSERT((Rational{2, 4} == Rational{1, 2}));
        // Construction from int
        auto f = Rational{5};
        TEST_ASSERT((f == Rational{5, 1}));

        // Algebra with Rational
        auto e1 = parse("1+1");
        TEST_ASSERT(e1->evaluate() == Rational{2});
        auto e2 = parse("2+x+x+x*x");
        auto s2 = simplify(std::move(e2));
        TEST_ASSERT(s2->print() == "x^2 + 2x + 2");
        auto e3 = parse("(2*x)*(4*x)");
        auto s3 = simplify(std::move(e3));
        TEST_ASSERT(s3->print() == "8 * x^2");

        // Fractional coefficients
        auto e4 = parse("1/2*x+1/3*x");
        auto s4 = simplify(std::move(e4));
        // "5/6x" was the old spelling and it did not survive a round trip: it
        // reparses as 5 / 6 * x. The printer now emits the stable form (R21).
        TEST_ASSERT(s4->print() == "5 / 6 * x");

        // Rational has no stream operator (core-I/O rule); "n" or "n/d".
        const auto rt = [](const Rational& q) {
            return std::to_string(q.numerator()) +
                   (q.denominator() != 1 ? "/" + std::to_string(q.denominator()) : std::string{});
        };
        std::cout << "  1/3 + 1/6 = " << rt(a) << "\n";
        std::cout << "  1/2 - 1/3 = " << rt(b) << "\n";
        std::cout << "  2/3 * 3/4 = " << rt(c) << "\n";
        std::cout << "  1/2 / 1/3 = " << rt(d) << "\n";
        std::cout << "  1/2*x + 1/3*x → " << s4->print() << "\n";
        std::cout << "  all rational assertions passed\n";
    }

    std::cout << "\n== Real ==\n";
    {
        using namespace algebra;
        // Basic arithmetic
        Real a = 0.5 + 0.25;
        TEST_ASSERT(std::abs(a - 0.75) < 1e-15);
        Real b = 1.0 / 3.0;
        TEST_ASSERT(std::abs(b - 0.3333333333333333) < 1e-15);

        // Algebra with Real leaves
        auto e1 = parse("1.0+1");
        TEST_ASSERT(std::abs(e1->evaluate().to_real() - 2.0) < 1e-15);
        auto e2 = parse("2+x+x+x*x");
        auto s2 = simplify(std::move(e2));
        TEST_ASSERT(s2->print() == "x^2 + 2x + 2");
        auto e3 = parse("(2*x)*(4*x)");
        auto s3 = simplify(std::move(e3));
        TEST_ASSERT(s3->print() == "8 * x^2");

        // Derivative with Real
        auto e4 = parse("x^3+2*x^2");
        auto d4 = derivative(std::move(e4), "x");
        TEST_ASSERT(d4->print() == "3 * x^2 + 4x");

        std::cout << "  0.5 + 0.25 = " << a << "\n";
        std::cout << "  x^3+2x^2 → " << d4->print() << "\n";
        std::cout << "  all real assertions passed\n";
    }
}

}  // namespace expr_tests

namespace expr_tests {

// N() — the numeric version of a closed expression (expr.hpp): the closest
// NumValue, exact when exactly representable, Real only when the value is
// irrational. The contract under test: floating point enters ONLY through N,
// so the engine can never produce sqrt(2)/sqrt(2) = 1.000001 — the tree keeps
// its exact representation until N is invoked.
auto run_numeric_N() -> void {
    test::section("N() numeric conversion (NX)");
    using namespace algebra;

    auto near = [](double got, double want, double tol = 1e-12) {
        return std::abs(got - want) <= tol;
    };

    // NX-01: pi promotes to its Real approximation.
    {
        auto v = N(*parse("pi"));
        test::check("NX-01 N(pi) is Real ~ 3.14159...",
                    v.is_real() && near(v.to_real(), 3.141592653589793),
                    "pi -> Real");
    }

    // NX-02: irrational sqrt promotes to Real (evaluate() still refuses).
    {
        auto v = N(*parse("sqrt(5)"));
        test::check("NX-02 N(sqrt(5)) is Real ~ 2.23607",
                    v.is_real() && near(v.to_real(), 2.23606797749979),
                    "sqrt(5) -> Real");
        auto ev = parse("sqrt(5)")->evaluate();
        test::check("NX-02b evaluate(sqrt(5)) still refuses (exact-only)",
                    !ev.ok(), "evaluate unchanged");
    }

    // NX-03: mixed exact + irrational stays Real through the promotion.
    {
        auto v = N(*parse("1 + sqrt(2)"));
        test::check("NX-03 N(1+sqrt(2)) ~ 2.41421",
                    v.is_real() && near(v.to_real(), 2.414213562373095),
                    "1+sqrt(2) -> Real");
    }

    // NX-04: exactness is kept — N never degrades an exactly representable
    // value to floating point.
    {
        auto a = N(*parse("sqrt(4)"));
        auto b = N(*parse("1/3 + 1/6"));
        test::check("NX-04 N(sqrt(4)) == 2 exactly (Int)",
                    a.ok() && a == NumValue{std::int64_t{2}}, "perfect square stays Int");
        test::check("NX-04b N(1/3+1/6) == 1/2 exactly (Rational)",
                    b.ok() && b == NumValue{Rational{1, 2}}, "exact sum stays Rational");
    }

    // NX-05: the user's fear case. The ENGINE keeps sqrt(2)/sqrt(2) exact —
    // simplified it is exactly 1, and N of it is exactly 1. Feeding N the
    // UNSIMPLIFIED tree is the honest numeric answer (1.414.../1.414... is
    // not exactly 1 in double), which is exactly why N is opt-in.
    {
        auto s = simplify(parse("sqrt(2)/sqrt(2)"));
        auto v = N(*s);
        test::check("NX-05 N(simplify(sqrt(2)/sqrt(2))) == 1 exactly",
                    v.ok() && v == NumValue{std::int64_t{1}},
                    "simplified first -> exact 1, got " + to_string(v));
        auto raw = N(*parse("sqrt(2)/sqrt(2)"));
        test::check("NX-05b N of the raw tree is Real near 1 (honest, not exact)",
                    raw.is_real() && near(raw.to_real(), 1.0, 1e-9),
                    "unsimplified -> Real approximation only");
    }

    // NX-06: unbound variables refuse — N never fabricates a number.
    {
        auto v = N(*parse("x + 1"));
        test::check("NX-06 N(x+1) is poison (unbound)", !v.ok(), "no fabrication");
    }

    // NX-07: transcendentals of exact arguments promote in N mode
    // (evaluate() still requires Real arguments).
    {
        auto v = N(*parse("sin(1)"));
        test::check("NX-07 N(sin(1)) ~ 0.84147 (Real promotion)",
                    v.is_real() && near(v.to_real(), 0.8414709848078965),
                    "sin(1) -> Real");
        auto ev = parse("sin(1)")->evaluate();
        test::check("NX-07b evaluate(sin(1)) still refuses", !ev.ok(),
                    "evaluate unchanged");
    }

    // NX-08: domain errors still refuse through N.
    {
        auto v = N(*parse("log(0)"));
        test::check("NX-08 N(log(0)) is poison", !v.ok(), "domain error -> poison");
    }
}

} // namespace expr_tests
