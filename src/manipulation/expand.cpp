// ── Definitions for <algebra/expand.hpp> (compiled once, not per TU)──────────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/manipulation/expand.hpp>

#include <algebra/core/limits.hpp>

#include <cstdint>

namespace algebra {

auto expand(UExpr e) -> UExpr {
    // Refusal, not a crash: the pass below recurses one frame per level, so a
    // tree deeper than kMaxTransformDepth is left alone (see Expr::too_deep).
    if (e->too_deep()) return e;
    using E = Expr;
    using NV = NumValue;
    // Distribution budget: expanding is optional (the un-expanded product is an
    // equivalent expression), so running out of steps stops the expansion
    // instead of costing the request an unbounded tree.
    std::int64_t steps = 0;
    auto rec = [&](auto&& self, UExpr node) -> UExpr {
        if (node->op == E::Op::Number || node->op == E::Op::Variable)
            return node;

        // Apply: recurse into args
        if (node->op == E::Op::Apply) {
            for (auto& a : node->args)
                a = self(self, std::move(a));
            return node;
        }

        // Recurse into children
        if (node->lhs) node->lhs = self(self, std::move(node->lhs));
        if (node->rhs) node->rhs = self(self, std::move(node->rhs));

        // ── Integer power expansion: Pow(base, k) → polynomial ─────────────
        if (node->op == E::Op::Pow) {
            if (node->rhs->op == E::Op::Number) {
                auto k = node->rhs->num.as_int();
                if (k) {
                    if (*k == 0)
                        return E::number(NV{std::int64_t{1}});
                    if (*k == 1)
                        return std::move(node->lhs);
                    if (*k >= 0) {
                        // Bounded expansion: a Pow whose polynomial form would
                        // exceed kMaxExpandMonomials is left as a power (the
                        // caller sees an unevaluated shape, not a 10 s stall).
                        detail::polynomial::CoefficientMap m;
                        if (detail::polynomial::try_to_polynomial(
                                *node, m, PolyLimits{kMaxExpandMonomials, kDefaultMaxPolyDegree}))
                            return detail::polynomial::from_polynomial(m);
                    }
                }
            }
        }

        // Distribute: Mul(A, Add) → Add(Mul(A, lhs), Mul(A, rhs))
        if (node->op == E::Op::Mul && steps < kMaxExpandSteps) {
            ++steps;
            if (node->rhs->op == E::Op::Add) {
                auto a1 = node->lhs->clone();
                auto a2 = node->lhs->clone();
                auto b1 = E::mul(std::move(a1), std::move(node->rhs->lhs));
                auto b2 = E::mul(std::move(a2), std::move(node->rhs->rhs));
                return self(self, E::add(std::move(b1), std::move(b2)));
            }
            if (node->rhs->op == E::Op::Sub) {
                auto a1 = node->lhs->clone();
                auto a2 = node->lhs->clone();
                auto b1 = E::mul(std::move(a1), std::move(node->rhs->lhs));
                auto b2 = E::mul(std::move(a2), std::move(node->rhs->rhs));
                return self(self, E::sub(std::move(b1), std::move(b2)));
            }
            if (node->lhs->op == E::Op::Add) {
                auto b1 = E::mul(std::move(node->lhs->lhs), node->rhs->clone());
                auto b2 = E::mul(std::move(node->lhs->rhs), std::move(node->rhs));
                return self(self, E::add(std::move(b1), std::move(b2)));
            }
            if (node->lhs->op == E::Op::Sub) {
                auto b1 = E::mul(std::move(node->lhs->lhs), node->rhs->clone());
                auto b2 = E::mul(std::move(node->lhs->rhs), std::move(node->rhs));
                return self(self, E::sub(std::move(b1), std::move(b2)));
            }
        }

        return node;
    };

    auto expanded = rec(rec, std::move(e));
    return simplify(std::move(expanded));
}
}  // namespace algebra
