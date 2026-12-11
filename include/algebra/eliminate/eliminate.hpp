#pragma once
// ── Variable Elimination ─────────────────────────────────────────────────────
// Eliminates one or more variables from a system of equations, returning the
// constraint on the remaining variables.
//
// Strategy (per eliminated variable):
//   1. Substitution: find an equation linear in the target, isolate,
//      substitute into all others.
//   2. Quadratic combination: when no equation is linear but two are
//      quadratic in the target, eliminate by cross-multiplication.
//   3. Resultant: when the two most economical equations are polynomial in
//      the target (degrees ≥ 1, total ≤ 6) and every other equation is free
//      of it, the Sylvester determinant (resultant) of the pair is the
//      eliminant; the pair is replaced by that single constraint (or by a
//      contradiction, or dropped entirely when the resultant is
//      identically zero).
//   4. Disjunction distribution: eliminate independently through each Or branch.
//
// Example:
//   eliminate(parse_condition("x + y == 10 && x - y == 4"), {"y"})
//   → x == 7
//
//   eliminate(parse_condition("x^2 + y^2 == 25 && y == x + 1"), {"y"})
//   → x^2 + x - 12 == 0
//
//   eliminate(parse_condition("x^3 + y^2 == 1 && x*y == x + y"), {"y"})
//   → resultant in x only (no substitution or quadratic pair applies)
#include <algebra/manipulation/manipulation.hpp>
// Needed by the declarations below: they speak in Condition terms (UCond), and this is
// where those come from. Removing it looked safe under a bare -fsyntax-only probe and was
// not -- module gating macros change what resolves in a real build (see CMakeLists).


#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <algebra/condition/condition.hpp>
#include <algebra/expr/expr.hpp>

namespace algebra {

// ── Result ──────────────────────────────────────────────────────────────────

struct EliminateResult {
    UCond condition;
    bool complete = true;
    std::string method;
};

// ── Internal ─────────────────────────────────────────────────────────────────

namespace detail {
namespace eliminate {

// Everything below this line speaks in IDENTITIES (Var = a resolved SymbolId), not
// names: the module resolves the caller's text once at its public entry point and
// never decodes it back for comparison (CORE_TEXT_INVENTORY.md §4). These are detail
// declarations shared across TUs, not public API.

// Does the expression contain the variable?
[[nodiscard]] auto has_var(const Expr& e, Var target) -> bool;

// Is the expression at most linear in `var`?
// Children not containing `var` are trivially at-most-linear (degree 0).
[[nodiscard]] auto is_linear_in(const Expr& e, Var target) -> bool;

// Split E into (coeff * var + rest). Returns nullopt if var doesn't appear.
struct LinearSplit {
    UExpr coeff;
    UExpr rest;
};

[[nodiscard]] auto split_linear(const Expr& e, Var target)
    -> std::optional<LinearSplit>;

// Equation side: lhs - rhs for an Eq atom.
[[nodiscard]] auto equation_side(const Condition& c) -> UExpr;

// Flatten a conjunction of equations into a list of (lhs - rhs) expressions.
// Returns false (and leaves `out` empty) if the condition contains
// non-equation atoms that cannot be expressed as polynomial sides.
[[nodiscard]] auto to_equation_list(const Condition& c,
                                    std::vector<UExpr>& out)
    -> bool;

// Rebuild a Condition from equation sides.
[[nodiscard]] auto from_equation_list(std::vector<UExpr>& eqs)
    -> UCond;

// Eliminate one variable from a list of equation sides (moved in/out).
// When `via_resultant` is non-null it is set to true when the elimination
// was carried out by the resultant path (Sylvester determinant).
[[nodiscard]] auto eliminate_one(
    std::vector<UExpr> eqs,
    Var target,
    bool* via_resultant = nullptr)
    -> std::vector<UExpr>;

// Coefficients of E as a univariate polynomial in `var`, ascending powers
// [c_0, ..., c_n] (Expr trees, possibly symbolic). nullopt when E is not a
// polynomial in `var` (division by `var`, a var-bearing application, a
// non-integer exponent of `var`, or a product of two var-bearing factors).
[[nodiscard]] auto poly_coeffs_in(const Expr& e, Var target)
    -> std::optional<std::vector<UExpr>>;

// Sylvester matrix of two coefficient vectors (ascending powers) in the
// eliminated variable; null entries are zero.
[[nodiscard]] auto sylvester_matrix(const std::vector<UExpr>& a,
                                    const std::vector<UExpr>& b)
    -> std::vector<std::vector<UExpr>>;

// Determinant by full permutation expansion (factorial — no division; exact
// over the coefficient ring).
[[nodiscard]] auto determinant_of(std::vector<std::vector<UExpr>> m)
    -> UExpr;

// Resultant of two polynomials (coefficient vectors in the same variable)
// = ± lc product · ∏ evaluation — the eliminant in the other variables.
[[nodiscard]] auto resultant_of(const std::vector<UExpr>& a,
                                const std::vector<UExpr>& b)
    -> UExpr;

// Resultant path: replace a pair of polynomial equations in `var`
// (degrees ≥ 1, total ≤ 6, all other equations var-free) by their
// Sylvester determinant (or a contradiction / nothing). nullopt when the
// path does not apply.
[[nodiscard]] auto try_resultant(
    std::vector<UExpr>& eqs,
    Var target)
    -> std::optional<std::vector<UExpr>>;

// Recursive driver.
[[nodiscard]] auto eliminate_inner(
    UCond system,
    std::vector<std::string> vars)
    -> EliminateResult;

}  // namespace eliminate
}  // namespace detail

// ── Public entry point ───────────────────────────────────────────────────────

[[nodiscard]] auto eliminate(UCond system,
                             std::vector<std::string> vars)
    -> EliminateResult;

}  // namespace algebra
