#pragma once
// ── Simplification ─────────────────────────────────────────────────────────────
// simplify(): bottom-up rewrite of an expression using algebraic rules.
//
// The driver (rec) below handles dispatch per operator. The heavier pieces —
// term analysis (degree/key/coefficient), Add-tree flattening, and the two
// "combine like terms" strategies — live in <algebra/simplify_detail.hpp>.
//
//   - Neg: double negation, constant fold
//   - Identities: 0/1 rules for all operators
//   - Constant folding: both operands numeric
//   - x * x → x^2  (like-variable combining in Mul)
//   - Add: flatten, combine like terms, sort by degree (descending),
//          then the Pythagorean identity sin(u)^2 + cos(u)^2 → 1
//   - Apply: constant-fold fact(n) and sqrt(n), sqrt(u^2) → abs(u), and the
//            single-argument elementary rules (zero/±1/pi-multiple values,
//            log/exp inverses, odd/even symmetry, abs rules)

#include <algebra/expr.hpp>
#include <algebra/rewrite_common.hpp>
#include <algebra/simplify_detail.hpp>

namespace algebra {

template <Numeric N>
auto simplify(std::unique_ptr<Expr<N>> e) -> std::unique_ptr<Expr<N>> {
    using E = Expr<N>;

    // ── Core rewrite (bottom-up, per-operator dispatch) ───────────────────────
    auto rec = [&](auto&& self, std::unique_ptr<E> node) -> std::unique_ptr<E> {
        if (node->op == E::Op::Number || node->op == E::Op::Variable)
            return node;

        // Neg
        if (node->op == E::Op::Neg) {
            node->lhs = self(self, std::move(node->lhs));
            if (detail::is_double_neg(*node->lhs))
                return std::move(node->lhs->lhs);
            if (node->lhs->op == E::Op::Number)
                return E::number(-node->lhs->value);
            return node;
        }

        // Apply: single-argument rules (fact/sqrt constant folds,
        // sqrt(u^2) → abs(u), elementary rules), else recurse into args
        if (node->op == E::Op::Apply) {
            if (node->args.size() == 1) {
                auto& arg = node->args[0];
                arg = self(self, std::move(arg));
                if (node->name == "fact") {
                    if (arg->op == E::Op::Number) {
                        auto ni = static_cast<int>(arg->value);
                        if (arg->value == static_cast<N>(ni) && ni >= 0 && ni <= 20) {
                            N r = N{1};
                            for (int i = 2; i <= ni; ++i) r = r * static_cast<N>(i);
                            return E::number(r);
                        }
                    }
                    return node;
                }
                if (node->name == "sqrt") {
                    if (arg->op == E::Op::Number) {
                        auto folded = detail::sqrt_fold(arg->value);
                        if (folded) return E::number(*folded);
                    }
                    // sqrt(u^2) → abs(u)   (SF-09; u^2 ≥ 0, defined everywhere)
                    if (arg->op == E::Op::Pow && arg->rhs->op == E::Op::Number
                        && arg->rhs->value == N{2}) {
                        std::vector<std::unique_ptr<E>> a;
                        a.push_back(std::move(arg->lhs));
                        return E::apply("abs", std::move(a));
                    }
                    return node;
                }
                if (auto folded = detail::fold_elementary(*node, *arg))
                    return std::move(*folded);
            } else {
                for (auto& a : node->args)
                    a = self(self, std::move(a));
            }
            return node;
        }

        // Recurse into children
        node->lhs = self(self, std::move(node->lhs));
        if (node->rhs)
            node->rhs = self(self, std::move(node->rhs));

        // ── Zero / One identities ─────────────────────────────────────────────
        switch (node->op) {
            case E::Op::Add:
                if (detail::is_identity(true, *node->lhs)) return std::move(node->rhs);
                if (detail::is_identity(true, *node->rhs)) return std::move(node->lhs);
                break;
            case E::Op::Sub:
                if (node->rhs->is_number(N{0})) return std::move(node->lhs);
                if (node->lhs->is_number(N{0})) return E::neg(std::move(node->rhs));
                break;
            case E::Op::Mul:
                if (node->lhs->is_number(N{0}) || node->rhs->is_number(N{0}))
                    return E::number(N{0});
                if (detail::is_identity(false, *node->lhs)) return std::move(node->rhs);
                if (detail::is_identity(false, *node->rhs)) return std::move(node->lhs);
                if (node->lhs->is_number(N{-1})) return E::neg(std::move(node->rhs));
                if (node->rhs->is_number(N{-1})) return E::neg(std::move(node->lhs));
                break;
            case E::Op::Div:
                if (node->rhs->is_number(N{1})) return std::move(node->lhs);
                break;
            case E::Op::Pow:
                if (node->rhs->is_number(N{0})) return E::number(N{1});
                if (node->rhs->is_number(N{1})) return std::move(node->lhs);
                if (node->lhs->is_number(N{1})) return E::number(N{1});
                if (node->lhs->is_number(N{0})) return E::number(N{0});
                break;
            default: break;
        }

        // ── Constant folding ──────────────────────────────────────────────────
        if (node->lhs->op == E::Op::Number && node->rhs && node->rhs->op == E::Op::Number) {
            auto a = node->lhs->value;
            auto b = node->rhs->value;
            switch (node->op) {
                case E::Op::Add: return E::number(a + b);
                case E::Op::Sub: return E::number(a - b);
                case E::Op::Mul: return E::number(a * b);
                case E::Op::Div:
                    if (b != N{0}) return E::number(a / b);
                    break;
                case E::Op::Pow: {
                    if (b >= N{0}) {
                        auto bi = static_cast<int>(b);
                        if (static_cast<N>(bi) == b) {
                            N r = N{1};
                            for (int i = 0; i < bi; ++i) r = r * a;
                            return E::number(r);
                        }
                    }
                    break;
                }
                default: break;
            }
        }

        // ── Combine like variables in Mul ────────────────────────────────────
        if (node->op == E::Op::Mul) {
            if (auto combined = detail::combine_mul_terms(*node->lhs, *node->rhs))
                return std::move(*combined);
        }

        // ── Convert Sub to Add(Neg) for uniform flattening ────────────────────
        if (node->op == E::Op::Sub) {
            node = E::add(std::move(node->lhs), E::neg(std::move(node->rhs)));
        }

        // ── Add: flatten, combine, sort, Pythagorean identity ───────────────
        if (node->op == E::Op::Add)
            return detail::pythagorean_fold(detail::combine_add_terms(std::move(node)));

        return node;
    };

    return rec(rec, std::move(e));
}

} // namespace algebra
