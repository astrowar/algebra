// ── Definitions for <algebra/simplify_low.hpp> ────────────────────────────────
// The cheap structural pass: signs out, factors merged, like terms joined.
// It reuses the same readers and strategies `simplify` uses (flatten_add /
// flatten_negated, combine_mul_terms, combine_add_terms) rather than a second
// implementation of them — the pair of coefficient/shape readers has to agree
// on where a sign lives, and a private copy is how R27/R29 happened.
#include <algebra/simplify/simplify_low.hpp>

#include <algebra/core/limits.hpp>
#include <algebra/simplify/simplify_combine.hpp>
#include <algebra/simplify/simplify_flatten.hpp>

#include <cstdint>
#include <vector>

namespace algebra {
namespace {

// Push one level of minus into a (monomial) product: -1 is a numeric factor, so
// `combine_mul_terms` folds it into the coefficient (`-(2x)` → `-2x`). When the
// operand is not a monomial — a sum, a quotient, a function — the combiner refuses
// and the sign stays where it is, on the outside. Pure: a function, not a closure.
auto apply_minus(UExpr u) -> UExpr {
    using E = Expr;
    if (u->op == E::Op::Number)
        return E::number(-u->num());
    if (auto folded = detail::simplify::combine_mul_terms(
            *E::number(NumValue{std::int64_t{-1}}), *u))
        return std::move(*folded);
    return E::neg(std::move(u));
}

// Distribute a minus over a sum: -(a - (b - c)) → -a + b - c. Every term of the
// sum ends up with exactly one sign, which is what the coefficient and shape
// readers expect (R27/R29), and no nested chunk survives intact.
auto distribute_minus(UExpr sum) -> UExpr {
    std::vector<detail::simplify::Term> terms;
    detail::simplify::flatten_negated(std::move(sum), terms);
    return detail::simplify::combine_add_terms(
        detail::simplify::build_sum(std::move(terms)));
}

}  // namespace


auto simplify_low(UExpr e) -> UExpr {
    // Refusal, not a crash: the pass below recurses one frame per level, so a
    // tree deeper than kMaxTransformDepth is left alone (see Expr::too_deep).
    if (expr_too_deep(e)) return e;
    using E = Expr;

    // apply_minus / distribute_minus live at file scope above: both are pure.

    // Distribute a minus over a sum: -(a - (b - c)) → -a + b - c. Every term of
    // the sum ends up with exactly one sign, which is what the coefficient and
    // shape readers expect (R27/R29), and no nested chunk survives intact.

    auto rec = [&](auto&& self, UExpr node) -> UExpr {
        if (node->op == E::Op::Number || node->op == E::Op::Variable)
            return node;

        // Functions are opaque here: their arguments are normalized, the call
        // itself is never rewritten (that is `simplify`'s / `elementary`'s work).
        if (node->op == E::Op::Apply) {
            for (auto& a : node->args())
                a = self(self, std::move(a));
            return node;
        }

        node->lhs = self(self, std::move(node->lhs));
        if (node->rhs)
            node->rhs = self(self, std::move(node->rhs));

        switch (node->op) {
            case E::Op::Neg:
                if (node->lhs->op == E::Op::Number)
                    return E::number(-node->lhs->num());
                if (node->lhs->op == E::Op::Neg)
                    return std::move(node->lhs->lhs);       // -(-u) → u
                if (node->lhs->op == E::Op::Mul)
                    return apply_minus(std::move(node->lhs));
                // A minus over a sum is left for the sum (the Add frame below,
                // or the root): a factor of a product gets it hoisted out first,
                // and the two rules must not fight over the same sign.
                return node;
            case E::Op::Mul: {
                // One sign per product, at the top of it: every Neg factor is
                // peeled off the product chain and re-applied once, so a minus
                // never stays buried in one factor (`x * -(a + 1)` becomes
                // `-(x * (a + 1))`, not `(-x - 1) * (a + 1)`).
                int negs = 0;
                while (true) {
                    if (node->lhs->op == E::Op::Neg) {
                        node->lhs = std::move(node->lhs->lhs);
                        ++negs;
                        continue;
                    }
                    if (node->rhs->op == E::Op::Neg) {
                        node->rhs = std::move(node->rhs->lhs);
                        ++negs;
                        continue;
                    }
                    break;
                }
                UExpr product = std::move(node);
                // Factors of the same base add exponents, numeric factors fold.
                // Non-monomial factors (a sum, a quotient, a function) make the
                // combiner refuse, and the product is left exactly as it was.
                if (auto combined = detail::simplify::combine_mul_terms(*product->lhs, *product->rhs))
                    product = std::move(*combined);
                if (negs % 2 == 1)
                    product = apply_minus(std::move(product));
                return product;
            }
            case E::Op::Add:
            case E::Op::Sub: {
                if (node->op == E::Op::Sub)
                    node = E::add(std::move(node->lhs), E::neg(std::move(node->rhs)));
                // Flatten, join like powers/products, order by descending degree.
                return detail::simplify::combine_add_terms(std::move(node));
            }
            default:
                // Div, Pow: children are normalized, the node itself is not.
                return node;
        }
    };

    auto out = rec(rec, std::move(e));
    // A minus over a sum at the top of the tree has no Add frame above it to
    // distribute it — that is where "move the Neg out" ends.
    if (out->op == E::Op::Neg
        && (out->lhs->op == E::Op::Add || out->lhs->op == E::Op::Sub))
        return distribute_minus(std::move(out->lhs));
    return out;
}

}  // namespace algebra
