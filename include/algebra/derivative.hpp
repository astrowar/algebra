#pragma once
#include <algebra/expr.hpp>
#include <algebra/derivative_detail.hpp>
#include <algebra/manipulation.hpp>

#include <stdexcept>
#include <string_view>

namespace algebra {

// ── Symbolic differentiation ───────────────────────────────────────────────────
// Computes d/d`var` of the expression tree, then simplifies the result.
//
// Rules:
//   Number                → 0
//   Variable              → 1 (if == var), else 0
//   Neg(f)                → -f'
//   f + g                 → f' + g'
//   f - g                 → f' - g'
//   f * g                 → f' * g + f * g'          (product rule)
//   f / g                 → (f' * g - f * g') / g^2  (quotient rule)
//   f^n (n constant)      → n * f^(n-1) * f'         (power rule)
//   sin(f)                → cos(f) * f'              (chain rule)
//   cos(f)                → -sin(f) * f'
//   tan(f)                → f' / cos(f)^2
//   asin(f)               → f' / sqrt(1 - f^2)
//   acos(f)               → -f' / sqrt(1 - f^2)
//   atan(f)               → f' / (1 + f^2)
//   sinh(f)               → cosh(f) * f'
//   cosh(f)               → sinh(f) * f'
//   tanh(f)               → f' / cosh(f)^2
//   exp(f)                → exp(f) * f'
//   log(f)                → f' / f
//   sqrt(f)               → f' / (2 * sqrt(f))
//   abs(f)                → sign(f) * f'
//   floor(f), ceil(f)     → not differentiable (throw for non-constant)
//   pi, e                 → 0  (reserved mathematical constants)

[[nodiscard]] inline auto derivative(std::unique_ptr<Expr> e, std::string_view var)
    -> std::unique_ptr<Expr> {
    using E = Expr;

    auto rec = [&](auto&& self, std::unique_ptr<E> node) -> std::unique_ptr<E> {
        switch (node->op) {
            case E::Op::Number:
                return E::number_int(0);

            case E::Op::Variable:
                if (is_math_constant(node->name))
                    return E::number_int(0);
                return E::number_int(node->name == var ? 1 : 0);

            case E::Op::Neg:
                return E::neg(self(self, std::move(node->lhs)));

            case E::Op::Add: {
                auto l = self(self, std::move(node->lhs));
                auto r = self(self, std::move(node->rhs));
                return E::add(std::move(l), std::move(r));
            }

            case E::Op::Sub: {
                auto l = self(self, std::move(node->lhs));
                auto r = self(self, std::move(node->rhs));
                return E::sub(std::move(l), std::move(r));
            }

            case E::Op::Mul: {
                // f * g → f' * g + f * g'
                auto f_for_g  = node->lhs->clone();
                auto g_for_f  = node->rhs->clone();
                auto fp = self(self, std::move(node->lhs));
                auto gp = self(self, std::move(node->rhs));
                auto t1 = E::mul(std::move(fp), std::move(g_for_f));
                auto t2 = E::mul(std::move(f_for_g), std::move(gp));
                return E::add(std::move(t1), std::move(t2));
            }

            case E::Op::Div: {
                // f / g → (f' * g - f * g') / g^2
                auto f_for_gp  = node->lhs->clone();
                auto g_for_fp  = node->rhs->clone();
                auto g_for_den = node->rhs->clone();
                auto fp = self(self, std::move(node->lhs));
                auto gp = self(self, std::move(node->rhs));
                auto num1 = E::mul(std::move(fp), std::move(g_for_fp));
                auto num2 = E::mul(std::move(f_for_gp), std::move(gp));
                auto num  = E::sub(std::move(num1), std::move(num2));
                auto den  = E::pow(std::move(g_for_den), E::number_int(2));
                return E::div(std::move(num), std::move(den));
            }

            case E::Op::Pow: {
                // f^n with n constant → n * f^(n-1) * f'
                if (node->rhs->op == E::Op::Number) {
                    const auto& n = node->rhs->num;
                    auto f_for_pow = node->lhs->clone();
                    auto fp = self(self, std::move(node->lhs));
                    std::unique_ptr<E> pow_part;
                    if (n == NumValue{std::int64_t{1}}) {
                        pow_part = E::number_int(1);
                    } else {
                        pow_part = E::pow(std::move(f_for_pow), E::number(n - NumValue{std::int64_t{1}}));
                    }
                    auto t = E::mul(std::move(pow_part), std::move(fp));
                    return E::mul(E::number(n), std::move(t));
                }

                // General: f^g → f^g * (g' * log(f) + g * f'/f)
                auto f_for_log = node->lhs->clone();
                auto f_for_pow = node->lhs->clone();
                auto f_for_div = node->lhs->clone();
                auto g_for_mul = node->rhs->clone();
                auto g_for_pow = node->rhs->clone();

                auto fp = self(self, std::move(node->lhs));
                auto gp = self(self, std::move(node->rhs));

                // g' * log(f)
                std::vector<std::unique_ptr<E>> log_args;
                log_args.push_back(std::move(f_for_log));
                auto log_f = E::apply("log", std::move(log_args));
                auto term1 = E::mul(std::move(gp), std::move(log_f));

                // g * f'/f
                auto f_div_f = E::div(std::move(fp), std::move(f_for_div));
                auto term2 = E::mul(std::move(g_for_mul), std::move(f_div_f));

                // g' * log(f) + g * f'/f
                auto inner = E::add(std::move(term1), std::move(term2));

                // f^g * inner
                auto pow_result = E::pow(std::move(f_for_pow), std::move(g_for_pow));
                return E::mul(std::move(pow_result), std::move(inner));
            }

            case E::Op::Apply: {
                // Chain rule: F(f(x)) → F'(f(x)) * f'(x)
                if (node->args.size() != 1)
                    throw std::runtime_error{"derivative: only single-arg functions supported"};

                // Clone inner before it's consumed by the derivative computation
                auto inner_copy = node->args[0]->clone();
                auto inner_deriv = self(self, std::move(node->args[0]));

                // F'(inner); nullopt ⇒ constant application ⇒ derivative 0.
                auto outer_deriv = detail::derivative::apply_outer_derivative(
                    node->name, std::move(inner_copy));
                if (!outer_deriv)
                    return E::number_int(0);
                return E::mul(std::move(*outer_deriv), std::move(inner_deriv));
            }

            default:
                throw std::runtime_error{"derivative: unsupported node"};
        }
    };

    auto result = rec(rec, std::move(e));
    return simplify(std::move(result));
}

} // namespace algebra
