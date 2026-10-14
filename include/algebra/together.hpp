#pragma once
// ── Together: put expression over a common denominator ────────────────────────
// together(1/x + 1/y) → (x + y) / (x * y)
//
// Uses the internal try_to_rational_form machinery to combine all terms over
// a common denominator, then converts back to Expr form.

#include <algebra/expr.hpp>
#include <algebra/polynomial.hpp>
#include <algebra/polynomial_from.hpp>
#include <algebra/rational_extract.hpp>
#include <algebra/simplify.hpp>

#include <memory>

namespace algebra {

// Put a rational expression over a common denominator.
// Returns the input unchanged if it cannot be expressed as a rational function.
[[nodiscard]] inline auto together(std::unique_ptr<Expr> e) -> std::unique_ptr<Expr> {
    using NV = NumValue;
    detail::rational::RationalForm rf;
    if (!detail::rational::try_to_rational_form(*e, rf))
        return e;

    // If denominator is 1, the expression is already a polynomial.
    if (rf.den.size() == 1
        && rf.den.begin()->first.empty()
        && rf.den.begin()->second == Rational{1})
        return simplify(detail::polynomial::from_polynomial(rf.num));

    auto num = detail::polynomial::from_polynomial(rf.num);
    auto den = detail::polynomial::from_polynomial(rf.den);
    return simplify(Expr::div(std::move(num), std::move(den)));
}

}  // namespace algebra
