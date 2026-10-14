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
namespace simplify {
// ── Flattening ────────────────────────────────────────────────────────────────

// Flatten an Add/Sub/Neg tree into a flat list of signed terms.
inline void flatten_add(std::unique_ptr<Expr> node, std::vector<Term>& out) {
    using E = Expr;
    if (node->op == E::Op::Add) {
        flatten_add(std::move(node->lhs), out);
        flatten_add(std::move(node->rhs), out);
    } else if (node->op == E::Op::Sub) {
        flatten_add(std::move(node->lhs), out);
        if (node->rhs->op == E::Op::Number) {
            out.push_back({E::number(-node->rhs->num)});
        } else if (node->rhs->op == E::Op::Add) {
            // -(b + c) → -b, -c
            if (node->rhs->lhs->op == E::Op::Number)
                out.push_back({E::number(-node->rhs->lhs->num)});
            else
                out.push_back({E::neg(std::move(node->rhs->lhs))});
            if (node->rhs->rhs->op == E::Op::Number)
                out.push_back({E::number(-node->rhs->rhs->num)});
            else
                out.push_back({E::neg(std::move(node->rhs->rhs))});
        } else if (node->rhs->op == E::Op::Sub) {
            // -(b - c) → -b, +c
            out.push_back({E::neg(std::move(node->rhs->lhs))});
            out.push_back({std::move(node->rhs->rhs)});
        } else if (node->rhs->op == E::Op::Neg) {
            out.push_back({std::move(node->rhs->lhs)});
        } else {
            out.push_back({E::neg(std::move(node->rhs))});
        }
    } else if (node->op == E::Op::Neg) {
        // Distribute negation: -(a+b) → -a, -b
        if (node->lhs->op == E::Op::Add) {
            if (node->lhs->lhs->op == E::Op::Number)
                out.push_back({E::number(-node->lhs->lhs->num)});
            else
                out.push_back({E::neg(std::move(node->lhs->lhs))});
            if (node->lhs->rhs->op == E::Op::Number)
                out.push_back({E::number(-node->lhs->rhs->num)});
            else
                out.push_back({E::neg(std::move(node->lhs->rhs))});
        } else if (node->lhs->op == E::Op::Sub) {
            if (node->lhs->lhs->op == E::Op::Number)
                out.push_back({E::number(-node->lhs->lhs->num)});
            else
                out.push_back({E::neg(std::move(node->lhs->lhs))});
            out.push_back({std::move(node->lhs->rhs)});
        } else if (node->lhs->op == E::Op::Neg) {
            out.push_back({std::move(node->lhs->lhs)});
        } else if (node->lhs->op == E::Op::Number) {
            out.push_back({E::number(-node->lhs->num)});
        } else {
            out.push_back({std::move(node)});
        }
    } else {
        out.push_back({std::move(node)});
    }
}

}  // namespace simplify
}  // namespace detail
} // namespace algebra
