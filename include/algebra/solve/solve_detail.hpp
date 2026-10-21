#pragma once
// ── Equation solver — internal machinery ──────────────────────────────────────
// SolveResult + term classification (via matching) used by solve(). Split per
// concern (each header ≤ 200 lines); the per-degree solvers live in
// <algebra/solve_solvers.hpp>. Internal: include <algebra/solve.hpp>.
//
#include <algebra/expr/expr.hpp>
#include <algebra/matching/matching.hpp>
#include <algebra/parser/parser.hpp>

#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace algebra {

// ── Result ────────────────────────────────────────────────────────────────────

enum class SolveStatus { Finite, All, None, Partial, Unknown };

struct SolveResult {
    SolveStatus                        status = SolveStatus::Unknown;
    std::vector<UExpr> expr_roots;  // symbolic roots (Phase E)
    std::vector<std::string> roots;                 // legacy string roots
    std::string method;

    [[nodiscard]] auto solved() const -> bool {
        return status != SolveStatus::Unknown;
    }
};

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
struct TermInfo {
    UExpr coeff;
    int      degree = 0;
};

[[nodiscard]] auto classify_term(const Expr& term, std::string_view var)
    -> std::optional<TermInfo>;

// Walk the Add tree (any associativity) and extract all (coeff, degree) pairs.
auto walk_add_tree(const Expr& node, std::string_view var,
                   std::vector<TermInfo>& out) -> bool;

// ── Polynomial coefficient extraction ─────────────────────────────────────────

// Returns [c_0, c_1, ..., c_n] where c_i is the coefficient of x^i as an Expr.
[[nodiscard]] auto polynomial_coefficients(UExpr expr,
                                           std::string_view var)
    -> std::vector<UExpr>;

// ── Multi-variable linear term classification ─────────────────────────────────

struct LinearTerm {
    UExpr coeff;
    std::string var;  // empty = constant
};

[[nodiscard]] auto classify_linear_term(const Expr& term,
                                        const std::vector<std::string>& vars)
    -> std::optional<LinearTerm>;

auto walk_linear_add_tree(const Expr& node,
                          const std::vector<std::string>& vars,
                          std::vector<LinearTerm>& out) -> bool;

// ── Linear equation extraction ────────────────────────────────────────────────

struct LinearEq {
    std::map<std::string, UExpr> coeffs;
    UExpr constant;
};

[[nodiscard]] auto extract_linear_eq(const Expr& expr,
                                     const std::vector<std::string>& vars)
    -> LinearEq;

}  // namespace solve
}  // namespace detail
}  // namespace algebra
