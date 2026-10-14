#pragma once
// ── Cancel (checked) ──────────────────────────────────────────────────────────
// cancel_checked((x^2-1)/(x-1)) → value = x+1, guard: NonZero(x-1)
//
// Cancels the GCD of numerator and denominator in a rational expression,
// recording a DomainGuard for each cancelled factor.

#include <algebra/canonicalize.hpp>
#include <algebra/domain.hpp>
#include <algebra/expand.hpp>
#include <algebra/expr.hpp>
#include <algebra/polynomial.hpp>
#include <algebra/polynomial_from.hpp>
#include <algebra/polynomial_ops.hpp>
#include <algebra/rational_extract.hpp>
#include <algebra/simplify.hpp>

#include <memory>
#include <string>
#include <vector>

namespace algebra {

struct CancelResult {
    std::unique_ptr<Expr> value;
    std::vector<DomainGuard> guards;
    bool changed = false;
    std::string method;
};

[[nodiscard]] inline auto cancel_checked(std::unique_ptr<Expr> e) -> CancelResult {
    using CoefficientMap = detail::polynomial::CoefficientMap;
    using Monomial = detail::polynomial::Monomial;

    auto original = e->clone();
    detail::rational::RationalForm rf;
    if (!detail::rational::try_to_rational_form(*e, rf))
        return {std::move(e), {}, false, {}};

    // If den is 1, nothing to cancel.
    if (rf.den.size() == 1
        && rf.den.begin()->first.empty()
        && rf.den.begin()->second == Rational{1})
        return {detail::polynomial::from_polynomial(rf.num), {}, false, {}};

    // GCD of num and den.
    auto g = detail::poly_ops::gcd(rf.num, rf.den);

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
    std::unique_ptr<Expr> value;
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
