#pragma once
// ── Exact multivariate polynomials — Phase 3 ──────────────────────────────────
// Coefficient-map representation behind the equality engine's polynomial
// tier (Algebra_Equality_Engine_Design.md §7.1, Phase 3):
//
//   try_to_polynomial     Expr<Rational> → exact monomial → Rational map.
//                         Fails when the expression is outside the
//                         polynomial grammar (variable denominator, function
//                         call, negative / fractional / symbolic exponent) —
//                         that is rational-tier (Phase 4) territory.
//
//   find_polynomial_witness  For two distinct coefficient maps, constructs
//                         an exact rational valuation at which the two
//                         polynomials evaluate to different values.
//
// The exact coefficient-map type and its overflow-checked arithmetic live in
// <algebra/polynomial_detail.hpp>.
//
// Soundness:
//   - Map equality  ⇔  equality as real-valued functions — a proof of
//     Equal. Polynomials have total domains (no guards), so domain
//     equivalence is trivial and no conditions arise.
//   - A distinct-map result is NotEqual ONLY at a certified point: the
//     witness is built with overflow-checked exact arithmetic and is
//     re-verified by exact evaluation (try_eval) by the caller before
//     reporting. A canonical-form mismatch alone never disproves.
//   - Any step that would leave the exact int64 range (coefficient
//     products, witness powers) degrades to failure / nullopt → Unknown.
//     The tier never relies on a value it cannot certify.
//
// Witness construction (exact, terminating, deterministic):
//   For delta = pa - pb ≠ 0, process variables in name order. Viewing the
//   current difference as univariate in the current variable x with
//   polynomial coefficients in the rest, a substituted value t kills the
//   entire polynomial only at the roots of its coefficient functions —
//   at most deg_x(delta) of them — so among deg+1 distinct admissible
//   candidates one survives. Candidates are tried as 0, 1, -1, 2, -2, …,
//   restricted to the context's sign region for x and to magnitudes that
//   keep the certified evaluation in the safe int64 range.

#include <algebra/domain.hpp>
#include <algebra/polynomial_detail.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace algebra {

// Translate an expression into its exact coefficient map. Returns false when
// the expression is outside the polynomial grammar or the coefficient
// arithmetic would overflow (both mean: this tier is not applicable).
[[nodiscard]] inline auto try_to_polynomial(const Expr<Rational>& e,
                                            CoefficientMap& out) -> bool {
    using E = Expr<Rational>;
    switch (e.op) {
        case E::Op::Number:
            out.clear();
            if (e.value != Rational{0}) out.emplace(Monomial{}, e.value);
            return true;
        case E::Op::Variable:
            out = {{Monomial{{e.name, 1}}, Rational{1}}};
            return true;
        case E::Op::Neg: {
            CoefficientMap m;
            if (!try_to_polynomial(*e.lhs, m)) return false;
            out.clear();
            for (auto& [mon, c] : m) out.emplace(mon, -c);
            return true;
        }
        case E::Op::Add: {
            CoefficientMap l, r;
            if (!try_to_polynomial(*e.lhs, l) || !try_to_polynomial(*e.rhs, r))
                return false;
            auto s = detail::add_map(l, r);
            if (!s) return false;
            out = std::move(*s);
            return true;
        }
        case E::Op::Sub: {
            CoefficientMap l, r;
            if (!try_to_polynomial(*e.lhs, l) || !try_to_polynomial(*e.rhs, r))
                return false;
            auto s = detail::sub_map(l, r);
            if (!s) return false;
            out = std::move(*s);
            return true;
        }
        case E::Op::Mul: {
            CoefficientMap l, r;
            if (!try_to_polynomial(*e.lhs, l) || !try_to_polynomial(*e.rhs, r))
                return false;
            auto p = detail::mul_map(l, r);
            if (!p) return false;
            out = std::move(*p);
            return true;
        }
        case E::Op::Div: {
            // Denominator must be a nonzero constant. Division by a
            // variable-bearing expression is a rational function (Phase 4).
            auto d = try_eval(*e.rhs, {});
            if (!d || *d == Rational{0}) return false;
            CoefficientMap n;
            if (!try_to_polynomial(*e.lhs, n)) return false;
            out.clear();
            for (auto& [mon, c] : n) {
                auto s = detail::safe_mul(c, Rational{1} / *d);
                if (!s) return false;
                out.emplace(mon, *s);
            }
            return true;
        }
        case E::Op::Pow: {
            // Exponent must be a nonnegative integer constant. Negative or
            // fractional exponents are rational functions (Phase 4);
            // symbolic exponents are out of reach.
            auto ex = try_eval(*e.rhs, {});
            if (!ex || ex->denominator() != 1) return false;
            std::int64_t k = static_cast<std::int64_t>(*ex);
            if (k < 0) return false;
            CoefficientMap base;
            if (!try_to_polynomial(*e.lhs, base)) return false;
            // Binary exponentiation.
            CoefficientMap result{{Monomial{}, Rational{1}}};
            CoefficientMap b = base;
            while (k > 0) {
                if (k & 1) {
                    auto p = detail::mul_map(result, b);
                    if (!p) return false;
                    result = std::move(*p);
                }
                k >>= 1;
                if (k > 0) {
                    auto p = detail::mul_map(b, b);
                    if (!p) return false;
                    b = std::move(*p);
                }
            }
            out = std::move(result);
            return true;
        }
        case E::Op::Apply:
            return false;   // function calls are not polynomials
    }
    return false;
}

