#pragma once
// ── Polynomial operations: division, GCD, remainder ──────────────────────────
// Public wrappers (polynomial_divide, polynomial_gcd, polynomial_remainder)
// over the internal CoefficientMap machinery. The core long-division algorithm
// works on monomial-ordered CoefficientMaps; for univariate polynomials it
// degenerates to standard polynomial long division.
//
//   polynomial_divide(a, b, var)  → pair<Expr, Expr> (quotient, remainder)
//   polynomial_gcd(a, b, var)    → Expr
//   polynomial_remainder(a, b, var) → Expr

#include <algebra/polynomial.hpp>
#include <algebra/polynomial_from.hpp>
#include <algebra/expand.hpp>
#include <algebra/expr.hpp>

#include <algorithm>
#include <memory>
#include <string_view>
#include <utility>
#include <vector>

namespace algebra {
namespace detail {
namespace poly_ops {

using polynomial::CoefficientMap;
using polynomial::Monomial;

// The "leading" monomial in the natural std::map ordering (lex on variable
// names, then exponents).
[[nodiscard]] inline auto leading_monomial(const CoefficientMap& m) -> const Monomial& {
    return m.rbegin()->first;
}

[[nodiscard]] inline auto leading_coeff(const CoefficientMap& m) -> const Rational& {
    return m.rbegin()->second;
}

// True when every variable in `divisor` appears in `dividend` with ≥ exponent.
[[nodiscard]] inline auto monomial_divides(const Monomial& divisor,
                                            const Monomial& dividend) -> bool {
    for (const auto& [name, deg] : divisor) {
        auto it = dividend.find(name);
        if (it == dividend.end() || it->second < deg) return false;
    }
    return true;
}

// dividend / divisor as monomials (exponent subtraction; remove zeros).
[[nodiscard]] inline auto monomial_div(const Monomial& dividend,
                                        const Monomial& divisor) -> Monomial {
    Monomial result = dividend;
    for (const auto& [name, deg] : divisor)
        result[name] -= deg;
    for (auto it = result.begin(); it != result.end(); ) {
        if (it->second == 0) it = result.erase(it);
        else ++it;
    }
    return result;
}

// Polynomial long division: dividend = quotient * divisor + remainder.
// Requires that the leading term of divisor divides the leading term of
// dividend at every step (guaranteed for univariate polynomials).
inline auto divide(CoefficientMap dividend, const CoefficientMap& divisor)
    -> std::pair<CoefficientMap, CoefficientMap> {
    CoefficientMap quot;
    while (!dividend.empty()) {
        const auto& lt_div = leading_monomial(divisor);
        const auto& lt_rem = leading_monomial(dividend);
        if (!monomial_divides(lt_div, lt_rem)) break;

        Monomial term_mon = monomial_div(lt_rem, lt_div);
        Rational term_coeff = dividend.at(lt_rem) / divisor.at(lt_div);

        polynomial::add_term(quot, term_mon, term_coeff);

        // Subtract term * divisor from remainder.
        CoefficientMap prod;
        polynomial::add_term(prod, term_mon, term_coeff);
        auto p = polynomial::mul_map(prod, divisor);
        if (p) {
            auto s = polynomial::sub_map(dividend, *p);
            if (s) dividend = std::move(*s);
            else break;
        } else break;
    }
    return {std::move(quot), std::move(dividend)};
}

// Euclidean GCD: gcd(a, b) = gcd(b, a mod b); normalize leading coeff to 1.
[[nodiscard]] inline auto gcd(CoefficientMap a, CoefficientMap b)
    -> CoefficientMap {
    while (!b.empty()) {
        auto [q, r] = divide(std::move(a), b);
        a = std::move(b);
        b = std::move(r);
    }
    // Normalize: make the leading coefficient positive (monic).
    if (!a.empty()) {
        const auto& lc = leading_coeff(a);
        if (lc != Rational{1}) {
            for (auto& [mon, c] : a)
                c = c / lc;
        }
        // If the leading coefficient is negative after monic normalization,
        // flip signs to keep it positive.
        if (leading_coeff(a) < Rational{0})
            for (auto& [mon, c] : a)
                c = -c;
    }
    return a;
}

}  // namespace poly_ops
}  // namespace detail

// ── Public API ────────────────────────────────────────────────────────────────

// Divide univariate polynomial `a` by `b` (both in `var`).
// Returns (quotient, remainder) as Expr trees.
[[nodiscard]] inline auto polynomial_divide(std::unique_ptr<Expr> a,
                                             std::unique_ptr<Expr> b,
                                             std::string_view var)
    -> std::pair<std::unique_ptr<Expr>, std::unique_ptr<Expr>> {
    (void)var;
    auto ea = expand(std::move(a));
    auto eb = expand(std::move(b));
    detail::polynomial::CoefficientMap ma, mb;
    if (!detail::polynomial::try_to_polynomial(*ea, ma))
        return std::make_pair(std::move(ea), std::move(eb));
    if (!detail::polynomial::try_to_polynomial(*eb, mb))
        return std::make_pair(std::move(ea), std::move(eb));
    if (mb.empty())
        throw std::runtime_error{"polynomial_divide: zero divisor"};
    auto [q, r] = detail::poly_ops::divide(std::move(ma), mb);
    return std::make_pair(detail::polynomial::from_polynomial(q),
                          detail::polynomial::from_polynomial(r));
}

// GCD of two univariate polynomials (monic normalization).
[[nodiscard]] inline auto polynomial_gcd(std::unique_ptr<Expr> a,
                                          std::unique_ptr<Expr> b,
                                          std::string_view var)
    -> std::unique_ptr<Expr> {
    (void)var;
    auto ea = expand(std::move(a));
    auto eb = expand(std::move(b));
    detail::polynomial::CoefficientMap ma, mb;
    if (!detail::polynomial::try_to_polynomial(*ea, ma)) return ea;
    if (!detail::polynomial::try_to_polynomial(*eb, mb)) return eb;
    auto g = detail::poly_ops::gcd(std::move(ma), std::move(mb));
    return detail::polynomial::from_polynomial(g);
}

// Remainder of polynomial `a` divided by `b`.
[[nodiscard]] inline auto polynomial_remainder(std::unique_ptr<Expr> a,
                                                 std::unique_ptr<Expr> b,
                                                 std::string_view var)
    -> std::unique_ptr<Expr> {
    auto [q, r] = polynomial_divide(std::move(a), std::move(b), var);
    (void)q;
    return std::move(r);
}

}  // namespace algebra
