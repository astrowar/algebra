#pragma once
// ── Symbolic differentiation — outer-derivative table (internal) ─────────────
// apply_outer_derivative: F'(u) for the registered single-argument functions
// (the chain-rule table in derivative.hpp). Returns nullopt when the whole
// application's derivative is exactly 0 (constant argument under floor/ceil/
// fact); throws for non-differentiable or unknown functions.
// Split out of derivative.hpp.
#include <algebra/expr.hpp>

#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace algebra {
namespace detail {
namespace derivative {

[[nodiscard]] inline auto apply_outer_derivative(std::string_view name,
                                                 UExpr inner_copy)
    -> std::optional<UExpr> {
    using E = Expr;
    UExpr outer_deriv;
    if (name == "sin") {
        std::vector<UExpr> a;
        a.push_back(std::move(inner_copy));
        outer_deriv = E::apply("cos", std::move(a));
    } else if (name == "cos") {
        std::vector<UExpr> a;
        a.push_back(std::move(inner_copy));
        outer_deriv = E::neg(E::apply("sin", std::move(a)));
    } else if (name == "exp") {
        std::vector<UExpr> a;
        a.push_back(std::move(inner_copy));
        outer_deriv = E::apply("exp", std::move(a));
    } else if (name == "log") {
        outer_deriv = E::div(E::number_int(1), std::move(inner_copy));
    } else if (name == "sqrt") {
        std::vector<UExpr> a;
        a.push_back(std::move(inner_copy));
        auto s = E::apply("sqrt", std::move(a));
        auto two_s = E::mul(E::number_int(2), std::move(s));
        outer_deriv = E::div(E::number_int(1), std::move(two_s));
    } else if (name == "tan") {
        std::vector<UExpr> a;
        a.push_back(std::move(inner_copy));
        auto c = E::apply("cos", std::move(a));
        auto c2 = E::pow(std::move(c), E::number_int(2));
        outer_deriv = E::div(E::number_int(1), std::move(c2));
    } else if (name == "asin" || name == "acos") {
        auto u2 = E::pow(inner_copy->clone(), E::number_int(2));
        auto one_minus_u2 = E::sub(E::number_int(1), std::move(u2));
        std::vector<UExpr> a;
        a.push_back(std::move(one_minus_u2));
        outer_deriv = E::div(E::number_int(1), E::apply("sqrt", std::move(a)));
        if (name == "acos")
            outer_deriv = E::neg(std::move(outer_deriv));
    } else if (name == "atan") {
        auto u2 = E::pow(std::move(inner_copy), E::number_int(2));
        auto one_plus_u2 = E::add(E::number_int(1), std::move(u2));
        outer_deriv = E::div(E::number_int(1), std::move(one_plus_u2));
    } else if (name == "sinh") {
        std::vector<UExpr> a;
        a.push_back(std::move(inner_copy));
        outer_deriv = E::apply("cosh", std::move(a));
    } else if (name == "cosh") {
        std::vector<UExpr> a;
        a.push_back(std::move(inner_copy));
        outer_deriv = E::apply("sinh", std::move(a));
    } else if (name == "tanh") {
        std::vector<UExpr> a;
        a.push_back(std::move(inner_copy));
        auto c = E::apply("cosh", std::move(a));
        auto c2 = E::pow(std::move(c), E::number_int(2));
        outer_deriv = E::div(E::number_int(1), std::move(c2));
    } else if (name == "abs") {
        std::vector<UExpr> a;
        a.push_back(std::move(inner_copy));
        outer_deriv = E::apply("sign", std::move(a));
    } else if (name == "floor" || name == "ceil") {
        if (inner_copy->op == E::Op::Number)
            return std::nullopt;
        throw std::runtime_error{"derivative: " + std::string{name} +
                                 "() is not differentiable at integers"};
    } else if (name == "fact") {
        // d/dx fact(f(x)) requires the Gamma/digamma function.
        // If f is constant, the derivative is 0.
        if (inner_copy->op == E::Op::Number)
            return std::nullopt;
        throw std::runtime_error{"derivative: fact() of non-constant requires Gamma function"};
    } else {
        throw std::runtime_error{"derivative: unknown function '" + std::string{name} + "'"};
    }
    return outer_deriv;
}

}  // namespace derivative
}  // namespace detail
}  // namespace algebra
