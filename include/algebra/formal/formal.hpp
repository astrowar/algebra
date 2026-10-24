#pragma once
// ── Formal conversions and relaxed rewrites (TODO_FUNCOES_CAS §1) ──────────────
// Standalone, bounded term rewrites in the style of trig_reduce / trig_expand:
// pure bottom-up structural passes with no domain machinery, no budgets beyond
// termination, and no claim of completeness. Each is a *formal* identity on its
// home domain — the point is a controlled transformation, not a proof step —
// so they deliberately sit beside the strict equality layer rather than inside
// it (a relaxed rule here never poisons the rigorous engine).
//
//   PowerExpand  log(a^b) -> b·log(a);  (ab)^c -> a^c·b^c;  (a^b)^c -> a^(bc)
//   TrigToExp    sin/cos (and hyperbolic) -> Euler exponential form
//   ExpToTrig    the inverse: Euler exponential form -> sin/cos
//   ExpandAll    expand() taken to a fixpoint, distributing under Pow
//
#include <algebra/expr/expr.hpp>

namespace algebra {

// Relax power/log rewrites, ignoring multivariate branch cuts:
//   Pow(Pow(a, b), c)      ->  Pow(a, b·c)
//   Pow(Mul(a, b), c)      ->  Pow(a, c) · Pow(b, c)      (c a inteiro)
//   log(Pow(a, b))         ->  b · log(a)
// One bottom-up pass; every other node is left untouched.
[[nodiscard]] auto PowerExpand(UExpr e) -> UExpr;

// Euler form, one bottom-up pass. sin/cos become expressions in exp(i·u) /
// exp(−i·u) (the imaginary unit is the symbol `i`); sinh/cosh in exp(u)/exp(−u).
[[nodiscard]] auto TrigToExp(UExpr e) -> UExpr;

// Inverse of TrigToExp: recognise the Euler shapes and fold them back to
// sin(u)/cos(u) (and sinh/cosh). A node that is not an exact Euler form is
// left untouched.
[[nodiscard]] auto ExpToTrig(UExpr e) -> UExpr;

// expand() to a fixpoint, also distributing a small integer power over an
// already-expanded base, so (A+B)^n and nested sums reach a stable form.
// Bounded: at most kExpandAllSteps passes; returns where it stops.
[[nodiscard]] auto ExpandAll(UExpr e) -> UExpr;

}  // namespace algebra
