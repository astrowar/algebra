#pragma once
// ── Expression tree — evaluation (internal) ───────────────────────────────────
// The body of Expr::evaluate(), split out of expr.hpp. Evaluates a mixed-kind
// tree to a single promoted NumValue (Int < Rational < Real).
#include <algebra/expr_core.hpp>
#include <algebra/numeric.hpp>

#include <cmath>
#include <cstdint>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <string>
#include <string_view>

namespace algebra {
namespace detail {
namespace expr {

// int64 multiply with overflow detection (GCC/Clang __int128).
[[nodiscard]] inline auto mul_overflow(std::int64_t x, std::int64_t y)
    -> bool {
    const __int128 p = static_cast<__int128>(x) * y;
    return p > std::numeric_limits<std::int64_t>::max()
        || p < std::numeric_limits<std::int64_t>::min();
}

// Exact non-negative integer square root (checked) or nullopt.
[[nodiscard]] inline auto isqrt(std::int64_t x)
    -> std::optional<std::int64_t> {
    std::int64_t r = static_cast<std::int64_t>(std::sqrt(static_cast<double>(x)));
    while (static_cast<__int128>(r) * r < x) ++r;
    while (r > 0 && static_cast<__int128>(r) * r > x) --r;
    if (static_cast<__int128>(r) * r == x) return r;
    return std::nullopt;
}

[[nodiscard]] inline auto evaluate_impl(const Expr& n) -> NumValue {
    using E = Expr;
    using NV = NumValue;

    switch (n.op) {
        case E::Op::Number:   return n.num;
        case E::Op::Variable:
            if (is_math_constant(n.name)) {
                // pi / e evaluate to their (Real) double approximations.
                return NV{n.name == "pi" ? std::numbers::pi_v<double>
                                         : std::numbers::e_v<double>};
            }
            throw std::runtime_error{"cannot evaluate: " + n.print()};
        case E::Op::Neg:      return -n.lhs->evaluate();
        case E::Op::Add:      return n.lhs->evaluate() + n.rhs->evaluate();
        case E::Op::Sub:      return n.lhs->evaluate() - n.rhs->evaluate();
        case E::Op::Mul:      return n.lhs->evaluate() * n.rhs->evaluate();
        case E::Op::Div:      return n.lhs->evaluate() / n.rhs->evaluate();
        case E::Op::Pow: {
            auto b = n.lhs->evaluate();
            auto e = n.rhs->evaluate();
            auto ei = e.as_int();
            if (!ei || *ei < 0 || *ei > 100)
                throw std::runtime_error{"exponent must be a non-negative integer"};
            if (b.is_real())
                return NV{std::pow(b.to_real(), static_cast<double>(*ei))};
            if (b.is_rational()) {
                NV r{Rational{1}};
                for (int k = 0; k < *ei; ++k) r = r * b;
                return r;
            }
            NV r{std::int64_t{1}};   // Int base: overflow-checked loop
            for (int k = 0; k < *ei; ++k) {
                if (mul_overflow(r.i, b.i))
                    throw std::runtime_error{"evaluate: integer overflow in Pow"};
                r = r * b;
            }
            return r;
        }
        case E::Op::Apply: {
            if (n.args.size() != 1)
                throw std::runtime_error{"evaluate: unsupported arity for " + n.name};
            const NV a = n.args[0]->evaluate();

            if (n.name == "fact") {
                auto ni = a.as_int();
                if (!ni || *ni < 0)
                    throw std::runtime_error{
                        "evaluate: factorial requires non-negative integer"};
                if (*ni > 20)
                    throw std::runtime_error{"evaluate: factorial too large"};
                NV r{std::int64_t{1}};
                for (std::int64_t k = 2; k <= *ni; ++k) r = r * NV{k};
                return r;
            }
            if (n.name == "sqrt") {
                if (a.is_real()) {
                    if (a.d < 0)
                        throw std::runtime_error{"evaluate: sqrt of negative"};
                    return NV{std::sqrt(a.d)};
                }
                if (a.is_rational()) {
                    if (a.q < Rational{0})
                        throw std::runtime_error{"evaluate: sqrt of negative"};
                    auto sn = isqrt(a.q.numerator());
                    auto sd = isqrt(a.q.denominator());
                    if (!sn || !sd)
                        throw std::runtime_error{
                            "evaluate: sqrt of non-perfect-square Rational"};
                    return NV{Rational{*sn, *sd}};
                }
                if (a.i < 0)
                    throw std::runtime_error{"evaluate: sqrt of negative"};
                auto r = isqrt(a.i);
                if (!r)
                    throw std::runtime_error{"evaluate: sqrt of non-perfect-square int"};
                return NV{*r};
            }
            if (n.name == "abs") return a < NV{std::int64_t{0}} ? -a : a;
            if (n.name == "sign") {
                auto mk = [&](std::int64_t v) -> NV {
                    switch (a.kind) {
                        case NV::Kind::Int:      return NV{v};
                        case NV::Kind::Rational: return NV{Rational{v}};
                        case NV::Kind::Real:     return NV{static_cast<double>(v)};
                    }
                    return NV{v};
                };
                return a < NV{std::int64_t{0}} ? mk(-1) : (a == NV{std::int64_t{0}} ? mk(0) : mk(1));
            }
            if (n.name == "floor" || n.name == "ceil") {
                if (a.is_real())
                    return NV{n.name == "floor" ? std::floor(a.d) : std::ceil(a.d)};
                if (a.is_rational()) {
                    if (a.q.denominator() != 1)
                        throw std::runtime_error{
                            "evaluate: " + n.name + " of non-integer"};
                    return a;
                }
                return a;   // Int: integral by construction
            }
            // Transcendentals evaluate only for Real arguments.
            if (a.is_real()) {
                const double x = a.d;
                if (n.name == "sin")  return NV{std::sin(x)};
                if (n.name == "cos")  return NV{std::cos(x)};
                if (n.name == "tan")  return NV{std::tan(x)};
                if (n.name == "exp")  return NV{std::exp(x)};
                if (n.name == "log") {
                    if (x <= 0)
                        throw std::runtime_error{"evaluate: log of non-positive"};
                    return NV{std::log(x)};
                }
                if (n.name == "asin") {
                    if (x < -1 || x > 1)
                        throw std::runtime_error{"evaluate: asin out of domain"};
                    return NV{std::asin(x)};
                }
                if (n.name == "acos") {
                    if (x < -1 || x > 1)
                        throw std::runtime_error{"evaluate: acos out of domain"};
                    return NV{std::acos(x)};
                }
                if (n.name == "atan") return NV{std::atan(x)};
                if (n.name == "sinh") return NV{std::sinh(x)};
                if (n.name == "cosh") return NV{std::cosh(x)};
                if (n.name == "tanh") return NV{std::tanh(x)};
            }
            throw std::runtime_error{
                "evaluate: unknown function '" + n.name + "'"
                + (a.is_real() ? "" : " (not exactly representable)")};
        }
    }
    throw std::runtime_error{"cannot evaluate: " + n.print()};
}

}  // namespace expr
}  // namespace detail
} // namespace algebra
