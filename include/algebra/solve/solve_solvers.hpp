#pragma once
// ── Equation solver — per-degree solvers ─────────────────────────────────────
// solve_linear / solve_quadratic / solve_higher. Coefficients are Expr trees,
// which allows symbolic (parameter) coefficients. When all coefficients are
// simple Number leaves, a fast-path uses the existing numeric logic.
// Internal: include <algebra/solve.hpp>.
//
#include <algebra/expr/expr.hpp>
#include <algebra/numeric/numeric.hpp>
#include <algebra/simplify/simplify.hpp>
#include <algebra/solve/solve_detail.hpp>

#include <cmath>
#include <cstdint>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace algebra {

// ── Solvers by degree ─────────────────────────────────────────────────────────
namespace detail {
namespace solve {

// Helper: check if all coefficients are simple Number leaves.
[[nodiscard]] auto all_numeric(const std::vector<UExpr>& coeffs) -> bool;

// ── Linear: a*x + b = 0 → x = -b/a ───────────────────────────────────────────

auto solve_linear(UExpr a, UExpr b)
    -> SolveResult;

// ── Quadratic: a*x² + b*x + c = 0 ────────────────────────────────────────────

// Forward declaration: numeric version (NumValue coefficients).
auto solve_quadratic_numeric(NumValue a, NumValue b, NumValue c) -> SolveResult;

// Symbolic version: works with Expr coefficients.
auto solve_quadratic(UExpr a, UExpr b,
                     UExpr c) -> SolveResult;

// Numeric quadratic solver (NumValue coefficients).
auto solve_quadratic_numeric(NumValue a, NumValue b, NumValue c) -> SolveResult;

// ── Cubic (Cardano) and quartic (Ferrari) numeric solvers ─────────────────
// Real roots of a*c^3 + b*c^2 + d*c + e = 0 / a*c^3 + b*c^2 + d*c + e = 0
// (NumValue coefficients; exact rational/integer coefficients produce exact
// roots when they snap to integers, otherwise 12-digit real roots).
// Status: Finite when at least one real root, None when there are none.

auto solve_cubic_numeric(NumValue a, NumValue b, NumValue c, NumValue d)
    -> SolveResult;

auto solve_quartic_numeric(NumValue a, NumValue b, NumValue c, NumValue d,
                           NumValue e) -> SolveResult;

// ── Higher degree: rational root theorem + synthetic division ─────────────────

auto solve_higher(std::vector<UExpr> coeffs) -> SolveResult;

}  // namespace solve
}  // namespace detail
}  // namespace algebra
