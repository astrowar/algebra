// ── Definitions for <algebra/canonicalize.hpp> (compiled once, not per TU)────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include "core/canonicalize/canonicalize_detail.hpp"
#include <algebra/canonicalize/canonicalize.hpp>
#include <algebra/core/sort.hpp>
#include <algebra/matching/matching.hpp>   // structurally_equal

#include <memory>
#include <utility>
#include <vector>

namespace algebra {
namespace {

// Erased comparator for the shared sort body (core/sort.hpp).
bool operand_order_less(const UExpr& a, const UExpr& b, void*) {
    return detail::canonicalize::operand_order(*a) < detail::canonicalize::operand_order(*b);
}

} // namespace

auto canonicalize(UExpr node) -> UExpr {
    // Refusal, not a crash: the pass below recurses one frame per level, so a
    // tree deeper than kMaxTransformDepth is left alone (see Expr::too_deep).
    if (expr_too_deep(node)) return node;
    using E = Expr;
    using NV = NumValue;

    switch (node->op) {
        case E::Op::Number:
        case E::Op::Variable:
            return node;

        case E::Op::Neg: {
            auto child = canonicalize(std::move(node->lhs));
            if (detail::simplify::is_double_neg(*child))
                return std::move(child->lhs);   // -(-x) -> x
            return E::neg(std::move(child));
        }

        case E::Op::Add:
        case E::Op::Mul: {
            const bool is_add = (node->op == E::Op::Add);

            std::vector<UExpr> terms;
            detail::canonicalize::gather(std::move(node->lhs), is_add, terms);
            detail::canonicalize::gather(std::move(node->rhs), is_add, terms);

            // Identities are dropped; in products a factor of exactly -1 is a
            // sign, not a coefficient: (-1)*x → -x (CAN-11).
            bool negative = false;
            std::vector<UExpr> kept;
            kept.reserve(terms.size());
            for (auto& t : terms) {
                if (detail::simplify::is_identity(is_add, *t)) continue;
                if (!is_add && t->op == E::Op::Neg && t->lhs
                    && t->lhs->op == E::Op::Number && t->lhs->num() == NV{std::int64_t{1}}) {
                    negative = !negative;
                    continue;
                }
                kept.push_back(std::move(t));
            }

            if (kept.empty()) {
                auto id = E::number(detail::simplify::identity_value(is_add));
                return negative ? E::neg(std::move(id)) : std::move(id);
            }

            // Shared library sort body (core/sort.hpp): one instantiation for
            // the whole tree instead of a private std::sort copy.
            detail::sort_fn(&operand_order_less, nullptr,
                            kept.data(), kept.data() + kept.size());

            auto result = kept.size() == 1
                ? std::move(kept.front())
                : detail::canonicalize::build_chain(kept, is_add);

            if (negative) {
                // Operands are already canonical, so fold a resulting -(-x).
                if (result->op == E::Op::Neg) {
                    auto inner = std::move(result->lhs);
                    return inner;
                }
                return E::neg(std::move(result));
            }
            return result;
        }

        case E::Op::Sub: {
            auto l = canonicalize(std::move(node->lhs));
            auto r = canonicalize(std::move(node->rhs));
            // a - a → 0 — universal where defined; restricted to division-free
            // a so no exclusion is erased ((1/x)-(1/x) stays intact, DOM-02).
            // Structural comparison, not a textual key: the two operands are equal
            // trees or they are not, and no encoding can be wrong about it (D1).
            if (structurally_equal(*l, *r) && !detail::canonicalize::has_division(*l))
                return E::number(NV{std::int64_t{0}});
            // 0 - x → -x (same domain on both sides).
            if (l->op == E::Op::Number && l->num() == NV{std::int64_t{0}}) {
                if (r->op == E::Op::Neg) return std::move(r->lhs);  // 0 - -x → x
                return E::neg(std::move(r));
            }
            return E::sub(std::move(l), std::move(r));
        }
        case E::Op::Div:
            return E::div(canonicalize(std::move(node->lhs)),
                          canonicalize(std::move(node->rhs)));
        case E::Op::Pow:
            return E::pow(canonicalize(std::move(node->lhs)),
                          canonicalize(std::move(node->rhs)));

        case E::Op::Apply: {
            std::vector<UExpr> args;
            args.reserve(node->args().size());
            for (auto& a : node->args())
                args.push_back(canonicalize(std::move(a)));
            return E::apply(node->name(), std::move(args));
        }
    }
    return node;
}
}  // namespace algebra
