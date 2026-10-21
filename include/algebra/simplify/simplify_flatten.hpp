#pragma once
// ── Simplification — Add/Sub/Neg flattening (internal) ────────────────────────
// Flattens an Add/Sub/Neg tree into a flat list of signed terms for the
// combine strategies. Part of the split of the former simplify_detail.hpp.
#include <algebra/expr/expr.hpp>
#include <algebra/simplify/simplify_term.hpp>

#include <memory>
#include <vector>

namespace algebra {
namespace detail {
namespace simplify {
// ── Flattening ────────────────────────────────────────────────────────────────

// Flatten an Add/Sub/Neg tree into a flat list of signed terms.
void flatten_add(UExpr node, std::vector<Term>& out);

}  // namespace simplify
}  // namespace detail
} // namespace algebra
