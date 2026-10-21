#pragma once
// ── TrigReduce — fixed trig relation table, reducing direction ──────────────
// Pure one-pass bottom-up rewrite (no domain machinery, no budgets, no
// trailing simplify): only the pre-defined relations of the table in
// trig.hpp fire; every other node is left untouched. Each rewrite is an
// identity on the original tree's domain (e.g. tan u · cos u = sin u where
// tan is defined); a lone tan(x) stays tan(x) (TR-08).
#include <algebra/expr/expr.hpp>
#include <algebra/matching/matching.hpp>

#include <functional>
#include <memory>
#include <vector>

namespace algebra::detail::trig_rewrite {

// Flatten nested Mul into a leaf-factor list (Add has its own twin below).
auto collect_mul_factors(const Expr& n, std::vector<const Expr*>& out) -> void;

auto collect_add_factors(const Expr& n, std::vector<const Expr*>& out) -> void;

auto is_number(const Expr& e, std::int64_t v) -> bool;

// f is Apply(name, [arg])? Captures the single argument in `arg`.
auto is_apply(const Expr& f, const char* name, const Expr** arg) -> bool;

// f is base²? Captures the base in `base`.
auto is_sq(const Expr& f, const Expr** base) -> bool;

// Build 2·u, folding a numeric prefix: 2·(k·w) → (2k)·w — so the table's
// sin(2u) target prints sin(6x) for u = 3x (TR-02), not sin(2 * (3x)).
auto two_of(const Expr& u) -> UExpr;

// (6) 2·tan(u) / (1 + tan(u)²) → sin(2u)          (TR-01, TR-02, TR-09)
auto reduce_tan_double(UExpr& n) -> bool;

// (5) 1 / (1 + tan(u)²) → cos(u)²                      (TR-07)
auto reduce_pyth_den(UExpr& n) -> bool;

// (7) tan(u)·cos(u) → sin(u)                             (TR-06)
auto reduce_tan_cancel(UExpr& n) -> bool;

// (1) sin(u)² + cos(u)² → 1                               (TR-03)
auto reduce_pyth_add(UExpr& n) -> bool;

// (2)/(3) 2·sin(u)·cos(u) → sin(2u);  sin(u)·cos(u) → sin(2u)/2
//                                                (TR-04, TR-05)
auto reduce_das_mul(UExpr& n) -> bool;

// (4) cos(u)² − sin(u)² → cos(2u);  sin(u)² − cos(u)² → −cos(2u)   (TR-10)
auto reduce_dad_sub(UExpr& n) -> bool;

}  // namespace algebra::detail::trig_rewrite

namespace algebra {

// One bottom-up pass of the fixed table (trig.hpp). Outputs never re-match
// a table rule, so a single pass is a fixed point of the table.
[[nodiscard]] auto trig_reduce(UExpr e) -> UExpr;

}  // namespace algebra
