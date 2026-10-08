#pragma once
// ── Expression tree — evaluation (internal) ───────────────────────────────────
// The body of Expr::evaluate(), split out of expr.hpp so both stay ≤ 200
// lines. Instantiated on first use, by which time Expr<N> is complete.
#include <algebra/expr_core.hpp>
#include <algebra/numeric.hpp>

#include <cmath>
#include <concepts>
#include <cstdint>
#include <limits>
#include <numbers>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>

namespace algebra {
namespace detail {

// Evaluate an exact / floating-point expression tree (see Expr::evaluate).
template <Numeric N>
auto evaluate_impl(const Expr<N>& n) -> N {
        switch (n.op) {
            case Expr<N>::Op::Number:   return n.value;
            case Expr<N>::Op::Variable:
                if (is_math_constant(n.name)) {
                    if constexpr (std::is_floating_point_v<N>)
                        return n.name == "pi" ? std::numbers::pi_v<N> : std::numbers::e_v<N>;
                    throw std::runtime_error{
                        "cannot evaluate: '" + n.name +
                        "' is a mathematical constant, not exactly representable"};
                }
                throw std::runtime_error{"cannot evaluate: " + n.print()};
            case Expr<N>::Op::Neg:      return -n.lhs->evaluate();
            case Expr<N>::Op::Add:      return n.lhs->evaluate() + n.rhs->evaluate();
            case Expr<N>::Op::Sub:      return n.lhs->evaluate() - n.rhs->evaluate();
            case Expr<N>::Op::Mul:      return n.lhs->evaluate() * n.rhs->evaluate();
            case Expr<N>::Op::Div:      return n.lhs->evaluate() / n.rhs->evaluate();
            case Expr<N>::Op::Pow: {
                auto b = n.lhs->evaluate();
                auto e = n.rhs->evaluate();
                if constexpr (std::same_as<N, int> || std::same_as<N, Rational>) {
                    auto ei = static_cast<int>(e);
                    if (e != static_cast<N>(ei) || ei < 0 || ei > 100)
                        throw std::runtime_error{"evaluate: exponent must be a non-negative integer"};
                    N r = N{1};
                    for (int i = 0; i < ei; ++i) {
                        if constexpr (std::same_as<N, int>) {
                            if (b != 0 && r > std::numeric_limits<int>::max() / b)
                                throw std::runtime_error{"evaluate: integer overflow in Pow"};
                        }
                        r = r * b;
                    }
                    return r;
                } else {
                    return static_cast<N>(std::pow(static_cast<double>(b), static_cast<double>(e)));
                }
            }
            case Expr<N>::Op::Apply: {
                if (n.args.size() != 1)
                    throw std::runtime_error{"evaluate: unsupported arity for " + n.name};
                auto a = n.args[0]->evaluate();
                if (n.name == "fact") {
                    auto ni = static_cast<int>(a);
                    if (a != static_cast<N>(ni) || ni < 0)
                        throw std::runtime_error{"evaluate: factorial requires non-negative integer"};
                    N r = N{1};
                    for (int i = 2; i <= ni; ++i) r = r * static_cast<N>(i);
                    return r;
                }
                if (n.name == "sqrt") {
                    if constexpr (std::same_as<N, int>) {
                        auto ni = static_cast<int>(a);
                        int r = static_cast<int>(std::sqrt(static_cast<double>(ni)));
                        while (r * r < ni) ++r;
                        while (r > 0 && r * r > ni) --r;
                        if (r * r != ni)
                            throw std::runtime_error{"evaluate: sqrt of non-perfect-square int"};
                        return r;
                    } else if constexpr (std::same_as<N, Rational>) {
                        if (a < Rational{0})
                            throw std::runtime_error{"evaluate: sqrt of negative"};
                        auto num = a.numerator();
                        auto den = a.denominator();
                        auto isqrt = [](std::int64_t x) -> std::optional<std::int64_t> {
                            std::int64_t r = static_cast<std::int64_t>(std::sqrt(static_cast<double>(x)));
                            while (r * r < x) ++r;
                            while (r > 0 && r * r > x) --r;
                            if (r * r == x) return r;
                            return std::nullopt;
                        };
                        auto sn = isqrt(num);
                        auto sd = isqrt(den);
                        if (!sn || !sd)
                            throw std::runtime_error{"evaluate: sqrt of non-perfect-square Rational"};
                        return Rational{*sn, *sd};
                    } else {
                        if (a < N{0})
                            throw std::runtime_error{"evaluate: sqrt of negative"};
                        return static_cast<N>(std::sqrt(static_cast<double>(a)));
                    }
                }
                if (n.name == "abs") return a < N{0} ? -a : a;
                if (n.name == "sign")
                    return a < N{0} ? N{-1} : (a == N{0} ? N{0} : N{1});
                if (n.name == "floor" || n.name == "ceil") {
                    if constexpr (std::is_floating_point_v<N>)
                        return n.name == "floor"
                            ? static_cast<N>(std::floor(static_cast<double>(a)))
                            : static_cast<N>(std::ceil(static_cast<double>(a)));
                    else if constexpr (std::same_as<N, Rational>) {
                        if (a.denominator() != 1)
                            throw std::runtime_error{
                                "evaluate: " + n.name + " of non-integer"};
                        return a;
                    } else {
                        return a;   // int: integral by construction
                    }
                }
                if constexpr (std::is_floating_point_v<N>) {
                    if (n.name == "sin")  return static_cast<N>(std::sin(static_cast<double>(a)));
                    if (n.name == "cos")  return static_cast<N>(std::cos(static_cast<double>(a)));
                    if (n.name == "tan")  return static_cast<N>(std::tan(static_cast<double>(a)));
                    if (n.name == "exp")  return static_cast<N>(std::exp(static_cast<double>(a)));
                    if (n.name == "log") {
                        if (a <= N{0})
                            throw std::runtime_error{"evaluate: log of non-positive"};
                        return static_cast<N>(std::log(static_cast<double>(a)));
                    }
                    if (n.name == "asin") {
                        if (a < N{-1} || a > N{1})
                            throw std::runtime_error{"evaluate: asin out of domain"};
                        return static_cast<N>(std::asin(static_cast<double>(a)));
                    }
                    if (n.name == "acos") {
                        if (a < N{-1} || a > N{1})
                            throw std::runtime_error{"evaluate: acos out of domain"};
                        return static_cast<N>(std::acos(static_cast<double>(a)));
                    }
                    if (n.name == "atan") return static_cast<N>(std::atan(static_cast<double>(a)));
                    if (n.name == "sinh") return static_cast<N>(std::sinh(static_cast<double>(a)));
                    if (n.name == "cosh") return static_cast<N>(std::cosh(static_cast<double>(a)));
                    if (n.name == "tanh") return static_cast<N>(std::tanh(static_cast<double>(a)));
                }
                throw std::runtime_error{
                    "evaluate: unknown function '" + n.name +
                    "'" + (std::is_floating_point_v<N> ? "" : " (not exactly representable)")};
            }
        }
        throw std::runtime_error{"cannot evaluate: " + n.print()};
}

} // namespace detail
} // namespace algebra
