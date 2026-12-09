// ── Definitions for <algebra/derivative_detail.hpp> (compiled once, not per TU)───────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/derivative/derivative_detail.hpp>

#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace algebra::detail::derivative {

auto apply_outer_derivative(std::string_view name, UExpr inner_copy, std::string* err)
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
    } else if (name == "sec") {
        // d/dx sec(u) = sec(u)*tan(u)*u'  (stage-9 kernel registration)
        std::vector<UExpr> a1;
        a1.push_back(inner_copy->clone());
        std::vector<UExpr> a2;
        a2.push_back(std::move(inner_copy));
        outer_deriv = E::mul(E::apply("sec", std::move(a1)), E::apply("tan", std::move(a2)));
    } else if (name == "csc") {
        // d/dx csc(u) = -csc(u)*cot(u)*u'
        std::vector<UExpr> a1;
        a1.push_back(inner_copy->clone());
        std::vector<UExpr> a2;
        a2.push_back(std::move(inner_copy));
        outer_deriv =
            E::neg(E::mul(E::apply("csc", std::move(a1)), E::apply("cot", std::move(a2))));
    } else if (name == "cot") {
        // d/dx cot(u) = -u'/sin(u)^2  (mirrors tan -> 1/cos(u)^2)
        std::vector<UExpr> a;
        a.push_back(std::move(inner_copy));
        auto s = E::apply("sin", std::move(a));
        auto s2 = E::pow(std::move(s), E::number_int(2));
        outer_deriv = E::neg(E::div(E::number_int(1), std::move(s2)));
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
    } else if (name == "acot") {
        // d/dx acot(u) = -u'/(1+u^2) — the mirror of atan with the sign flip.
        auto u2 = E::pow(std::move(inner_copy), E::number_int(2));
        auto one_plus_u2 = E::add(E::number_int(1), std::move(u2));
        outer_deriv = E::neg(E::div(E::number_int(1), std::move(one_plus_u2)));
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
    } else if (name == "asinh") {
        auto u2 = E::pow(std::move(inner_copy), E::number_int(2));
        auto one_plus_u2 = E::add(E::number_int(1), std::move(u2));
        std::vector<UExpr> a;
        a.push_back(std::move(one_plus_u2));
        outer_deriv = E::div(E::number_int(1), E::apply("sqrt", std::move(a)));
    } else if (name == "acosh") {
        auto u2 = E::pow(std::move(inner_copy), E::number_int(2));
        auto u2_minus_one = E::sub(std::move(u2), E::number_int(1));
        std::vector<UExpr> a;
        a.push_back(std::move(u2_minus_one));
        outer_deriv = E::div(E::number_int(1), E::apply("sqrt", std::move(a)));
    } else if (name == "atanh") {
        auto u2 = E::pow(std::move(inner_copy), E::number_int(2));
        auto one_minus_u2 = E::sub(E::number_int(1), std::move(u2));
        outer_deriv = E::div(E::number_int(1), std::move(one_minus_u2));
    } else if (name == "abs") {
        std::vector<UExpr> a;
        a.push_back(std::move(inner_copy));
        outer_deriv = E::apply("sign", std::move(a));
    } else if (name == "floor" || name == "ceil") {
        if (inner_copy->op == E::Op::Number)
            return std::nullopt; // constant ⇒ derivative 0
        if (err)
            *err = "derivative: " + std::string{name} + "() is not differentiable at integers";
        return std::nullopt;
    } else if (name == "fact") {
        // d/dx fact(f(x)) requires the Gamma/digamma function.
        // If f is constant, the derivative is 0.
        if (inner_copy->op == E::Op::Number)
            return std::nullopt; // constant ⇒ derivative 0
        if (err)
            *err = "derivative: fact() of non-constant requires Gamma function";
        return std::nullopt;
    } else {
        if (err)
            *err = "derivative: unknown function '" + std::string{name} + "'";
        return std::nullopt;
    }
    return outer_deriv;
}
} // namespace algebra::detail::derivative