// For two distinct coefficient maps, an exact rational valuation at which the
// polynomials evaluate to different values (nullopt: maps equal, or no
// context-admissible, in-range witness was found — incompleteness, never a
// false proof).
//
// `symbol_regions`: symbol → allowed sign region (bit0 = x<0, bit1 = x=0,
// bit2 = x>0, as in EqualityContext::sign_regions); missing symbol =
// unconstrained (7).
[[nodiscard]] inline auto find_polynomial_witness(
        const CoefficientMap& pa, const CoefficientMap& pb,
        const std::map<std::string, unsigned>& symbol_regions,
        std::size_t max_degree = 512)
    -> std::optional<Valuation> {
    auto delta = detail::sub_map(pa, pb);
    if (!delta || delta->empty()) return std::nullopt;

    // Size bounds for the overflow-safe candidate pool: |a(v)| ≤ S_a·k^d_a
    // where k bounds candidate magnitude, d_a the total degree, S_a the sum
    // of absolute coefficients (a bound, computed inexact — only used to
    // reject, so conservatism is safe).
    auto size_of = [](const CoefficientMap& m, std::int64_t& degree,
                      long double& sum) {
        degree = 0;
        sum = 0.0L;
        for (const auto& [mon, c] : m) {
            std::int64_t s = 0;
            for (const auto& [name, deg] : mon) s += deg;
            degree = std::max(degree, s);
            sum += std::abs(static_cast<long double>(c.numerator()));
        }
    };
    std::int64_t d_a = 0, d_b = 0;
    long double S_a = 0.0L, S_b = 0.0L;
    size_of(pa, d_a, S_a);
    size_of(pb, d_b, S_b);

    // Candidate k is usable when both sides' certified values stay ≤ 2^62.
    const auto value_ok = [&](long double k) {
        const auto side = [&](std::int64_t d, long double S) {
            if (S <= 0.0L) return true;
            const long double e = std::log2(S);
            if (e > 62.0L) return false;
            if (k <= 1.0L) return true;
            return std::log2(k) * static_cast<long double>(d) <= 62.0L - e - 1e-6L;
        };
        return side(d_a, S_a) && side(d_b, S_b);
    };

    Valuation v;
    CoefficientMap m = *delta;
    while (true) {
        // Next variable (smallest name in the support) and its degree D.
        std::string x;
        std::int64_t D = 0;
        for (const auto& [mon, c] : m)
            for (const auto& [name, deg] : mon) {
                if (x.empty() || name < x) x = name;
                if (name == x) D = std::max(D, deg);
            }
        if (x.empty()) break;   // nonzero constant remainder: done
        if (D > static_cast<std::int64_t>(max_degree)) return std::nullopt;

        const unsigned region =
            symbol_regions.contains(x) ? symbol_regions.at(x) : 7u;
        const auto allowed = [&](const Rational& t) {
            const unsigned r = t < Rational{0} ? 1u : (t == Rational{0} ? 2u : 4u);
            return (region & r) != 0u;
        };

        // Candidates 0, 1, -1, 2, -2, … — the first D+1 that are both
        // admissible for the context and in the exact-evaluation range.
        // (A region that excludes 0 must not stop the search: larger
        // magnitudes may still be admissible. For t ≥ 1, "nothing added"
        // means the pool is exhausted — regions are sign-based and
        // value_ok is monotone in t.)
        std::vector<Rational> cands;
        for (std::int64_t t = 0; cands.size() <= static_cast<std::size_t>(D); ++t) {
            if (t == 0) {
                if (allowed(Rational{0})) cands.push_back(Rational{0});
                continue;
            }
            const bool ok = value_ok(static_cast<long double>(t));
            bool any = false;
            if (ok && allowed(Rational{t})) { cands.push_back(Rational{t}); any = true; }
            if (ok && allowed(Rational{-t})) { cands.push_back(Rational{-t}); any = true; }
            if (!any) break;
        }
        if (cands.empty()) return std::nullopt;

        bool found = false;
        for (const auto& t : cands) {
            auto sub = detail::substitute(m, x, t);
            if (!sub || sub->empty()) continue;   // killed or undecidable
            v[x] = t;
            m = std::move(*sub);
            found = true;
            break;
        }
        if (!found) return std::nullopt;
    }
    return v;
}

}  // namespace algebra
