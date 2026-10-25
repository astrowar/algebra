#pragma once
#include <algebra/expr/expr.hpp>
#include <algebra/manipulation/manipulation.hpp>
#include <algebra/solve/solve_detail.hpp>   // SolveResult + term-classification
#include <algebra/solve/solve_solvers.hpp>  // per-degree solvers (linear/quadratic/higher)

#include <algorithm>
#include <cstdint>
#include <map>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace algebra {

// ── Equation Solver ───────────────────────────────────────────────────────────
// Solves univariate polynomial equations of the form expr = 0.
//
// Strategy (uses the system's matching + manipulation infrastructure):
//   1. Simplify → canonical form (terms sorted by degree desc, left-leaning Add tree)
//   2. Walk the Add tree to isolate individual terms
//   3. For each term, use match() to extract (coefficient, degree):
//        - match against  var^n      → coeff = 1, degree = n
//        - match against  a * var^n  → coeff = a, degree = n
//        - match against  a * var    → coeff = a, degree = 1
//        - match against  a          → coeff = a, degree = 0
//   4. Build coefficient vector [c_0, c_1, ..., c_n] (Expr trees, possibly symbolic)
//   5. Solve by degree:
//        - Degree 0: trivial
//        - Degree 1: linear formula  x = -c0/c1
//        - Degree 2: quadratic formula (symbolic if any coeff is non-Number)
//        - Degree ≥ 3: rational-root theorem + synthetic division (numeric
//          coeffs only; symbolic → Unknown); a leftover quadratic factor is
//          then solved by the exact quadratic solver, completing the solve
//          (all real roots: rational, irrational, or none in the factor).
//
// Coefficients are Expr trees, so symbolic parameters work:
//   solve(a*x + b == 0, x) → x = -b/a
//
// SolveResult, term-classification and the per-degree solvers live in
// <algebra/solve_detail.hpp> and <algebra/solve_solvers.hpp> (internal).

// ── Main entry point ──────────────────────────────────────────────────────────

// Solve expr = 0 for `var`. Coefficients may be symbolic (parameter expressions).
[[nodiscard]] auto solve(UExpr expr, std::string_view var)
    -> SolveResult;

// ── Verify a root by substitution (uses replace + evaluate) ───────────────────

[[nodiscard]] auto verify_root(const Expr& expr, std::string_view var,
                               NumValue value) -> bool;

// ── Linear system solver (Cramer's rule, 2x2) ─────────────────────────────────
// Solves a 2x2 linear system of equations for two variables. Each equation is
// of the form expr = 0 (all terms on one side). The system must be linear in
// the solve variables; coefficients may be symbolic (parameter expressions).
//
// Example:
//   solve_system({x + y - 6a - 3b, -2*x + y - 9a}, {"x", "y"})
//   → x = -a + b, y = 7a + 2b
//
[[nodiscard]] auto solve_system(std::vector<UExpr> equations,
                                std::vector<std::string> vars,
                                std::string* err = nullptr)
    -> std::map<std::string, UExpr>;

} // namespace algebra
