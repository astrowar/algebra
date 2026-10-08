#pragma once
// ── Rational functions — extraction (Phase 4) ─────────────────────────────────
// try_to_rational_form: Expr → bounded exact (num, den) pair (§4.1).
// Split out of rational.hpp.
#include <algebra/domain.hpp>
#include <algebra/polynomial.hpp>
#include <algebra/rational_form.hpp>

#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>

namespace algebra {
// Convert a supported arithmetic expression into an exact (numerator,
// denominator) pair (§4.1). Returns false when the expression is outside
// the rational grammar or the exact arithmetic would overflow / exceed the
// limits — the caller reports Unknown, never a false proof.
//
//   number            c/1
//   variable          x/1
//   -e                -(n)/d
//   a/b ± c/d         (ad ± cb)/(bd)
//   (a/b)·(c/d)       (ac)/(bd)
//   (a/b)/(c/d)       (ad)/(bc)      (divisor-nonzero guard stays in the tree)
//   (a/b)^k, k>0      a^k/b^k
//   (a/b)^k, k<0      b^{-k}/a^{-k}  (base-nonzero guard stays in the tree)
//   Apply             fail           (functions are not rational here)
[[nodiscard]] inline auto try_to_rational_form(const Expr& e,
                                               RationalForm& out,
                                               int max_monomials = 4096,
                                               int max_degree = 512) -> bool {
    using E = Expr;
    const auto bounded = [&](const CoefficientMap& m) -> bool {
        return detail::map_within(m, max_monomials, max_degree);
    };
    // Bounded binary powering (overflow-checked by mul_map).
    const auto pow_map = [&](const CoefficientMap& base, std::int64_t k)
        -> std::optional<CoefficientMap> {
        CoefficientMap result{{Monomial{}, Rational{1}}};
        CoefficientMap b = base;
        while (k > 0) {
            if (k & 1) {
                auto p = detail::mul_map(result, b);
                if (!p || !bounded(*p)) return std::nullopt;
                result = std::move(*p);
            }
            k >>= 1;
            if (k > 0) {
                auto p = detail::mul_map(b, b);
                if (!p || !bounded(*p)) return std::nullopt;
                b = std::move(*p);
            }
        }
        return result;
    };

    switch (e.op) {
        case E::Op::Number:
            out = RationalForm{};
            if (e.num.is_real()) return false;
            if (e.num != NumValue{std::int64_t{0}})
                out.num = {{Monomial{}, e.num.to_rational()}};
            return true;
        case E::Op::Variable:
            out = RationalForm{};
            out.num = {{Monomial{{e.name, 1}}, Rational{1}}};
            return true;
        case E::Op::Neg: {
            RationalForm inner;
            if (!try_to_rational_form(*e.lhs, inner, max_monomials, max_degree))
                return false;
            out = RationalForm{};
            for (const auto& [mon, c] : inner.num) out.num.emplace(mon, -c);
            out.den = std::move(inner.den);
            return true;
        }
        case E::Op::Add:
        case E::Op::Sub: {
            RationalForm l, r;
            if (!try_to_rational_form(*e.lhs, l, max_monomials, max_degree) ||
                !try_to_rational_form(*e.rhs, r, max_monomials, max_degree))
                return false;
            auto d1d2 = detail::mul_map(l.den, r.den);
            auto n1d2 = detail::mul_map(l.num, r.den);
            auto n2d1 = detail::mul_map(r.num, l.den);
            if (!d1d2 || !n1d2 || !n2d1) return false;
            auto num = e.op == E::Op::Add ? detail::add_map(*n1d2, *n2d1)
                                          : detail::sub_map(*n1d2, *n2d1);
            if (!num || !bounded(*num) || !bounded(*d1d2)) return false;
            out = RationalForm{};
            out.num = std::move(*num);
            out.den = std::move(*d1d2);
            return true;
        }
        case E::Op::Mul: {
            RationalForm l, r;
            if (!try_to_rational_form(*e.lhs, l, max_monomials, max_degree) ||
                !try_to_rational_form(*e.rhs, r, max_monomials, max_degree))
                return false;
            auto num = detail::mul_map(l.num, r.num);
            auto den = detail::mul_map(l.den, r.den);
            if (!num || !den || !bounded(*num) || !bounded(*den)) return false;
            out = RationalForm{};
            out.num = std::move(*num);
            out.den = std::move(*den);
            return true;
        }
        case E::Op::Div: {
            RationalForm l, r;
            if (!try_to_rational_form(*e.lhs, l, max_monomials, max_degree) ||
                !try_to_rational_form(*e.rhs, r, max_monomials, max_degree))
                return false;
            auto num = detail::mul_map(l.num, r.den);
            auto den = detail::mul_map(l.den, r.num);
            if (!num || !den || !bounded(*num) || !bounded(*den)) return false;
            out = RationalForm{};
            out.num = std::move(*num);
            out.den = std::move(*den);
            return true;
        }
        case E::Op::Pow: {
            auto ex = try_eval(*e.rhs, {});
            if (!ex || ex->denominator() != 1) return false;  // non-integer / symbolic
            const std::int64_t k = static_cast<std::int64_t>(*ex);
            RationalForm base;
            if (!try_to_rational_form(*e.lhs, base, max_monomials, max_degree))
                return false;
            if (k >= 0) {
                auto n = pow_map(base.num, k);
                auto d = pow_map(base.den, k);
                if (!n || !d) return false;
                out = RationalForm{};
                out.num = std::move(*n);
                out.den = std::move(*d);
                return true;
            }
            const std::int64_t m = -k;
            auto d = pow_map(base.den, m);
            auto n = pow_map(base.num, m);
            if (!d || !n) return false;
            out = RationalForm{};
            out.num = std::move(*d);
            out.den = std::move(*n);
            return true;
        }
        case E::Op::Apply:
            return false;   // function calls are not rational (§4.1)
    }
    return false;
}
}  // namespace algebra
