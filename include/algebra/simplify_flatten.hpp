#pragma once
// ── Simplification — Add/Sub/Neg flattening (internal) ────────────────────────
// Flattens an Add/Sub/Neg tree into a flat list of signed terms for the
// combine strategies. Part of the split of the former simplify_detail.hpp.
#include <algebra/expr.hpp>
#include <algebra/simplify_term.hpp>

#include <memory>
#include <vector>

namespace algebra {
namespace detail {
// ── Flattening ────────────────────────────────────────────────────────────────

// Flatten an Add/Sub/Neg tree into a flat list of signed terms.
template <Numeric N>
void flatten_add(std::unique_ptr<Expr<N>> node, std::vector<Term<N>>& out) {
    using E = Expr<N>;
    if (node->op == E::Op::Add) {
        flatten_add(std::move(node->lhs), out);
        flatten_add(std::move(node->rhs), out);
    } else if (node->op == E::Op::Sub) {
        flatten_add(std::move(node->lhs), out);
        if (node->rhs->op == E::Op::Number) {
            out.push_back({E::number(-node->rhs->value)});
        } else {
            out.push_back({E::neg(std::move(node->rhs))});
        }
    } else if (node->op == E::Op::Neg) {
        // Distribute negation: -(a+b) → -a, -b
        if (node->lhs->op == E::Op::Add) {
            if (node->lhs->lhs->op == E::Op::Number)
                out.push_back({E::number(-node->lhs->lhs->value)});
            else
                out.push_back({E::neg(std::move(node->lhs->lhs))});
            if (node->lhs->rhs->op == E::Op::Number)
                out.push_back({E::number(-node->lhs->rhs->value)});
            else
                out.push_back({E::neg(std::move(node->lhs->rhs))});
        } else if (node->lhs->op == E::Op::Sub) {
            if (node->lhs->lhs->op == E::Op::Number)
                out.push_back({E::number(-node->lhs->lhs->value)});
            else
                out.push_back({E::neg(std::move(node->lhs->lhs))});
            out.push_back({std::move(node->lhs->rhs)});
        } else if (node->lhs->op == E::Op::Neg) {
            out.push_back({std::move(node->lhs->lhs)});
        } else if (node->lhs->op == E::Op::Number) {
            out.push_back({E::number(-node->lhs->value)});
        } else {
            out.push_back({std::move(node)});
        }
    } else {
        out.push_back({std::move(node)});
    }
}

} // namespace detail
} // namespace algebra
