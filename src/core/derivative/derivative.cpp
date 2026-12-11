// ── Definitions for <algebra/derivative.hpp> (compiled once, not per TU)──────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include "core/derivative/derivative_detail.hpp"
#include <algebra/derivative/derivative.hpp>
#include <algebra/simplify/simplify.hpp>

#include <optional>
#include <string>
#include <string_view>
#include <algebra/funclib/funclib.hpp>

namespace algebra {
namespace fl = algebra::funclib;


auto derivative(UExpr e, std::string_view var,
               std::string* err)
    -> UExpr {
    // The pass recurses per level; a deeper input is an unusable request, and
    // derivative reports it through *err (never throws) instead of a fault.
    if (expr_too_deep(e)) {
        if (err) *err = "derivative: expression nesting exceeds the transform depth limit ("
            + std::to_string(kMaxTransformDepth) + ")";
        return nullptr;
    }
    using E = Expr;

    bool failed = false;
    std::string error;
    auto fail = [&](std::string m) { if (!failed) { failed = true; error = std::move(m); } };

    auto rec = [&](auto&& self, UExpr node) -> std::optional<UExpr> {
        switch (node->op) {
            case E::Op::Number:
                return E::number_int(0);

            case E::Op::Variable:
                if (is_math_constant(node->name()))
                    return E::number_int(0);
                return E::number_int(name_eq(node->name(), var) ? 1 : 0);

            case E::Op::Neg: {
                auto l = self(self, std::move(node->lhs));
                if (!l) return std::nullopt;
                return E::neg(std::move(*l));
            }

            case E::Op::Add: {
                auto l = self(self, std::move(node->lhs));
                if (!l) return std::nullopt;
                auto r = self(self, std::move(node->rhs));
                if (!r) return std::nullopt;
                return E::add(std::move(*l), std::move(*r));
            }

            case E::Op::Sub: {
                auto l = self(self, std::move(node->lhs));
                if (!l) return std::nullopt;
                auto r = self(self, std::move(node->rhs));
                if (!r) return std::nullopt;
                return E::sub(std::move(*l), std::move(*r));
            }

            case E::Op::Mul: {
                // f * g → f' * g + f * g'
                auto f_for_g  = node->lhs->clone();
                auto g_for_f  = node->rhs->clone();
                auto fp = self(self, std::move(node->lhs));
                if (!fp) return std::nullopt;
                auto gp = self(self, std::move(node->rhs));
                if (!gp) return std::nullopt;
                auto t1 = E::mul(std::move(*fp), std::move(g_for_f));
                auto t2 = E::mul(std::move(f_for_g), std::move(*gp));
                return E::add(std::move(t1), std::move(t2));
            }

            case E::Op::Div: {
                // f / g → (f' * g - f * g') / g^2
                auto f_for_gp  = node->lhs->clone();
                auto g_for_fp  = node->rhs->clone();
                auto g_for_den = node->rhs->clone();
                auto fp = self(self, std::move(node->lhs));
                if (!fp) return std::nullopt;
                auto gp = self(self, std::move(node->rhs));
                if (!gp) return std::nullopt;
                auto num1 = E::mul(std::move(*fp), std::move(g_for_fp));
                auto num2 = E::mul(std::move(f_for_gp), std::move(*gp));
                auto num  = E::sub(std::move(num1), std::move(num2));
                auto den  = E::pow(std::move(g_for_den), E::number_int(2));
                return E::div(std::move(num), std::move(den));
            }

            case E::Op::Pow: {
                // f^n with n constant → n * f^(n-1) * f'
                if (node->rhs->op == E::Op::Number) {
                    const auto& n = node->rhs->num();
                    auto f_for_pow = node->lhs->clone();
                    auto fp = self(self, std::move(node->lhs));
                    if (!fp) return std::nullopt;
                    UExpr pow_part;
                    if (n == NumValue{std::int64_t{1}}) {
                        pow_part = E::number_int(1);
                    } else {
                        pow_part = E::pow(std::move(f_for_pow), E::number(n - NumValue{std::int64_t{1}}));
                    }
                    auto t = E::mul(std::move(pow_part), std::move(*fp));
                    return E::mul(E::number(n), std::move(t));
                }

                // General: f^g → f^g * (g' * log(f) + g * f'/f)
                auto f_for_log = node->lhs->clone();
                auto f_for_pow = node->lhs->clone();
                auto f_for_div = node->lhs->clone();
                auto g_for_mul = node->rhs->clone();
                auto g_for_pow = node->rhs->clone();

                auto fp = self(self, std::move(node->lhs));
                if (!fp) return std::nullopt;
                auto gp = self(self, std::move(node->rhs));
                if (!gp) return std::nullopt;

                // g' * log(f)
                std::vector<UExpr> log_args;
                log_args.push_back(std::move(f_for_log));
                auto log_f = E::apply(fl::name_of(fl::Kind::Log), std::move(log_args));
                auto term1 = E::mul(std::move(*gp), std::move(log_f));

                // g * f'/f
                auto f_div_f = E::div(std::move(*fp), std::move(f_for_div));
                auto term2 = E::mul(std::move(g_for_mul), std::move(f_div_f));

                // g' * log(f) + g * f'/f
                auto inner = E::add(std::move(term1), std::move(term2));

                // f^g * inner
                auto pow_result = E::pow(std::move(f_for_pow), std::move(g_for_pow));
                return E::mul(std::move(pow_result), std::move(inner));
            }

            case E::Op::Apply: {
                // Chain rule: F(f(x)) → F'(f(x)) * f'(x)
                if (node->args().size() != 1) {
                    fail("derivative: only single-arg functions supported");
                    return std::nullopt;
                }

                // Clone inner before it's consumed by the derivative computation
                auto inner_copy = node->args()[0]->clone();
                auto inner_deriv = self(self, std::move(node->args()[0]));
                if (!inner_deriv) return std::nullopt;

                // F'(inner); nullopt + empty err ⇒ constant application ⇒ 0;
                // nullopt + err ⇒ non-differentiable / unknown (reported up).
                std::string aerr;
                auto outer_deriv = detail::derivative::apply_outer_derivative(
                    node->name(), std::move(inner_copy), &aerr);
                if (!outer_deriv) {
                    if (!aerr.empty()) { fail(std::move(aerr)); return std::nullopt; }
                    return E::number_int(0);
                }
                return E::mul(std::move(*outer_deriv), std::move(*inner_deriv));
            }

            default:
                fail("derivative: unsupported node");
                return std::nullopt;
        }
    };

    auto result = rec(rec, std::move(e));
    if (!result) {
        if (err) *err = error;
        return nullptr;
    }
    return simplify(std::move(*result));
}
}  // namespace algebra
