#pragma once
// ── Equation solver — internal machinery ──────────────────────────────────────
// SolveResult + term classification (via matching) used by solve(). Split per
// concern (each header ≤ 200 lines); the per-degree solvers live in
// <algebra/solve_solvers.hpp>. Internal: include <algebra/solve.hpp>.
//
#include <algebra/solve/solve_result.hpp>
#include <algebra/solve/root_store.hpp>


#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace algebra {

// ── Term classification via matching ──────────────────────────────────────────

namespace detail {
namespace solve {

// Extract the bound sub-expression as a cloned Expr (symbolic coefficient).
[[nodiscard]] auto binding_as_expr(const Expr& e)
    -> std::optional<UExpr>;

// Extract a NumValue from an Expr if it is a Number leaf.
[[nodiscard]] auto expr_as_num(const Expr& e) -> std::optional<NumValue>;

// Classify a single term by inspecting the expression tree directly.
// Returns (coefficient expression, degree).
//
//   1. a * x^n  → coeff = a, degree = n   (n >= 2)
//   2. x^n      → coeff = 1, degree = n   (n >= 2)
//   3. a * x    → coeff = a, degree = 1
//   4. x        → coeff = 1, degree = 1
//   5. a        → coeff = a, degree = 0
//
// Handles Mul operands in any order (simplify may reorder them).
//
// `target` is a RESOLVED identity (see symbol_store.hpp), not a name: the module
// resolves the text once at its boundary and every test below is an integer
// compare. The core never compares decoded names — CORE_TEXT_INVENTORY.md §4.
struct TermInfo {
    UExpr coeff;
    // int64, the width the tree stores exponents at. This field indexes the
    // dense coefficient vector built below; read as an `int` it wrapped (an
    // exponent of 2^31 came back negative) and the vector was indexed out of
    // range — a segfault reachable from solve(x^2147483648).
    std::int64_t degree = 0;
};

// Ceiling on the degree solve() will accept, stated once. solve() represents a
// polynomial as a dense coefficient vector [c_0 .. c_n], so its ceiling is a
// memory bound rather than a mathematical one; above it the input is refused
// (reported as "not polynomial") instead of allocated.
inline constexpr std::int64_t kMaxSolveDegree = 4096;

[[nodiscard]] auto classify_term(const Expr& term, Var target)
    -> std::optional<TermInfo>;

// Walk the Add tree (any associativity) and extract all (coeff, degree) pairs.
auto walk_add_tree(const Expr& node, Var target,
                   std::vector<TermInfo>& out) -> bool;

// ── Polynomial coefficient extraction ─────────────────────────────────────────

// Returns [c_0, c_1, ..., c_n] where c_i is the coefficient of x^i as an
// Expr. Returns nullopt when the input is not a univariate polynomial in `var`
// or its degree exceeds kMaxSolveDegree (the no-exceptions stand-in for the
// old throw; callers report "not polynomial").
[[nodiscard]] auto polynomial_coefficients(UExpr expr,
                                           Var target)
    -> std::optional<std::vector<UExpr>>;

// ── Multi-variable linear term classification ─────────────────────────────────

// A LINEAR SYSTEM RESOLVED ONCE: the caller's variable names become identities
// (Var = SymbolId) at the module boundary, and every comparison below is an integer
// test (P4 / CORE_TEXT_INVENTORY.md §4). Coefficients are stored BY SLOT — the index
// into that list — which is both cheaper than a name-keyed map and unambiguous:
// keying by TEXT could not tell "the constant term" from a variable whose name is
// the empty string.
struct LinearTerm {
    UExpr coeff;
    static constexpr std::size_t kNoSlot = static_cast<std::size_t>(-1);
    // Which variable of the system this coefficient belongs to; kNoSlot = constant.
    std::size_t slot = kNoSlot;
};

[[nodiscard]] auto classify_linear_term(const Expr& term,
                                        const std::vector<Var>& targets)
    -> std::optional<LinearTerm>;

auto walk_linear_add_tree(const Expr& node,
                          const std::vector<Var>& targets,
                          std::vector<LinearTerm>& out) -> bool;

// ── Linear equation extraction ────────────────────────────────────────────────

struct LinearEq {
    // Dense coefficients, index i ↔ targets[i]; entries past the highest present
    // degree-slot may be null (= zero coefficient).
    std::vector<UExpr> coeffs;
    UExpr constant;
};

[[nodiscard]] auto extract_linear_eq(const Expr& expr,
                                     const std::vector<Var>& targets)
    -> LinearEq;

}  // namespace solve
}  // namespace detail
}  // namespace algebra
