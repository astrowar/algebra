// ── Definitions for <algebra/together.hpp> (compiled once, not per TU)────────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/manipulation/together.hpp>

#include <memory>

namespace algebra {

auto together(UExpr e) -> UExpr {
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
