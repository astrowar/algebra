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

// Give a flattened term the opposite sign, keeping exactly one sign at the top
// of it: `-c` for a Number, the operand for an already-negated term, a single
// `Neg` otherwise. The coefficient reader (term_coeff) counts every Neg as a
// -1 factor and the shape reader strips the same ones, so a term must never
// carry two signs (ISSUES.md R27/R29).
void negate_term(Term& t);

// Flatten `node` and flip every term it produces: -(a + b - c) → -a, -b, +c.
// Recursing (rather than flipping only the two children of the top Add/Sub)
// is what keeps a nested sum from surviving as one opaque term.
void flatten_negated(UExpr node, std::vector<Term>& out);

// Rebuild a left-leaning Add tree from flattened terms (the inverse of
// flatten_add). Empty → the number 0.
[[nodiscard]] auto build_sum(std::vector<Term> terms) -> UExpr;

}  // namespace simplify
}  // namespace detail
} // namespace algebra
