#pragma once
// ── TrigExpand — fixed trig relation table, expanding direction ─────────────
// Pure one-pass bottom-up rewrite (no domain machinery, no budgets, no
// trailing simplify): a double-angle argument 2·u is expanded to the base
// argument u, for the pre-defined relations of the table in trig.hpp:
//
//   sin(2u) → 2·sin(u)·cos(u)
//   cos(2u) → cos(u)² − sin(u)²
//   tan(2u) → 2·tan(u)/(1 − tan(u)²)
//
// Only the exact 2·u argument shape expands (sin(3x) is left alone); every
// other node is untouched, so tan(x) → tan(x) and sin(x) → sin(x).
#include <algebra/expr/expr.hpp>

#include <functional>
#include <memory>
#include <vector>

namespace algebra::detail::trig_rewrite {

// (duplicated from trig_reduce.hpp — the two direction files stay
// independent; same precedent as isqrt in expr_eval/domain_eval)
auto collect_mul_factors_x(const Expr& n, std::vector<const Expr*>& out)
    -> void;

auto is_number_x(const Expr& e, std::int64_t v) -> bool;

// arg is 2·u with u a single non-numeric factor? (2·2 does not expand.)
auto is_two_times(const Expr& arg, const Expr** u) -> bool;

}  // namespace algebra::detail::trig_rewrite

namespace algebra {

// One bottom-up pass of the fixed table (trig.hpp).
[[nodiscard]] auto trig_expand(UExpr e) -> UExpr;

}  // namespace algebra
