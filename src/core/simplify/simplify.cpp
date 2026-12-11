// ── Definitions for <algebra/simplify.hpp> (compiled once, not per TU)────────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/simplify/simplify_combine.hpp>
#include <algebra/simplify/simplify_elementary.hpp>
#include "core/simplify/simplify_detail.hpp"
#include <algebra/simplify/simplify_combine.hpp>
#include <algebra/simplify/simplify_elementary.hpp>
#include "core/simplify/simplify_detail.hpp"
#include "core/canonicalize/canonicalize_detail.hpp"
#include <algebra/simplify/simplify.hpp>
#include <algebra/expr/expr_eval.hpp>
#include "core/expr/expr_shape.hpp"
#include <algebra/elementary/elementary_trig.hpp>
#include <algebra/funclib/funclib.hpp>
#include <algebra/matching/matching.hpp>

#include <optional>

namespace algebra {
namespace fl = algebra::funclib;
namespace {
// Apply-node kind probe: the registry owns the name knowledge (funclib.hpp),
// this module only asks "is this node a Sqrt/Exp/…?".
// Function identity is a SymbolId, not text: one integer compare instead of
// decode + memcmp chain (and instead of funclib's 28-row string scan).
[[nodiscard]] auto is_kind(const Expr& n, fl::Kind k) -> bool {
    return fl::is_call(n, k);
}

// Does this node carry an i-power (i^k with integer k)? Kept out of the walker:
// it was a lambda declared inside one switch arm, which hid a module-level
// predicate at indentation level 12 and re-created its closure type per pass.
[[nodiscard]] auto has_i_power(const Expr& n) -> bool {
    return n.op == Expr::Op::Pow && n.lhs
        && n.lhs->op == Expr::Op::Variable && math_const_of(n.lhs->sym_id()) == MathConst::I
        && n.rhs && n.rhs->op == Expr::Op::Number;
}

// Domain-preserving reciprocal fold for a product: x·(1/x) → 1 only where the
// reciprocal is defined, so folding never enlarges the domain (same policy as the
// x/x → 1 above). Stateless by construction — it reads only its two arguments.
[[nodiscard]] auto reciprocal_pair(const Expr& a, const Expr& b) -> std::optional<UExpr> {
    if (b.op == Expr::Op::Div && b.lhs && b.rhs && structurally_equal(*b.rhs, a))
        return std::optional<UExpr>(b.lhs->clone());
    if (a.op == Expr::Op::Div && a.lhs && a.rhs && structurally_equal(*a.rhs, b))
        return std::optional<UExpr>(a.lhs->clone());
    return std::nullopt;
}
} // namespace


auto simplify(UExpr e) -> UExpr {
    // Refusal, not a crash: the pass below recurses one frame per level, so a
    // tree deeper than kMaxTransformDepth is left alone (see Expr::too_deep).
    if (expr_too_deep(e)) return e;
    // Refusal, not a crash: the pass below recurses one frame per level, so a
    // tree deeper than kMaxTransformDepth is left alone (see Expr::too_deep).
    using E = Expr;
    using NV = NumValue;

    // ── Core rewrite (bottom-up, per-operator dispatch) ───────────────────────
    auto rec = [&](auto&& self, UExpr node, bool root = true) -> UExpr {
        if (node->op == E::Op::Number || node->op == E::Op::Variable)
            return node;

        // Neg
        if (node->op == E::Op::Neg) {
            node->lhs = self(self, std::move(node->lhs), false);
            if (detail::simplify::is_double_neg(*node->lhs))
                return std::move(node->lhs->lhs);
            if (node->lhs->op == E::Op::Number)
                return E::number(-node->lhs->num());
            return node;
        }

        // Apply: single-argument rules (fact/sqrt constant folds,
        // sqrt(u^2) → abs(u), elementary rules), else recurse into args
        if (node->op == E::Op::Apply) {
            if (node->args().size() == 1) {
                auto& arg = node->args()[0];
                arg = self(self, std::move(arg), false);
                // "fact"/"abs" are registry kinds; "i"/"pi" are reserved symbols --
                // both reached by IDENTITY here, never by repeating their names.
                if (fl::is_call(*node, fl::Kind::Fact)) {
                    if (arg->op == E::Op::Number) {
                        auto ni = arg->num().as_int();
                        if (ni && *ni >= 0 && *ni <= 20) {
                            NV r{std::int64_t{1}};
                            for (std::int64_t i = 2; i <= *ni; ++i)
                                r = r * NV{i};
                            return E::number(r);
                        }
                    }
                    return node;
                }
                if (fl::kind_of(node->sym_id()) == fl::Kind::Sqrt) {
                    if (arg->op == E::Op::Number) {
                        auto folded = detail::simplify::sqrt_fold(arg->num());
                        if (folded) return E::number(*folded);
                        // Square-factor extraction: sqrt(8) → 2·sqrt(2).
                        if (auto ext = detail::simplify::sqrt_extract(arg->num()))
                            return std::move(*ext);
                    }
                    // sqrt(u^2) → abs(u)   (SF-09; u^2 ≥ 0, defined everywhere)
                    if (arg->op == E::Op::Pow && arg->rhs->op == E::Op::Number
                        && arg->rhs->num() == NV{std::int64_t{2}}) {
                        std::vector<UExpr> a;
                        a.push_back(std::move(arg->lhs));
                        return E::apply(fl::name_of(fl::Kind::Abs), std::move(a));
                    }
                    return node;
                }
                // conj/re/im of a folded constant (e.g. conj(i^2) after the
                // Pow(i, n) fold above): exact parts stay exact. Operator identity.
                const auto cop = core_op_of(node->sym_id());
                if (cop != CoreOp::None && arg->op == E::Op::Number) {
                    const NV v = arg->num();
                    if (cop == CoreOp::Conj) {
                        if (v.is_complex())
                            return E::number(make_complex(v.re_value(), -v.im_value()));
                        return std::move(arg);   // a real scalar is its own conjugate
                    }
                    if (cop == CoreOp::Re)
                        return v.is_complex() ? E::number(v.re_value()) : std::move(arg);
                    return v.is_complex() ? E::number(v.im_value())
                                          : E::number(NV{std::int64_t{0}});
                }
                if (auto folded = detail::simplify::fold_elementary(*node, *arg))
                    return std::move(*folded);
            } else {
                for (auto& a : node->args())
                    a = self(self, std::move(a), false);
            }
            return node;
        }

        // Recurse into children
        node->lhs = self(self, std::move(node->lhs), false);
        if (node->rhs)
            node->rhs = self(self, std::move(node->rhs), false);

        // ── Zero / One identities ─────────────────────────────────────────────
        switch (node->op) {
            case E::Op::Add:
                if (detail::simplify::is_identity(true, *node->lhs)) return std::move(node->rhs);
                if (detail::simplify::is_identity(true, *node->rhs)) return std::move(node->lhs);
                break;
            case E::Op::Sub:
                if (expr_is_zero(node->rhs)) return std::move(node->lhs);
                if (expr_is_zero(node->lhs)) return E::neg(std::move(node->rhs));
                break;
            case E::Op::Mul:
                if (expr_is_zero(node->lhs) || expr_is_zero(node->rhs)) {
                    // 0*e → 0 erases the domain of e; only fold when e is
                    // division-free (E3-05: 0*(1/x) must stay intact).
                    const auto& nonzero = expr_is_zero(node->lhs)
                        ? *node->rhs : *node->lhs;
                    if (!detail::canonicalize::has_division(nonzero))
                        return E::number(NV{std::int64_t{0}});
                }
                if (detail::simplify::is_identity(false, *node->lhs)) return std::move(node->rhs);
                if (detail::simplify::is_identity(false, *node->rhs)) return std::move(node->lhs);
                if (expr_is_neg_one(node->lhs)) return E::neg(std::move(node->rhs));
                if (expr_is_neg_one(node->rhs)) return E::neg(std::move(node->lhs));
                {
                // Reciprocal cancellation: u · (v / u) → v  (and its mirror);
                // the domain argument lives with reciprocal_pair above.
                if (auto r = reciprocal_pair(*node->lhs, *node->rhs))
                    return self(self, std::move(*r), root);
                if (auto r = reciprocal_pair(*node->rhs, *node->lhs))
                    return self(self, std::move(*r), root);
                }
                break;
            case E::Op::Div:
                // 0/x -> 0, but only when x is neither a division (its domain
                // excludes 0) nor zero itself: 0/0 has no value, and folding it
                // to 0 would be a conclusion the engine cannot justify.
                if (expr_is_zero(node->lhs) && !expr_is_zero(node->rhs)
                    && !detail::canonicalize::has_division(*node->rhs))
                    return E::number(NV{std::int64_t{0}});
                if (expr_is_one(node->rhs)) return std::move(node->lhs);
                break;
            case E::Op::Pow:
                if (expr_is_zero(node->rhs)) return E::number(NV{std::int64_t{1}});
                if (expr_is_one(node->rhs)) return std::move(node->lhs);
                if (expr_is_one(node->lhs)) return E::number(NV{std::int64_t{1}});
                if (expr_is_zero(node->lhs)) return E::number(NV{std::int64_t{0}});
                // Pow(Neg(u), n) → Pow(u, n) if n even, Neg(Pow(u, n)) if n odd.
                if (node->lhs->op == E::Op::Neg) {
                    if (auto ni = detail::expr::as_int_power(*node); ni && *ni > 0) {
                        auto base = std::move(node->lhs->lhs);
                        if (*ni % 2 == 0)
                            return self(self, E::pow(std::move(base), std::move(node->rhs)), root);
                        return E::neg(self(self, E::pow(std::move(base), std::move(node->rhs)), root));
                    }
                }
                // Pow(Pow(u, a), b) → Pow(u, a * b) when a and b are numbers
                if (node->lhs->op == E::Op::Pow && node->lhs->rhs) {
                    if (node->rhs->op == E::Op::Number && node->lhs->rhs->op == E::Op::Number) {
                        auto a = node->lhs->rhs->num();
                        auto b = node->rhs->num();
                        auto new_exp = a * b;
                        auto base = std::move(node->lhs->lhs);
                        return self(self, E::pow(std::move(base), E::number(new_exp)));
                    }
                }
                // Pow(sqrt(u), 2) → u   ((sqrt u)² = u on its domain u ≥ 0)
                if (is_kind(*node->lhs, fl::Kind::Sqrt)
                    && node->lhs->args().size() == 1 && node->rhs->op == E::Op::Number
                    && node->rhs->num() == NV{std::int64_t{2}})
                    return std::move(node->lhs->args()[0]);
                // Pow(abs(u), 2) → Pow(u, 2)   ((abs u)² = u², valid everywhere)
                if (fl::is_call(*node->lhs, fl::Kind::Abs)
                    && node->lhs->args().size() == 1 && node->rhs->op == E::Op::Number
                    && node->rhs->num() == NV{std::int64_t{2}})
                    return E::pow(node->lhs->args()[0]->clone(), std::move(node->rhs));
                // Pow(i, n) → the exact complex constant i^(n mod 4): the
                // reserved imaginary unit folds like a number (i^2 = -1,
                // i^3 = -i, i^4 = 1; negative n by period 4, i^-1 = -i).
                if (node->lhs->op == E::Op::Variable && math_const_of(node->lhs->sym_id()) == MathConst::I
                    && node->rhs->op == E::Op::Number) {
                    if (const auto ni = detail::expr::as_int_power(*node)) {
                        switch (((*ni % 4) + 4) % 4) {
                            case 0:  return E::number(NV{std::int64_t{1}});
                            case 1:  return E::number(NumValue(NumValue{std::int64_t{0}},
                                                               NumValue{std::int64_t{1}}));
                            case 2:  return E::number(NV{std::int64_t{-1}});
                            default: return E::number(NumValue(NumValue{std::int64_t{0}},
                                                               NumValue{std::int64_t{-1}}));
                        }
                    }
                }
                break;
            default: break;
        }

        // ── Constant folding ──────────────────────────────────────────────────
        if (node->lhs->op == E::Op::Number && node->rhs && node->rhs->op == E::Op::Number) {
            auto a = node->lhs->num();
            auto b = node->rhs->num();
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
                        bool foldable = true;
                        for (int i = 0; i < *bi; ++i) {
                            if (detail::expr::mul_overflow(r.i, a.i)) { foldable = false; break; }
                            r = r * a;
                        }
                        // Overflow: can't fold exactly, so leave the power as-is
                        // (no-exceptions stand-in for the old throw).
                        if (foldable) return E::number(r);
                    }
                    break;
                }
                default: break;
            }
        }

        // ── a / a → 1 (structural match; numeric/numeric folded above) ─────
        if (node->op == E::Op::Div
            && !(node->lhs->op == E::Op::Number && node->rhs->op == E::Op::Number)
            && structurally_equal(*node->lhs, *node->rhs)
            && !detail::canonicalize::has_division(*node->lhs))
            return E::number(NV{std::int64_t{1}});

        // ── Div: cancel common factors (2x/(3x) → 2/3; 2x/(2y) → x/y) ──────
        if (node->op == E::Op::Div
            && !(node->lhs->op == E::Op::Number && node->rhs->op == E::Op::Number)) {
            auto cancelled = detail::simplify::cancel_division_factors(*node);
            if (cancelled)
                return self(self, std::move(*cancelled), root);
        }

        // ── Div: trig identities (unconditional — see the trig module) ──────
        if (node->op == E::Op::Div) {
            if (detail::trig::tan_double_angle(node, nullptr)
                || detail::trig::tan_sec_div(node, nullptr))
                return self(self, std::move(node), root);
        }

        // ── sqrt(a)·sqrt(b) → sqrt(a·b) when a, b are numeric ≥ 0 ───────────
        // (both square roots are real values, so the merge is sound)
        if (node->op == E::Op::Mul
            && is_kind(*node->lhs, fl::Kind::Sqrt)
            && node->lhs->args().size() == 1 && node->lhs->args()[0]->op == E::Op::Number
            && is_kind(*node->rhs, fl::Kind::Sqrt)
            && node->rhs->args().size() == 1 && node->rhs->args()[0]->op == E::Op::Number
            && node->lhs->args()[0]->num() >= NV{std::int64_t{0}}
            && node->rhs->args()[0]->num() >= NV{std::int64_t{0}}) {
            std::vector<UExpr> a;
            a.push_back(E::mul(node->lhs->args()[0]->clone(),
                              node->rhs->args()[0]->clone()));
            return self(self, E::apply(fl::name_of(fl::Kind::Sqrt), std::move(a)));
        }

        // ── Combine like variables in Mul ────────────────────────────────────
        if (node->op == E::Op::Mul) {
            if (auto combined = detail::simplify::combine_mul_terms(*node->lhs, *node->rhs)) {
                // A combined i-power folds like a number (i·i → i² → −1).
                // Re-enter only when the combined node actually carries one,
                // so no other combine result changes behaviour.
                const auto& cn = *combined;   // the combined UExpr
                if (has_i_power(*cn)
                    || (cn->lhs && has_i_power(*cn->lhs))
                    || (cn->rhs && has_i_power(*cn->rhs)))
                    return self(self, std::move(*combined), root);
                return std::move(*combined);
            }
            // exp(u)·exp(v) → exp(u+v)   (value-level identity; root only,
            // like the trig products, so nested factors can still merge up).
            if (root && is_kind(*node->lhs, fl::Kind::Exp)
                && node->lhs->args().size() == 1
                && is_kind(*node->rhs, fl::Kind::Exp)
                && node->rhs->args().size() == 1) {
                std::vector<UExpr> a;
                a.push_back(E::add(node->lhs->args()[0]->clone(),
                                  node->rhs->args()[0]->clone()));
                return self(self, E::apply(fl::name_of(fl::Kind::Exp), std::move(a)), root);
            }
            // Trig products (root node only): 2·sin(u)·cos(u) → sin(2u);
            // sin(u)·cos(u) → sin(2u)/2. A NESTED sin(u)·cos(u) factor may
            // be part of a like-term structure the parent Add can still
            // merge (e.g. (2·sin(u)·cos(u))·sin(u) + sin(u)·sin(u)·cos(u)
            // → 3·sin(u)·sin(u)·cos(u)); folding the factor first would
            // destroy that merge.
            if (root && (detail::trig::double_angle(node, nullptr)
                         || detail::trig::half_double_angle(node, nullptr)))
                return self(self, std::move(node), root);
            // F·tan(u)·F'·cos(u) → F·sin(u)·F'  (commutativity-aware pair
            // match that also sees through Neg wraps; fires at any depth:
            // the rewrite is local and deterministic, so it can only create
            // parent-Add merges, never break one).
            if (detail::trig::tan_cos_cancel(node, nullptr))
                return self(self, std::move(node), root);
        }

        // ── Convert Sub to Add(Neg) for uniform flattening ────────────────────
        if (node->op == E::Op::Sub) {
            node = E::add(std::move(node->lhs), E::neg(std::move(node->rhs)));
        }

        // ── Add: fraction merge first (a/d + b/d → (a+b)/d — before the
        //    combining step, so identical fractions merge instead of folding
        //    into coeff·(a/d)), then flatten, combine, sort, Pythagorean
        //    identity, then gather over a common denominator
        //    (x/2 + x/3 → 5x/6); a change re-enters so the fresh numerator
        //    (and any a/a it creates) gets its own pass ─────────────────────
        if (node->op == E::Op::Add) {
            auto [merged, did_merge] =
                detail::simplify::merge_fractions(std::move(node));
            node = detail::simplify::pythagorean_fold(
                detail::simplify::combine_add_terms(std::move(merged)));
            // Trig: Pythagorean differences (1−sin²(u) etc.) and sum-to-product.
            if (detail::trig::pythagorean_diff(node, nullptr)
                || detail::trig::sum_to_product(node, nullptr))
                return self(self, std::move(node), root);
            if (did_merge)
                return self(self, std::move(node), root);
            // gather_fractions only reads its argument (clones internally),
            // so `node` stays live for the no-change fallthrough below.
            if (auto gathered = detail::simplify::gather_fractions(node))
                return self(self, std::move(*gathered), root);
            return node;
        }

        return node;
    };

    return rec(rec, std::move(e), true);
}
}  // namespace algebra
