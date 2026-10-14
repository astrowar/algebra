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
//   - Constant folding: both operands numeric (kind-promoting: Int/Int → Int
//     when exact else Rational, anything with a Real operand → Real)
//   - x * x → x^2  (like-variable combining in Mul)
//   - Add: flatten, combine like terms, sort by degree (descending),
//          then the Pythagorean identity sin(u)^2 + cos(u)^2 → 1
//   - Apply: constant-fold fact(n) and sqrt(n), sqrt(u^2) → abs(u), and the
//            single-argument elementary rules (zero/±1/pi-multiple values,
//            log/exp inverses, odd/even symmetry, abs rules)

#include <algebra/canonicalize_detail.hpp>
#include <algebra/expr.hpp>
#include <algebra/rewrite_common.hpp>
#include <algebra/simplify_detail.hpp>

namespace algebra {

inline auto simplify(std::unique_ptr<Expr> e) -> std::unique_ptr<Expr> {
    using E = Expr;
    using NV = NumValue;

    // ── Core rewrite (bottom-up, per-operator dispatch) ───────────────────────
    auto rec = [&](auto&& self, std::unique_ptr<E> node) -> std::unique_ptr<E> {
        if (node->op == E::Op::Number || node->op == E::Op::Variable)
            return node;

        // Neg
        if (node->op == E::Op::Neg) {
            node->lhs = self(self, std::move(node->lhs));
            if (detail::simplify::is_double_neg(*node->lhs))
                return std::move(node->lhs->lhs);
            if (node->lhs->op == E::Op::Number)
                return E::number(-node->lhs->num);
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
                        auto ni = arg->num.as_int();
                        if (ni && *ni >= 0 && *ni <= 20) {
                            NV r{std::int64_t{1}};
                            for (std::int64_t i = 2; i <= *ni; ++i)
                                r = r * NV{i};
                            return E::number(r);
                        }
                    }
                    return node;
                }
                if (node->name == "sqrt") {
                    if (arg->op == E::Op::Number) {
                        auto folded = detail::simplify::sqrt_fold(arg->num);
                        if (folded) return E::number(*folded);
                    }
                    // sqrt(u^2) → abs(u)   (SF-09; u^2 ≥ 0, defined everywhere)
                    if (arg->op == E::Op::Pow && arg->rhs->op == E::Op::Number
                        && arg->rhs->num == NV{std::int64_t{2}}) {
                        std::vector<std::unique_ptr<E>> a;
                        a.push_back(std::move(arg->lhs));
                        return E::apply("abs", std::move(a));
                    }
                    return node;
                }
                if (auto folded = detail::simplify::fold_elementary(*node, *arg))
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
                if (detail::simplify::is_identity(true, *node->lhs)) return std::move(node->rhs);
                if (detail::simplify::is_identity(true, *node->rhs)) return std::move(node->lhs);
                break;
            case E::Op::Sub:
                if (node->rhs->is_zero()) return std::move(node->lhs);
                if (node->lhs->is_zero()) return E::neg(std::move(node->rhs));
                break;
            case E::Op::Mul:
                if (node->lhs->is_zero() || node->rhs->is_zero()) {
                    // 0*e → 0 erases the domain of e; only fold when e is
                    // division-free (E3-05: 0*(1/x) must stay intact).
                    const auto& nonzero = node->lhs->is_zero()
                        ? *node->rhs : *node->lhs;
                    if (!detail::canonicalize::has_division(nonzero))
                        return E::number(NV{std::int64_t{0}});
                }
                if (detail::simplify::is_identity(false, *node->lhs)) return std::move(node->rhs);
                if (detail::simplify::is_identity(false, *node->rhs)) return std::move(node->lhs);
                if (node->lhs->is_neg_one()) return E::neg(std::move(node->rhs));
                if (node->rhs->is_neg_one()) return E::neg(std::move(node->lhs));
                break;
            case E::Op::Div:
                if (node->rhs->is_one()) return std::move(node->lhs);
                break;
            case E::Op::Pow:
                if (node->rhs->is_zero()) return E::number(NV{std::int64_t{1}});
                if (node->rhs->is_one()) return std::move(node->lhs);
                if (node->lhs->is_one()) return E::number(NV{std::int64_t{1}});
                if (node->lhs->is_zero()) return E::number(NV{std::int64_t{0}});
                // Pow(Neg(u), n) → Pow(u, n) if n even, Neg(Pow(u, n)) if n odd.
                if (node->lhs->op == E::Op::Neg && node->rhs->op == E::Op::Number) {
                    auto ni = node->rhs->num.as_int();
                    if (ni && *ni > 0) {
                        auto base = std::move(node->lhs->lhs);
                        if (*ni % 2 == 0)
                            return E::pow(std::move(base), std::move(node->rhs));
                        return E::neg(E::pow(std::move(base), std::move(node->rhs)));
                    }
                }
                break;
            default: break;
        }

