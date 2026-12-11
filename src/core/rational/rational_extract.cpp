// ── Definitions for <algebra/rational_extract.hpp> (compiled once, not per TU)────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include "core/polynomial/polynomial_detail.hpp"
#include "core/polynomial/polynomial_detail.hpp"
#include "core/polynomial/polynomial_detail.hpp"
#include <algebra/rational/rational_extract.hpp>

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <utility>

namespace algebra::detail::rational {
namespace {

auto extract_into(const Expr& e,
                  RationalForm& out,
                  PolyLimits limits) -> bool {
    using E = Expr;
    const auto bounded = [&](const polynomial::CoefficientMap& m) -> bool {
        return map_within(m, limits.monomials, limits.degree);
    };
    // Bounded binary powering (overflow-checked by mul_map).
    const auto pow_map = [&](const polynomial::CoefficientMap& base, std::int64_t k)
        -> std::optional<polynomial::CoefficientMap> {
        polynomial::CoefficientMap result{{polynomial::Monomial{}, Rational{1}}};
        polynomial::CoefficientMap b = base;
        while (k > 0) {
            if (k & 1) {
                auto p = polynomial::mul_map(result, b);
                if (!p || !bounded(*p)) return std::nullopt;
                result = std::move(*p);
            }
            k >>= 1;
            if (k > 0) {
                auto p = polynomial::mul_map(b, b);
                if (!p || !bounded(*p)) return std::nullopt;
                b = std::move(*p);
            }
        }
        return result;
    };

    switch (e.op) {
        case E::Op::Number:
            if (e.num().is_real()) return false;
            // A literal is its own numerator; zero is the empty map, never the
            // default {1} (R10).
            out = (e.num() == NumValue{std::int64_t{0}})
                      ? RationalForm::zero()
                      : RationalForm::constant(e.num().to_rational());
            return true;
        case E::Op::Variable:
            out = RationalForm::from({{polynomial::Monomial{{std::string(e.name()), 1}}, Rational{1}}},
                                     {{polynomial::Monomial{}, Rational{1}}});
            return true;
        case E::Op::Neg: {
            RationalForm inner = RationalForm::zero();
            if (!extract_into(*e.lhs, inner, limits))
                return false;
            // Negate into a fresh map: there is no pre-populated numerator left to
            // emplace onto, which is what made -e come out as 1 - e (R12).
            polynomial::CoefficientMap negated;
            for (const auto& [mon, c] : inner.num) negated.emplace(mon, -c);
            out = RationalForm::from(std::move(negated), std::move(inner.den));
            return true;
        }
        case E::Op::Add:
        case E::Op::Sub: {
            RationalForm l = RationalForm::zero(), r = RationalForm::zero();
            if (!extract_into(*e.lhs, l, limits) ||
                !extract_into(*e.rhs, r, limits))
                return false;
            auto d1d2 = polynomial::mul_map(l.den, r.den);
            auto n1d2 = polynomial::mul_map(l.num, r.den);
            auto n2d1 = polynomial::mul_map(r.num, l.den);
            if (!d1d2 || !n1d2 || !n2d1) return false;
            auto num = e.op == E::Op::Add ? polynomial::add_map(*n1d2, *n2d1)
                                          : polynomial::sub_map(*n1d2, *n2d1);
            if (!num || !bounded(*num) || !bounded(*d1d2)) return false;
            out = RationalForm::from(std::move(*num), std::move(*d1d2));
            return true;
        }
        case E::Op::Mul: {
            RationalForm l = RationalForm::zero(), r = RationalForm::zero();
            if (!extract_into(*e.lhs, l, limits) ||
                !extract_into(*e.rhs, r, limits))
                return false;
            auto num = polynomial::mul_map(l.num, r.num);
            auto den = polynomial::mul_map(l.den, r.den);
            if (!num || !den || !bounded(*num) || !bounded(*den)) return false;
            out = RationalForm::from(std::move(*num), std::move(*den));
            return true;
        }
        case E::Op::Div: {
            RationalForm l = RationalForm::zero(), r = RationalForm::zero();
            if (!extract_into(*e.lhs, l, limits) ||
                !extract_into(*e.rhs, r, limits))
                return false;
            auto num = polynomial::mul_map(l.num, r.den);
            auto den = polynomial::mul_map(l.den, r.num);
            if (!num || !den || !bounded(*num) || !bounded(*den)) return false;
            // A zero divisor lands here as an empty denominator map: that is a
            // legal form (1/0 is a form, not a value) and every consumer must
            // check zero_denominator() before using it.
            out = RationalForm::from(std::move(*num), std::move(*den));
            return true;
        }
        case E::Op::Pow: {
            auto ex = domain::try_eval(*e.rhs, {});
            if (!ex || ex->denominator() != 1) return false;  // non-integer / symbolic
            const std::int64_t k = static_cast<std::int64_t>(*ex);
            RationalForm base = RationalForm::zero();
            if (!extract_into(*e.lhs, base, limits))
                return false;
            if (k >= 0) {
                auto n = pow_map(base.num, k);
                auto d = pow_map(base.den, k);
                if (!n || !d) return false;
                out = RationalForm::from(std::move(*n), std::move(*d));
                return true;
            }
            const std::int64_t m = -k;
            auto d = pow_map(base.den, m);
            auto n = pow_map(base.num, m);
            if (!d || !n) return false;
            out = RationalForm::from(std::move(*d), std::move(*n));
            return true;
        }
        case E::Op::Apply:
            return false;   // function calls are not rational (§4.1)
    }
    return false;
}

}  // namespace

auto try_to_rational_form(const Expr& e,
                          RationalForm& out,
                          PolyLimits limits) -> bool {
    if (!extract_into(e, out, limits))
        return false;
    // A malformed pair (a zero coefficient parked in a map) is a bug in this
    // function, not a fact about the input: catch it where it is produced. Debug
    // builds only; the release path stays as fast as it was.
    assert(out.invariant());
    return true;
}
}  // namespace algebra::detail::rational
