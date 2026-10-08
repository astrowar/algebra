#pragma once
// ── Coercion: Expr<N> → Expr<Rational> (exact domain reasoning) ────────────────
// Exact rational coercion used for domain analysis and the equality engine's
// exact tiers. Converts any Numeric-typed expression into an Expr<Rational>
// so that guard reasoning and witness search run on exact values.

#include <algebra/expr.hpp>
#include <algebra/numeric.hpp>

#include <cstdint>
#include <limits>
#include <memory>
#include <sstream>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

namespace algebra {

// Parse a decimal/scientific string into an exact Rational.
[[nodiscard]] inline auto rational_from_decimal(std::string_view s) -> Rational {
    std::size_t i = 0;
    bool neg = false;
    if (s[i] == '-' || s[i] == '+') { neg = (s[i] == '-'); ++i; }
    std::string digits;
    long frac = 0;
    for (; i < s.size() && s[i] != 'e' && s[i] != 'E'; ++i) {
        if (s[i] == '.') { ++frac; continue; }
        digits.push_back(s[i]);
    }
    long exp10 = 0;
    if (i < s.size()) {
        ++i;
        bool eneg = false;
        if (s[i] == '-' || s[i] == '+') { eneg = (s[i] == '-'); ++i; }
        for (; i < s.size(); ++i) exp10 = exp10 * 10 + (s[i] - '0');
        if (eneg) exp10 = -exp10;
    }
    long shift = frac - exp10;
    std::int64_t num = digits.empty() ? 0 : std::stoll(digits);
    std::int64_t den = 1;
    for (long k = 0; k < shift; ++k) den *= 10;
    for (long k = 0; k < -shift; ++k) num *= 10;
    if (neg) num = -num;
    return Rational{num, den};
}

template <Numeric N>
[[nodiscard]] auto to_rational(N v) -> Rational {
    if constexpr (std::same_as<N, Rational>) {
        return v;
    } else if constexpr (std::is_integral_v<N>) {
        return Rational{static_cast<std::int64_t>(v)};
    } else {
        std::ostringstream os;
        os.precision(std::numeric_limits<N>::max_digits10);
        os << v;
        return rational_from_decimal(os.str());
    }
}

template <Numeric N>
[[nodiscard]] auto coerce_to_rational(const Expr<N>& e) -> std::unique_ptr<Expr<Rational>> {
    using E = Expr<N>;
    using R = Expr<Rational>;
    switch (e.op) {
        case E::Op::Number:   return R::number(to_rational(e.value));
        case E::Op::Variable: return R::variable(e.name);
        case E::Op::Neg:      return R::neg(coerce_to_rational(*e.lhs));
        case E::Op::Add:      return R::add(coerce_to_rational(*e.lhs), coerce_to_rational(*e.rhs));
        case E::Op::Sub:      return R::sub(coerce_to_rational(*e.lhs), coerce_to_rational(*e.rhs));
        case E::Op::Mul:      return R::mul(coerce_to_rational(*e.lhs), coerce_to_rational(*e.rhs));
        case E::Op::Div:      return R::div(coerce_to_rational(*e.lhs), coerce_to_rational(*e.rhs));
        case E::Op::Pow:      return R::pow(coerce_to_rational(*e.lhs), coerce_to_rational(*e.rhs));
        case E::Op::Apply: {
            std::vector<std::unique_ptr<R>> args;
            args.reserve(e.args.size());
            for (const auto& a : e.args) args.push_back(coerce_to_rational(*a));
            return R::apply(e.name, std::move(args));
        }
    }
    return R::number(Rational{0});
}

}  // namespace algebra
