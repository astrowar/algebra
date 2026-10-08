// Expression tests — numeric sections (Rational exact arithmetic, Real).
#include "expression_framework.hpp"

#include <algebra/derivative.hpp>
#include <algebra/numeric.hpp>
#include <algebra/parser.hpp>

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
        assert((a == Rational{1, 2}));
        auto b = Rational{1, 2} - Rational{1, 3};
        assert((b == Rational{1, 6}));
        auto c = Rational{2, 3} * Rational{3, 4};
        assert((c == Rational{1, 2}));
        auto d = Rational{1, 2} / Rational{1, 3};
        assert((d == Rational{3, 2}));
        auto e = -Rational{3, 4};
        assert((e == Rational{-3, 4}));
        // Comparison
        assert((Rational{1, 3} < Rational{1, 2}));
        assert((Rational{2, 4} == Rational{1, 2}));
        // Construction from int
        auto f = Rational{5};
        assert((f == Rational{5, 1}));

        // Algebra with Rational
        auto e1 = parse<Rational>("1+1");
        assert(e1->evaluate() == Rational{2});
        auto e2 = parse<Rational>("2+x+x+x*x");
        auto s2 = simplify(std::move(e2));
        assert(s2->print() == "x^2 + 2x + 2");
        auto e3 = parse<Rational>("(2*x)*(4*x)");
        auto s3 = simplify(std::move(e3));
        assert(s3->print() == "8 * x^2");

        // Fractional coefficients
        auto e4 = parse<Rational>("1/2*x+1/3*x");
        auto s4 = simplify(std::move(e4));
        assert(s4->print() == "5/6x");

        std::cout << "  1/3 + 1/6 = " << a << "\n";
        std::cout << "  1/2 - 1/3 = " << b << "\n";
        std::cout << "  2/3 * 3/4 = " << c << "\n";
        std::cout << "  1/2 / 1/3 = " << d << "\n";
        std::cout << "  1/2*x + 1/3*x → " << s4->print() << "\n";
        std::cout << "  all rational assertions passed\n";
    }

    std::cout << "\n== Real ==\n";
    {
        using namespace algebra;
        // Basic arithmetic
        Real a = 0.5 + 0.25;
        assert(std::abs(a - 0.75) < 1e-15);
        Real b = 1.0 / 3.0;
        assert(std::abs(b - 0.3333333333333333) < 1e-15);

        // Algebra with Real
        auto e1 = parse<Real>("1+1");
        assert(std::abs(e1->evaluate() - 2.0) < 1e-15);
        auto e2 = parse<Real>("2+x+x+x*x");
        auto s2 = simplify(std::move(e2));
        assert(s2->print() == "x^2 + 2x + 2");
        auto e3 = parse<Real>("(2*x)*(4*x)");
        auto s3 = simplify(std::move(e3));
        assert(s3->print() == "8 * x^2");

        // Derivative with Real
        auto e4 = parse<Real>("x^3+2*x^2");
        auto d4 = derivative(std::move(e4), "x");
        assert(d4->print() == "3 * x^2 + 4x");

        std::cout << "  0.5 + 0.25 = " << a << "\n";
        std::cout << "  x^3+2x^2 → " << d4->print() << "\n";
        std::cout << "  all real assertions passed\n";
    }
}

}  // namespace expr_tests
