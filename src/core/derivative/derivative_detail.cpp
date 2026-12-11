// ── Definitions for <algebra/derivative_detail.hpp> (compiled once, not per TU)───────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include "core/derivative/derivative_detail.hpp"

#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
#include <algebra/funclib/funclib.hpp>

namespace algebra::detail::derivative {
namespace fl = algebra::funclib;


auto apply_outer_derivative(std::string_view name, UExpr inner_copy, std::string* err)
    -> std::optional<UExpr> {
    using E = Expr;
    UExpr outer_deriv;
    if (fl::kind_of(name) == fl::Kind::Sin) {
        std::vector<UExpr> a;
        a.push_back(std::move(inner_copy));
        outer_deriv = E::apply(fl::name_of(fl::Kind::Cos), std::move(a));
    } else if (fl::kind_of(name) == fl::Kind::Cos) {
        std::vector<UExpr> a;
        a.push_back(std::move(inner_copy));
        outer_deriv = E::neg(E::apply(fl::name_of(fl::Kind::Sin), std::move(a)));
    } else if (fl::kind_of(name) == fl::Kind::Exp) {
        std::vector<UExpr> a;
        a.push_back(std::move(inner_copy));
        outer_deriv = E::apply(fl::name_of(fl::Kind::Exp), std::move(a));
    } else if (fl::kind_of(name) == fl::Kind::Log) {
        outer_deriv = E::div(E::number_int(1), std::move(inner_copy));
    } else if (fl::kind_of(name) == fl::Kind::Sqrt) {
        std::vector<UExpr> a;
        a.push_back(std::move(inner_copy));
        auto s = E::apply(fl::name_of(fl::Kind::Sqrt), std::move(a));
        auto two_s = E::mul(E::number_int(2), std::move(s));
        outer_deriv = E::div(E::number_int(1), std::move(two_s));
    } else if (fl::kind_of(name) == fl::Kind::Tan) {
        std::vector<UExpr> a;
        a.push_back(std::move(inner_copy));
        auto c = E::apply(fl::name_of(fl::Kind::Cos), std::move(a));
        auto c2 = E::pow(std::move(c), E::number_int(2));
        outer_deriv = E::div(E::number_int(1), std::move(c2));
    } else if (fl::kind_of(name) == fl::Kind::Sec) {
        // d/dx sec(u) = sec(u)*tan(u)*u'  (stage-9 kernel registration)
        std::vector<UExpr> a1;
        a1.push_back(inner_copy->clone());
        std::vector<UExpr> a2;
        a2.push_back(std::move(inner_copy));
        outer_deriv = E::mul(E::apply(fl::name_of(fl::Kind::Sec), std::move(a1)), E::apply(fl::name_of(fl::Kind::Tan), std::move(a2)));
    } else if (fl::kind_of(name) == fl::Kind::Csc) {
        // d/dx csc(u) = -csc(u)*cot(u)*u'
        std::vector<UExpr> a1;
        a1.push_back(inner_copy->clone());
        std::vector<UExpr> a2;
        a2.push_back(std::move(inner_copy));
        outer_deriv =
            E::neg(E::mul(E::apply(fl::name_of(fl::Kind::Csc), std::move(a1)), E::apply(fl::name_of(fl::Kind::Cot), std::move(a2))));
    } else if (fl::kind_of(name) == fl::Kind::Cot) {
        // d/dx cot(u) = -u'/sin(u)^2  (mirrors tan -> 1/cos(u)^2)
        std::vector<UExpr> a;
        a.push_back(std::move(inner_copy));
        auto s = E::apply(fl::name_of(fl::Kind::Sin), std::move(a));
        auto s2 = E::pow(std::move(s), E::number_int(2));
        outer_deriv = E::neg(E::div(E::number_int(1), std::move(s2)));
    } else if (fl::kind_of(name) == fl::Kind::Asin || fl::kind_of(name) == fl::Kind::Acos) {
        auto u2 = E::pow(inner_copy->clone(), E::number_int(2));
        auto one_minus_u2 = E::sub(E::number_int(1), std::move(u2));
        std::vector<UExpr> a;
        a.push_back(std::move(one_minus_u2));
        outer_deriv = E::div(E::number_int(1), E::apply(fl::name_of(fl::Kind::Sqrt), std::move(a)));
        if (fl::kind_of(name) == fl::Kind::Acos)
            outer_deriv = E::neg(std::move(outer_deriv));
    } else if (fl::kind_of(name) == fl::Kind::Atan) {
        auto u2 = E::pow(std::move(inner_copy), E::number_int(2));
        auto one_plus_u2 = E::add(E::number_int(1), std::move(u2));
        outer_deriv = E::div(E::number_int(1), std::move(one_plus_u2));
    } else if (name == "acot") {
        // d/dx acot(u) = -u'/(1+u^2) — the mirror of atan with the sign flip.
        auto u2 = E::pow(std::move(inner_copy), E::number_int(2));
        auto one_plus_u2 = E::add(E::number_int(1), std::move(u2));
        outer_deriv = E::neg(E::div(E::number_int(1), std::move(one_plus_u2)));
    } else if (fl::kind_of(name) == fl::Kind::Sinh) {
        std::vector<UExpr> a;
        a.push_back(std::move(inner_copy));
        outer_deriv = E::apply(fl::name_of(fl::Kind::Cosh), std::move(a));
    } else if (fl::kind_of(name) == fl::Kind::Cosh) {
        std::vector<UExpr> a;
        a.push_back(std::move(inner_copy));
        outer_deriv = E::apply(fl::name_of(fl::Kind::Sinh), std::move(a));
    } else if (fl::kind_of(name) == fl::Kind::Tanh) {
        std::vector<UExpr> a;
        a.push_back(std::move(inner_copy));
        auto c = E::apply(fl::name_of(fl::Kind::Cosh), std::move(a));
        auto c2 = E::pow(std::move(c), E::number_int(2));
        outer_deriv = E::div(E::number_int(1), std::move(c2));
    } else if (fl::kind_of(name) == fl::Kind::Asinh) {
        auto u2 = E::pow(std::move(inner_copy), E::number_int(2));
        auto one_plus_u2 = E::add(E::number_int(1), std::move(u2));
        std::vector<UExpr> a;
        a.push_back(std::move(one_plus_u2));
        outer_deriv = E::div(E::number_int(1), E::apply(fl::name_of(fl::Kind::Sqrt), std::move(a)));
    } else if (fl::kind_of(name) == fl::Kind::Acosh) {
        auto u2 = E::pow(std::move(inner_copy), E::number_int(2));
        auto u2_minus_one = E::sub(std::move(u2), E::number_int(1));
        std::vector<UExpr> a;
        a.push_back(std::move(u2_minus_one));
        outer_deriv = E::div(E::number_int(1), E::apply(fl::name_of(fl::Kind::Sqrt), std::move(a)));
    } else if (fl::kind_of(name) == fl::Kind::Atanh) {
        auto u2 = E::pow(std::move(inner_copy), E::number_int(2));
        auto one_minus_u2 = E::sub(E::number_int(1), std::move(u2));
        outer_deriv = E::div(E::number_int(1), std::move(one_minus_u2));
    } else if (fl::kind_of(name) == fl::Kind::Abs) {
        std::vector<UExpr> a;
        a.push_back(std::move(inner_copy));
        outer_deriv = E::apply(fl::name_of(fl::Kind::Sign), std::move(a));
    } else if (const auto k = fl::kind_of(name);
               k == fl::Kind::Floor || k == fl::Kind::Ceil) {
        if (inner_copy->op == E::Op::Number)
            return std::nullopt; // constant ⇒ derivative 0
        if (err)
            *err = "derivative: " + std::string{name} + "() is not differentiable at integers";
        return std::nullopt;
    } else if (fl::kind_of(name) == fl::Kind::Fact) {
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
