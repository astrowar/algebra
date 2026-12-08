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
