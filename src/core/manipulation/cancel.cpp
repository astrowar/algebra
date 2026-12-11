// ── Definitions for <algebra/cancel.hpp> (compiled once, not per TU)──────────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/manipulation/cancel.hpp>
#include <algebra/matching/matching.hpp>
#include <algebra/simplify/simplify.hpp>
#include <algebra/polynomial/polynomial_ops.hpp>
#include <algebra/polynomial/polynomial_gcd.hpp>

#include <memory>
#include <string>
#include <vector>

namespace algebra {

auto cancel_checked(UExpr e) -> CancelResult {
    // Refusal, not a crash: the pass below recurses one frame per level, so a
    // tree deeper than kMaxTransformDepth is left alone (see Expr::too_deep).
    if (expr_too_deep(e)) return {std::move(e), {}, false, "depth limit", false};
    auto original = e->clone();
    // No default form: a pair has to be named before it is filled (R10/R12 — a
    // default of 1/1 is what turned together(0) into 1).
    detail::rational::RationalForm rf = detail::rational::RationalForm::zero();
    if (!detail::rational::try_to_rational_form(*e, rf))
        return {std::move(e), {}, false, {}, false};
    // A zero denominator is reported, never cancelled away: 1/0 is undefined, not
    // equal to its numerator.
    if (rf.zero_denominator())
        return {std::move(original), {}, false, "zero denominator", false};

    // If den is 1, nothing to cancel — the fraction is trivially reduced.
    if (rf.den.size() == 1
        && rf.den.begin()->first.empty()
        && rf.den.begin()->second == Rational{1})
        return {detail::polynomial::from_polynomial(rf.num), {}, false, {}, true};

    // GCD of num and den — the multivariate gcd (content + primitive parts),
    // not the leading-term Euclidean loop: it finds a common factor even when
    // neither polynomial is a multiple of the other (ISSUES.md R31).
    //
    // The *checked* gcd distinguishes a completed coprime (true gcd = 1) from a
    // refusal (a step degraded to 1 on a budget / overflow). Both leave the
    // fraction unchanged, but only the former proves the fraction is reduced.
    auto g = detail::poly_ops::gcd_multivariate_checked(rf.num, rf.den);

    // Incomplete GCD: a step refused, so nothing is proved. The fraction is left
    // alone and gcd_complete is false — a caller must not read this as "coprime".
    if (!gcd_completed(g))
        return {std::move(e), {}, false, "gcd_incomplete", false};

    // If GCD is 1 (trivial, and the gcd *completed*): no cancellation possible,
    // and this genuinely means the num/den are coprime.
    if (gcd_is_coprime(g))
        return {std::move(e), {}, false, {}, true};

    detail::polynomial::CoefficientMap gmap = std::move(g.value);
    // Divide num and den by g.
    auto [num_q, num_r] = detail::poly_ops::divide(rf.num, gmap);
    auto [den_q, den_r] = detail::poly_ops::divide(rf.den, gmap);
    (void)num_r; (void)den_r;

    // Build a guard for the GCD: one NonZero guard on the whole cancelled
    // factor (e.g. "x-1 ≠ 0" rather than one guard per monomial).
    std::vector<DomainGuard> guards;
    if (!gmap.empty() && gmap.size() > 1) {
        auto guard_expr = detail::polynomial::from_polynomial(gmap);
        guards.emplace_back(GuardKind::NonZero, std::move(guard_expr));
    } else if (gmap.size() == 1 && !gmap.begin()->first.empty()) {
        auto guard_expr = detail::polynomial::from_polynomial(gmap);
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
    // Completed: the GCD ran to a genuine coprime/common answer (gcd_complete
    // stays true — set in the header, and only an *incomplete* result flips it).
    return {std::move(value), std::move(guards), changed, "gcd_cancel", true};
}
}  // namespace algebra
