#pragma once
// ── Rule families — per-family rewrite knowledge (internal) ───────────────────
// INTERNAL module header (house precedent: equality/equality_detail.hpp). Each
// mathematical family owns its single-argument fold rules in one TU under
// src/rules/: trig, hyperbolic, exp/log today. The simplify dispatcher asks
// funclib::family_of(kind) which probe to run, so the rule knowledge of a family
// lives in exactly ONE place and every consumer of that dispatch reaches it.
//
// Every probe has the same shape:
//
//   std::optional<UExpr> <family>_fold(const Expr& node, const Expr& arg)
//
// where `node` is the Apply node f(arg) already simplified on its argument and
// `arg` is that (already-folded) argument. Return nullopt = "this family has
// nothing to say" — the honest refusal; never fabricate a value.
//
// RECIPE — adding a family (e.g. special functions):
//   1. add the Kind(s) + Family enum value in funclib (one row each);
//   2. create src/rules/rules_<family>.cpp implementing <family>_fold;
//   3. declare it here and add one dispatch line in fold_elementary.
// A special-function family then declares, IN ITS OWN FILE, both halves of its
// contract — the knots and the recurrences — e.g. for a Γ-like f:
//   * value knots:   f(1) -> exact constant   (special-value table);
//   * recurrence:    f(x) -> x·f(x−1)         (functional-equation rewrite,
//                    consumed by the expand/simplify passes through this probe).
// Nothing else in the tree changes: consumers reach the new rules through the
// same dispatch, which is the guarantee that a function's rules apply EVERYWHERE.

#include <algebra/expr/expr.hpp>

#include <memory>
#include <optional>

namespace algebra {
namespace detail {
namespace rules {

// Trigonometric family (sin cos tan cot sec csc asin acos atan): exact values
// at the canonical knots (0, ±1), π-multiple folds (SF-14) and the domain-safe
// reflection subset (odd: sin/tan; even: cos). asin/atan reflections stay
// unfolded on purpose — domain-restricted, pinned by the suite.
[[nodiscard]] auto trig_fold(const Expr& node, const Expr& arg) -> std::optional<UExpr>;

// Hyperbolic family (sinh cosh tanh asinh acosh atanh): knot values (including
// acosh(1)=0) and the full odd/even reflection set — hyperbolic functions are
// entire where defined, no branch cuts like the inverse-trig pair above.
[[nodiscard]] auto hyper_fold(const Expr& node, const Expr& arg) -> std::optional<UExpr>;

// Exponential/logarithm pair (exp log): the knot exp(0)=1, log(1)=0, log(e)=1
// and the inverse folds log(exp u)=u / exp(log u)=u (SF-07/08, value-level;
// the u>0 restriction travels with the original tree's domain).
[[nodiscard]] auto explog_fold(const Expr& node, const Expr& arg) -> std::optional<UExpr>;

}  // namespace rules
}  // namespace detail
}  // namespace algebra