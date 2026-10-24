// ── Definitions for <algebra/cancel.hpp> (compiled once, not per TU)──────────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/manipulation/cancel.hpp>
#include <algebra/polynomial/polynomial_gcd.hpp>

#include <memory>
#include <string>
#include <vector>

namespace algebra {

auto cancel_checked(UExpr e) -> CancelResult {
    // Refusal, not a crash: the pass below recurses one frame per level, so a
    // tree deeper than kMaxTransformDepth is left alone (see Expr::too_deep).
    if (e->too_deep()) return {std::move(e), {}, false, "depth limit"};
    auto original = e->clone();
    // No default form: a pair has to be named before it is filled (R10/R12 — a
    // default of 1/1 is what turned together(0) into 1).
    detail::rational::RationalForm rf = detail::rational::RationalForm::zero();
    if (!detail::rational::try_to_rational_form(*e, rf))
        return {std::move(e), {}, false, {}};
    // A zero denominator is reported, never cancelled away: 1/0 is undefined, not
    // equal to its numerator.
    if (rf.zero_denominator())
        return {std::move(original), {}, false, "zero denominator"};

    // If den is 1, nothing to cancel.
    if (rf.den.size() == 1
        && rf.den.begin()->first.empty()
        && rf.den.begin()->second == Rational{1})
        return {detail::polynomial::from_polynomial(rf.num), {}, false, {}};

    // GCD of num and den — the multivariate gcd (content + primitive parts),
    // not the leading-term Euclidean loop: it finds a common factor even when
    // neither polynomial is a multiple of the other (ISSUES.md R31).
    auto g = detail::poly_ops::gcd_multivariate(rf.num, rf.den);

    // If GCD is 1 (trivial), no cancellation possible.
    if (g.size() == 1 && g.begin()->first.empty()
        && g.begin()->second == Rational{1})
        return {std::move(e), {}, false, {}};

    // Divide num and den by g.
    auto [num_q, num_r] = detail::poly_ops::divide(rf.num, g);
    auto [den_q, den_r] = detail::poly_ops::divide(rf.den, g);
    (void)num_r; (void)den_r;

    // Build a guard for the GCD: one NonZero guard on the whole cancelled
    // factor (e.g. "x-1 ≠ 0" rather than one guard per monomial).
    std::vector<DomainGuard> guards;
    if (!g.empty() && g.size() > 1) {
        auto guard_expr = detail::polynomial::from_polynomial(g);
        guards.emplace_back(GuardKind::NonZero, std::move(guard_expr));
    } else if (g.size() == 1 && !g.begin()->first.empty()) {
        auto guard_expr = detail::polynomial::from_polynomial(g);
        guards.emplace_back(GuardKind::NonZero, std::move(guard_expr));
    }

    // Build the result value.
    UExpr value;
    if (den_q.empty()) {
        // Denominator became zero (shouldn't happen with valid GCD)
        value = detail::polynomial::from_polynomial(num_q);
    } else if (den_q.size() == 1
               && den_q.begin()->first.empty()
               && den_q.begin()->second == Rational{1}) {
        value = detail::polynomial::from_polynomial(num_q);
    } else {
        auto n = detail::polynomial::from_polynomial(num_q);
        auto d = detail::polynomial::from_polynomial(den_q);
        value = Expr::div(std::move(n), std::move(d));
    }
    value = simplify(std::move(value));

    bool changed = !structurally_equal(*original, *value);
    return {std::move(value), std::move(guards), changed, "gcd_cancel"};
}
}  // namespace algebra
