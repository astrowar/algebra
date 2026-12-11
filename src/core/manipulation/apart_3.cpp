// ── Definitions for <algebra/apart.hpp> (compiled once, not per TU)───────────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include "core/polynomial/polynomial_detail.hpp"
#include <algebra/manipulation/apart.hpp>
#include <algebra/simplify/simplify.hpp>
#include <algebra/polynomial/polynomial_ops.hpp>
#include <algorithm>
#include <cstdint>
#include <memory>
#include <numeric>
#include <vector>
namespace algebra {
auto apart(UExpr e) -> UExpr {
    using CoefficientMap = detail::polynomial::CoefficientMap;
    using Monomial = detail::polynomial::Monomial;
    using detail::polynomial::add_term;
    using detail::polynomial::from_polynomial;
    using detail::poly_ops::divide;
    // Is this coefficient map a polynomial in `var` alone (constants allowed)?
    auto univariate_in = [](const CoefficientMap& m, SymbolId var) {
        for (const auto& [mon, c] : m) {
            (void)c;
            for (const auto& [name, deg] : mon) {
                (void)deg;
                if (name != var) return false;
            }
        }
        return true;
    };
    // A constant-1 map, used to decide whether a denominator is worth printing.
    auto is_one = [](const CoefficientMap& m) {
        return m.size() == 1 && m.begin()->first.empty()
                   && m.begin()->second == Rational{1};
    };
    // Rebuild `whole + num/den` without decomposing anything. This is the shape
    // every refusal path returns to: an equivalent expression, never a dropped
    // denominator (dropping it is what turned apart(x/2) into x — ISSUES R14).
    auto as_fraction = [&](const CoefficientMap& num, const CoefficientMap& den,
                           const CoefficientMap& whole) -> UExpr {
        UExpr frac = from_polynomial(num);
        if (!is_one(den))
            frac = Expr::div(std::move(frac), from_polynomial(den));
        if (!whole.empty())
            frac = Expr::add(from_polynomial(whole), std::move(frac));
        return simplify(std::move(frac));
    };
    // Extract (num, den).
    // No default form: a pair has to be named before it is filled (R10/R12 — a
    // default of 1/1 is what turned together(0) into 1).
    detail::rational::RationalForm rf = detail::rational::RationalForm::zero();
    if (!detail::rational::try_to_rational_form(*e, rf))
        return e;
    if (rf.zero_denominator()) return e;   // undefined: never decomposed into a value
    // den is 1: the fraction is a polynomial already.
    if (is_one(rf.den))
        return simplify(from_polynomial(rf.num));
    // Decompose with respect to the first variable appearing in the denominator —
    // taken as the IDENTITY it already is in the map key (no name involved).
    SymbolId var = kNoSymbol;
    for (const auto& [mon, c] : rf.den) {
        (void)c;
        if (!mon.empty()) { var = mon.begin()->first; break; }
    }
    if (var == kNoSymbol)
        return as_fraction(rf.num, rf.den, {});   // den is a constant ≠ 1: keep it
    // The decomposition below is over Q, so both sides must be polynomials in
    // `var` alone. A numerator carrying other variables has polynomial
    // coefficients, and those are exactly what the old version quietly dropped
    // (apart(x/2/y) gave 1/(2y), losing x). Refusing is honest; guessing is not.
    if (!univariate_in(rf.den, var) || !univariate_in(rf.num, var))
        return e;
    // Improper fraction: split off the whole part first, so that the remaining
    // numerator has degree below the denominator's. Without this step the
    // high-degree terms were silently indexed out of range and vanished
    // (apart(x^2/x) returned x^2; apart((x^2-1)/(x-1)) returned -1/(x-1)).
    auto [whole, rem] = divide(rf.num, rf.den);
    if (rem.empty())
        return simplify(from_polynomial(whole));
    // Factor the denominator, then merge repeated factors into one entry with a
    // multiplicity (the root loop finds x+1 twice for (x+1)^2, and two identical
    // columns make the linear system singular).
    auto factors = detail::apart::factor_univariate(rf.den, var);
    for (auto it = factors.begin(); it != factors.end(); ++it) {
        // erase() RETURNS the iterator of the element that shifted into the
        // erased slot; the old `erase(jt); --jt;` decremented an INVALIDATED
        // iterator -- UB that Release silently tolerated but every Debug STL
        // build aborts on ("can't decrement invalidated vector iterator",
        // caught 2026-12-09 by the first plain-Debug suite run).
        for (auto jt = std::next(it); jt != factors.end();) {
            if (it->poly == jt->poly) {
                it->multiplicity += jt->multiplicity;
                jt = factors.erase(jt);
            } else {
                ++jt;
            }
        }
    }
    if (factors.empty())
        return as_fraction(rem, rf.den, whole);   // unfactored constant content only
    // Count unknowns: A_{j,p,m} for each factor j, power p, coefficient of var^m.
    int total_unknowns = 0;
    int total_degree = 0;
    for (const auto& f : factors) {
        int d = detail::apart::factor_degree(f.poly, var);
        if (d < 1) d = 1;   // a constant factor, or a degree past the int ceiling:
                            // one unknown for it, and the remainder guard below
                            // refuses if that undercounts
        total_unknowns += static_cast<int>(f.multiplicity) * d;
        total_degree += static_cast<int>(f.multiplicity) * d;
    }
    int num_eqs = total_degree + 1;
    if (num_eqs <= 0 || total_unknowns <= 0)
        return as_fraction(rem, rf.den, whole);
    struct UnknownRef {
        int factor_idx;
        int power;
        int coeff_deg;
    };
    std::vector<UnknownRef> unknowns;
    for (std::size_t fi = 0; fi < factors.size(); ++fi) {
        auto d = detail::apart::factor_degree(factors[fi].poly, var);
        if (d < 1) d = 1;
        for (std::int64_t p = 1; p <= factors[fi].multiplicity; ++p)
            for (int m = 0; m < d; ++m)
                unknowns.push_back({static_cast<int>(fi), static_cast<int>(p), m});
    }
    int n_unknowns = static_cast<int>(unknowns.size());
    if (n_unknowns != total_unknowns)
        return as_fraction(rem, rf.den, whole);
    // deg(remainder) < deg(den) = total_degree after the split above; anything
    // else means the factors do not multiply back to den, in which case the
    // system would be built on a lie. The comparison is done in int64: the
    // exponent in the map is int64, and narrowing it to the row index is what
    // this loop exists to reject.
    for (const auto& [mon, c] : rem) {
        (void)c;
        if (detail::polynomial::degree_of_var(mon, var) >= num_eqs)
            return as_fraction(rem, rf.den, whole);
    }
    // Cross-multiply by den:  rem = sum_j A_j * (den / f_j^power).
    std::vector<std::vector<Rational>> A(num_eqs, std::vector<Rational>(n_unknowns, Rational{0}));
    std::vector<Rational> b(num_eqs, Rational{0});
    for (const auto& [mon, c] : rem) {
        // Safe index: the refusal loop above rejected every degree >= num_eqs.
        const auto deg = detail::polynomial::degree_of_var(mon, var);
        b[static_cast<std::size_t>(deg)] = c;
    }
    for (int ui = 0; ui < n_unknowns; ++ui) {
        const auto& ur = unknowns[ui];
        const auto& f = factors[ur.factor_idx];
        auto fp = detail::polynomial::pow_map(f.poly, ur.power);
        if (!fp) return as_fraction(rem, rf.den, whole);   // coefficient overflow
        auto [qp, qrem] = divide(rf.den, *fp);
        if (!qrem.empty())
            return as_fraction(rem, rf.den, whole);   // not actually a factor
        for (const auto& [mon, c] : qp) {
            const auto deg_qp = detail::polynomial::degree_of_var(mon, var);
            const std::int64_t target = deg_qp + ur.coeff_deg;
            if (target < num_eqs)
                A[static_cast<std::size_t>(target)][ui] += c;
        }
    }
    auto x = detail::apart::solve_linear_system(std::move(A), std::move(b));
    if (!x)
        return as_fraction(rem, rf.den, whole);   // singular: leave the fraction alone
    // Assemble whole + sum_j A_j / f_j^power.
    UExpr result;
    for (std::size_t ui = 0; ui < unknowns.size(); ++ui) {
        if ((*x)[ui] == Rational{0}) continue;
        const auto& ur = unknowns[ui];
        const auto& f = factors[ur.factor_idx];
        CoefficientMap num_poly;
        if (!add_term(num_poly, Monomial{{var, ur.coeff_deg}}, (*x)[ui]))
            return as_fraction(rem, rf.den, whole);   // overflow: report by refusing
        auto fp = detail::polynomial::pow_map(f.poly, ur.power);
        if (!fp) return as_fraction(rem, rf.den, whole);
        auto term = Expr::div(from_polynomial(num_poly), from_polynomial(*fp));
        result = result ? Expr::add(std::move(result), std::move(term)) : std::move(term);
    }
    if (!result)
        return as_fraction(rem, rf.den, whole);
    if (!whole.empty())
        result = Expr::add(from_polynomial(whole), std::move(result));
    return simplify(std::move(result));
}
}  // namespace algebra
