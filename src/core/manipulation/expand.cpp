// ── Definitions for <algebra/expand.hpp> (compiled once, not per TU)──────────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/manipulation/expand.hpp>
#include "core/expr/expr_shape.hpp"
#include <algebra/polynomial/polynomial.hpp>
#include "core/polynomial/polynomial_detail.hpp"

#include <algebra/core/limits.hpp>
#include <algebra/simplify/simplify_low.hpp>

#include <cstdint>

namespace algebra {

auto expand(UExpr e) -> UExpr {
    // Refusal, not a crash: the pass below recurses one frame per level, so a
    // tree deeper than kMaxTransformDepth is left alone (see Expr::too_deep).
    if (expr_too_deep(e)) return e;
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
            for (auto& a : node->args())
                a = self(self, std::move(a));
            return node;
        }

        // Recurse into children
        if (node->lhs) node->lhs = self(self, std::move(node->lhs));
        if (node->rhs) node->rhs = self(self, std::move(node->rhs));

        // ── Integer power expansion: Pow(base, k) → polynomial ─────────────
        if (node->op == E::Op::Pow) {
            if (auto k = detail::expr::as_int_power(*node)) {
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

        // Distribute: Mul(A, Add) → Add(Mul(A, lhs), Mul(A, rhs))
        if (node->op == E::Op::Mul && steps < kMaxExpandSteps) {
            ++steps;
            // A minus in front of a factor hides the sum from the rules below:
            // `-(x+1)*(x-1)` reaches this frame as Mul(Neg(Add(x,1)), Sub(x,1))
            // and nothing fires, so the product stays half-expanded. Move the
            // sign outside the product (simplify_low's rule) and retry.
            if (node->lhs->op == E::Op::Neg) {
                auto inner = E::mul(std::move(node->lhs->lhs), std::move(node->rhs));
                return self(self, E::neg(std::move(inner)));
            }
            if (node->rhs->op == E::Op::Neg) {
                auto inner = E::mul(std::move(node->lhs), std::move(node->rhs->lhs));
                return self(self, E::neg(std::move(inner)));
            }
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
    // simplify_low first: it turns the distributed tree into flat sums with one
    // sign per term and merged powers, which is the shape `simplify`'s Add pass
    // needs to join like terms. Without it, terms of the same power can stay in
    // separate signed chunks (`x^4 + 2x^3 - x^2 + 4 - 2x^3 + 4x^2`), because the
    // chunk — not its terms — is what that pass groups (ISSUES.md R29).
    return simplify(simplify_low(std::move(expanded)));
}
}  // namespace algebra
