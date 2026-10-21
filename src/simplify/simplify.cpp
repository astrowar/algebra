// ── Definitions for <algebra/simplify.hpp> (compiled once, not per TU)────────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/simplify/simplify.hpp>

namespace algebra {

auto simplify(UExpr e) -> UExpr {
    using E = Expr;
    using NV = NumValue;

    // ── Core rewrite (bottom-up, per-operator dispatch) ───────────────────────
    auto rec = [&](auto&& self, UExpr node) -> UExpr {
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
                        std::vector<UExpr> a;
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
                if (node->lhs->is_zero() && !detail::canonicalize::has_division(*node->rhs))
                    return E::number(NV{std::int64_t{0}});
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
                            return self(self, E::pow(std::move(base), std::move(node->rhs)));
                        return E::neg(self(self, E::pow(std::move(base), std::move(node->rhs))));
                    }
                }
                // Pow(Pow(u, a), b) → Pow(u, a * b) when a and b are numbers
                if (node->lhs->op == E::Op::Pow && node->lhs->rhs) {
                    if (node->rhs->op == E::Op::Number && node->lhs->rhs->op == E::Op::Number) {
                        auto a = node->lhs->rhs->num;
                        auto b = node->rhs->num;
                        auto new_exp = a * b;
                        auto base = std::move(node->lhs->lhs);
                        return self(self, E::pow(std::move(base), E::number(new_exp)));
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

        // ── Div: cancel common factors (2x/(3x) → 2/3; 2x/(2y) → x/y) ──────
        if (node->op == E::Op::Div
            && !(node->lhs->op == E::Op::Number && node->rhs->op == E::Op::Number)) {
            auto cancelled = detail::simplify::cancel_division_factors(*node);
            if (cancelled)
                return self(self, std::move(*cancelled));
        }

        // ── Combine like variables in Mul ────────────────────────────────────
        if (node->op == E::Op::Mul) {
            if (auto combined = detail::simplify::combine_mul_terms(*node->lhs, *node->rhs))
                return std::move(*combined);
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
            if (did_merge)
                return self(self, std::move(node));
            // gather_fractions only reads its argument (clones internally),
            // so `node` stays live for the no-change fallthrough below.
            if (auto gathered = detail::simplify::gather_fractions(node))
                return self(self, std::move(*gathered));
            return node;
        }

        return node;
    };

    return rec(rec, std::move(e));
}
}  // namespace algebra