        // ── Constant folding ──────────────────────────────────────────────────
        if (node->lhs->op == E::Op::Number && node->rhs && node->rhs->op == E::Op::Number) {
            auto a = node->lhs->num;
            auto b = node->rhs->num;
            switch (node->op) {
                case E::Op::Add: return E::number(a + b);
                case E::Op::Sub: return E::number(a - b);
                case E::Op::Mul: return E::number(a * b);
                case E::Op::Div:
                    if (b != NV{std::int64_t{0}}) return E::number(a / b);
                    break;
                case E::Op::Pow: {
                    auto bi = b.as_int();
                    if (bi && *bi >= 0) {
                        if (a.is_real()) {
                            double r = 1.0;
                            for (int i = 0; i < *bi; ++i) r *= a.d;
                            return E::number(NV{r});
                        }
                        if (a.is_rational()) {
                            NV r{Rational{1}};
                            for (int i = 0; i < *bi; ++i) r = r * a;
                            return E::number(r);
                        }
                        NV r{std::int64_t{1}};
                        for (int i = 0; i < *bi; ++i) {
                            if (detail::expr::mul_overflow(r.i, a.i))
                                throw std::runtime_error{"simplify: integer overflow in Pow"};
                            r = r * a;
                        }
                        return E::number(r);
                    }
                    break;
                }
                default: break;
            }
        }

        // ── a / a → 1 (structural match; numeric/numeric folded above) ─────
        if (node->op == E::Op::Div
            && !(node->lhs->op == E::Op::Number && node->rhs->op == E::Op::Number)
            && detail::simplify::skey(*node->lhs) == detail::simplify::skey(*node->rhs)
            && !detail::canonicalize::has_division(*node->lhs))
            return E::number(NV{std::int64_t{1}});

        // ── Combine like variables in Mul ────────────────────────────────────
        if (node->op == E::Op::Mul) {
            if (auto combined = detail::simplify::combine_mul_terms(*node->lhs, *node->rhs))
                return std::move(*combined);
        }

        // ── Convert Sub to Add(Neg) for uniform flattening ────────────────────
        if (node->op == E::Op::Sub) {
            node = E::add(std::move(node->lhs), E::neg(std::move(node->rhs)));
        }

        // ── Add: flatten, combine, sort, Pythagorean identity, fraction
        //    merge (a/d + b/d → (a+b)/d), then re-enter so the fresh
        //    numerator (and any a/a it creates) gets its own pass ─────────────
        if (node->op == E::Op::Add) {
            node = detail::simplify::pythagorean_fold(
                detail::simplify::combine_add_terms(std::move(node)));
            auto [merged, did_merge] =
                detail::simplify::merge_fractions(std::move(node));
            if (did_merge)
                return self(self, std::move(merged));
            return std::move(merged);
        }

        return node;
    };

    return rec(rec, std::move(e));
}

} // namespace algebra
