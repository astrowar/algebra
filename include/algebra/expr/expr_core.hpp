#pragma once
// ── Expression tree — core (constants + forward declaration) ─────────────────
// The reserved mathematical constants and the Expr forward declaration.
// Shared by expr.hpp, expr_eval.hpp, and expr_print.hpp (split of the former
// single expr.hpp).
//
// Numeric types live on the LEAVES, not the tree: each Number node holds a
// NumValue (Int / Rational / Real, see <algebra/numeric.hpp>), so a single
// tree may mix kinds (e.g. 1 + 3.14). The tree itself is not templated.

#include <algebra/numeric/numeric.hpp>

#include <algebra/core/text_sink.hpp>
#include <memory>
#include <string_view>

namespace algebra {

// Reserved mathematical constants (Phase 5, spec §4): the parser reads them
// as ordinary Variable nodes by convention; this predicate distinguishes
// them from free variables for evaluation and differentiation. They still
// appear in free_variables() — callers that bind symbols must treat them as
// unbindable.
[[nodiscard]] auto is_math_constant(std::string_view n) -> bool;

class Expr;

// Every Expr is heap-owned by exactly one parent node, so this handle appears
// in nearly every signature in the library. unique_ptr<T> instantiates with T
// incomplete, so the alias is usable anywhere Expr is merely declared.
using UExpr = std::unique_ptr<Expr>;

// Implemented in <algebra/expr_eval.hpp> / <algebra/expr_print.hpp>, which
// are pulled in at the bottom of <algebra/expr.hpp> (after Expr is complete).
namespace detail {
namespace expr {
// No defaults here: <algebra/expr_eval.hpp> owns them (a parameter may carry
// a default argument in exactly one declaration).
[[nodiscard]] auto evaluate_impl(const Expr&, std::string*, bool /*numeric_mode*/) -> NumValue;
auto print_into_impl(text::Sink& os, const Expr& n, int parent_prec, int depth, int max_depth) -> void;
}  // namespace expr
}  // namespace detail

} // namespace algebra
