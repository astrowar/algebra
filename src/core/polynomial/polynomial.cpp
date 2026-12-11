// ── Definitions for <algebra/polynomial.hpp> (compiled once, not per TU)──────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include "core/polynomial/polynomial_detail.hpp"
#include <algebra/polynomial/polynomial.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace algebra::detail::polynomial {

auto try_to_polynomial(const Expr& e, CoefficientMap& out,
                       PolyLimits limits)
    -> bool {
    using E = Expr;
    // A non-positive bound means "library default", never "no bound": an
    // untrusted input must degrade to "not a polynomial" instead of running
    // the thread out of memory (see <algebra/core/limits.hpp>).
    const PolyLimits lim = limits.normalized();
    const std::size_t cap_monomials = static_cast<std::size_t>(lim.monomials);
    const std::int64_t cap_degree = lim.degree;
    const auto within = [&](const CoefficientMap& m) -> bool {
        if (m.size() > cap_monomials)
            return false;
        for (const auto& [mon, c] : m) {
            (void)c;
            std::int64_t d = 0;
            for (const auto& [name, exp] : mon) {
                (void)name;
                if (d > cap_degree - exp) return false;   // overflow-safe sum
                d += exp;
            }
            if (d > cap_degree) return false;
        }
        return true;
    };
    switch (e.op) {
        case E::Op::Number:
            out.clear();
            if (e.num().is_real()) return false;
            if (e.num() != NumValue{std::int64_t{0}})
                out.emplace(Monomial{}, e.num().to_rational());
            return true;
        case E::Op::Variable:
            // The leaf already carries its IDENTITY — no name is decoded or re-interned.
            out = {{Monomial{{e.sym_id(), 1}}, Rational{1}}};
            return within(out);
        case E::Op::Neg: {
            CoefficientMap m;
            if (!try_to_polynomial(*e.lhs, m, lim)) return false;
            out.clear();
            for (auto& [mon, c] : m) out.emplace(mon, -c);
            return within(out);
        }
        case E::Op::Add: {
            CoefficientMap l, r;
            if (!try_to_polynomial(*e.lhs, l, lim)
                || !try_to_polynomial(*e.rhs, r, lim))
                return false;
            auto s = add_map(l, r);
            if (!s) return false;
            out = std::move(*s);
            return within(out);
        }
        case E::Op::Sub: {
            CoefficientMap l, r;
            if (!try_to_polynomial(*e.lhs, l, lim)
                || !try_to_polynomial(*e.rhs, r, lim))
                return false;
            auto s = sub_map(l, r);
            if (!s) return false;
            out = std::move(*s);
            return within(out);
        }
        case E::Op::Mul: {
            CoefficientMap l, r;
            if (!try_to_polynomial(*e.lhs, l, lim)
                || !try_to_polynomial(*e.rhs, r, lim))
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
            if (!try_to_polynomial(*e.lhs, n, lim)) return false;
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
            if (!try_to_polynomial(*e.lhs, base, lim)) return false;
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
