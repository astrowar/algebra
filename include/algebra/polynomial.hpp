#pragma once
// ── Polynomials — Phase 3 ─────────────────────────────────────────────────────
// Exact polynomial forms (sum of monomials with Rational coefficients)
// behind the equality engine's polynomial tier
// (Phase_3_Polynomial_Equality.md). Split per concern (each header ≤ 200
// lines):
//   polynomial.hpp         try_to_polynomial (§5.2 extraction)
//   polynomial_detail.hpp  detail helpers (map keys, monomial degree)
//   polynomial_witness.hpp find_polynomial_witness (§5.5)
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

namespace algebra::detail::polynomial {

// Translate an expression into its exact coefficient map. Returns false when
// the expression is outside the polynomial grammar, the coefficient
// arithmetic would overflow, or the map would exceed the bounds (all mean:
// this tier is not applicable — the caller degrades to Unknown, never a
// NotEqual from an aborted expansion, RB-03). Bounds: 0 = unbounded.
[[nodiscard]] inline auto try_to_polynomial(const Expr& e, CoefficientMap& out,
                                            int max_monomials = 0, int max_degree = 0)
    -> bool {
    using E = Expr;
    const auto within = [&](const CoefficientMap& m) -> bool {
        if (max_monomials > 0 && m.size() > static_cast<std::size_t>(max_monomials))
            return false;
        if (max_degree > 0)
            for (const auto& [mon, c] : m) {
                (void)c;
                std::int64_t d = 0;
                for (const auto& [name, exp] : mon) d += exp;
                if (d > max_degree) return false;
            }
        return true;
    };
    switch (e.op) {
        case E::Op::Number:
            out.clear();
            if (e.num.is_real()) return false;
            if (e.num != NumValue{std::int64_t{0}})
                out.emplace(Monomial{}, e.num.to_rational());
            return true;
        case E::Op::Variable:
            out = {{Monomial{{e.name, 1}}, Rational{1}}};
            return within(out);
        case E::Op::Neg: {
            CoefficientMap m;
            if (!try_to_polynomial(*e.lhs, m, max_monomials, max_degree)) return false;
            out.clear();
            for (auto& [mon, c] : m) out.emplace(mon, -c);
            return within(out);
        }
        case E::Op::Add: {
            CoefficientMap l, r;
            if (!try_to_polynomial(*e.lhs, l, max_monomials, max_degree)
                || !try_to_polynomial(*e.rhs, r, max_monomials, max_degree))
                return false;
            auto s = add_map(l, r);
            if (!s) return false;
            out = std::move(*s);
            return within(out);
        }
        case E::Op::Sub: {
            CoefficientMap l, r;
            if (!try_to_polynomial(*e.lhs, l, max_monomials, max_degree)
                || !try_to_polynomial(*e.rhs, r, max_monomials, max_degree))
                return false;
            auto s = sub_map(l, r);
            if (!s) return false;
            out = std::move(*s);
            return within(out);
        }
        case E::Op::Mul: {
            CoefficientMap l, r;
            if (!try_to_polynomial(*e.lhs, l, max_monomials, max_degree)
                || !try_to_polynomial(*e.rhs, r, max_monomials, max_degree))
                return false;
            auto p = mul_map(l, r);
            if (!p) return false;
            out = std::move(*p);
            return within(out);
        }
        case E::Op::Div: {
            // Denominator must be a nonzero constant. Division by a
            // variable-bearing expression is a rational function (Phase 4).
            auto d = domain::try_eval(*e.rhs, {});
            if (!d || *d == Rational{0}) return false;
            CoefficientMap n;
            if (!try_to_polynomial(*e.lhs, n, max_monomials, max_degree)) return false;
            out.clear();
            for (auto& [mon, c] : n) {
                auto s = safe_mul(c, Rational{1} / *d);
                if (!s) return false;
                out.emplace(mon, *s);
            }
            return within(out);
        }
        case E::Op::Pow: {
            // Exponent must be a nonnegative integer constant. Negative or
            // fractional exponents are rational functions (Phase 4);
            // symbolic exponents are out of reach.
            auto ex = domain::try_eval(*e.rhs, {});
            if (!ex || ex->denominator() != 1) return false;
            std::int64_t k = static_cast<std::int64_t>(*ex);
            if (k < 0) return false;
            CoefficientMap base;
            if (!try_to_polynomial(*e.lhs, base, max_monomials, max_degree)) return false;
            // Binary exponentiation (bounds checked at every step, so a
            // rejected expansion stops instead of growing).
            CoefficientMap result{{Monomial{}, Rational{1}}};
            CoefficientMap b = base;
            while (k > 0) {
                if (k & 1) {
                    auto p = mul_map(result, b);
                    if (!p) return false;
                    result = std::move(*p);
                }
                k >>= 1;
                if (k > 0) {
                    auto p = mul_map(b, b);
                    if (!p) return false;
                    b = std::move(*p);
                }
                if (!within(result) || !within(b)) return false;
            }
            out = std::move(result);
            return within(out);
        }
        case E::Op::Apply:
            return false;   // function calls are not polynomials
    }
    return false;
}
}  // namespace algebra::detail::polynomial

#include <algebra/polynomial_from.hpp>
#include <algebra/polynomial_witness.hpp>
