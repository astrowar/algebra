// ── Definitions for <algebra/together.hpp> (compiled once, not per TU)────────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/manipulation/together.hpp>
#include <algebra/manipulation/apart.hpp>

#include <memory>

namespace algebra {

auto together(UExpr e) -> UExpr {
    // Refusal, not a crash: the pass below recurses one frame per level, so a
    // tree deeper than kMaxTransformDepth is left alone (see Expr::too_deep).
    if (expr_too_deep(e)) return e;
    // No default form: a pair has to be named before it is filled (R10/R12 — a
    // default of 1/1 is what turned together(0) into 1).
    detail::rational::RationalForm rf = detail::rational::RationalForm::zero();
    if (!detail::rational::try_to_rational_form(*e, rf))
        return e;
    // A denominator that extracted to the zero polynomial (1/0, x/(x-x)) is not a
    // rational function. Rebuilding one would rewrite 1/0 into its numerator —
    // a value the engine cannot justify — so the input is left alone.
    if (rf.zero_denominator()) return e;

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
