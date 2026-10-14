#pragma once
#include <algebra/expr.hpp>
#include <algebra/manipulation.hpp>
#include <algebra/solve_detail.hpp>   // SolveResult + internal term-classification
#include <algebra/solve_solvers.hpp>  // per-degree solvers (linear/quadratic/higher)

#include <algorithm>
#include <cstdint>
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
//   4. Build coefficient vector [a_0, a_1, ..., a_n]
//   5. Solve by degree:
//        - Degree 0: trivial
//        - Degree 1: linear formula
//        - Degree 2: quadratic formula (exact for Int/Rational, double for Real)
//        - Degree ≥ 3: rational root theorem + synthetic division
//
// SolveResult, term-classification and the per-degree solvers live in
// <algebra/solve_detail.hpp> (internal).

// ── Coefficient vector construction ──────────────────────────────────────────

namespace detail {
namespace solve {
// Returns [a_0, a_1, ..., a_n] where a_i is the coefficient of x^i.
[[nodiscard]] inline auto polynomial_coefficients(std::unique_ptr<Expr> expr,
                                                  std::string_view var)
    -> std::vector<NumValue> {
    auto simplified = algebra::simplify(std::move(expr));

    // Trivial: single number
    std::vector<TermInfo> terms;
    if (simplified->op == Expr::Op::Number) {
        terms.push_back({simplified->num, 0});
    } else {
        if (!walk_add_tree(*simplified, var, terms))
            throw std::runtime_error{"solve: cannot parse expression as univariate polynomial"};
    }

    if (terms.empty()) return {NumValue{std::int64_t{0}}};

    int max_deg = 0;
    for (auto& t : terms) max_deg = std::max(max_deg, t.degree);

    std::vector<NumValue> coeffs(max_deg + 1, NumValue{std::int64_t{0}});
    for (auto& t : terms) coeffs[t.degree] += t.coeff;

    // Trim leading zeros
    while (coeffs.size() > 1 && coeffs.back() == NumValue{std::int64_t{0}})
        coeffs.pop_back();
    return coeffs;
}
}  // namespace solve
}  // namespace detail

// ── Main entry point ──────────────────────────────────────────────────────────

// Solve expr = 0 for `var`.
[[nodiscard]] inline auto solve(std::unique_ptr<Expr> expr, std::string_view var)
    -> SolveResult {
    auto simplified = simplify(std::move(expr));

    // Trivial constant
    if (simplified->op == Expr::Op::Number) {
        SolveResult r;
        if (simplified->num == NumValue{std::int64_t{0}}) {
            r.status = SolveStatus::All;
            r.roots.push_back("all x");
            r.method = "identity";
        } else {
            r.status = SolveStatus::None;
            r.roots.push_back("no solution");
            r.method = "constant";
        }
        return r;
    }

    try {
        auto coeffs = detail::solve::polynomial_coefficients(simplified->clone(), var);
        int degree = static_cast<int>(coeffs.size()) - 1;

        if (degree == 0) {
            SolveResult r;
            r.status = SolveStatus::None;
            r.roots.push_back("no solution");
            r.method = "constant";
            return r;
        }
        if (degree == 1)
            return detail::solve::solve_linear(coeffs[1], coeffs[0]);
        if (degree == 2)
            return detail::solve::solve_quadratic(coeffs[2], coeffs[1], coeffs[0]);
        return detail::solve::solve_higher(std::move(coeffs));
    } catch (const std::runtime_error&) {
        // Non-polynomial input (function calls, division by variable, etc.)
        SolveResult r;
        r.status = SolveStatus::Unknown;
        r.method = "not polynomial";
        return r;
    }
}

// ── Verify a root by substitution (uses replace + evaluate) ──────────────────

[[nodiscard]] inline auto verify_root(const Expr& expr, std::string_view var,
                                      NumValue value) -> bool {
    auto clone = expr.clone();
    auto substituted = replace(std::move(clone), var, Expr::number(value));
    return substituted->evaluate() == NumValue{std::int64_t{0}};
}

} // namespace algebra
