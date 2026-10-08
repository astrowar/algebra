#pragma once
#include <algebra/expr.hpp>
#include <algebra/manipulation.hpp>
#include <algebra/solve_detail.hpp>   // SolveResult + internal term-classification
#include <algebra/solve_solvers.hpp>  // per-degree solvers (linear/quadratic/higher)

#include <algorithm>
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
//        - Degree 2: quadratic formula (exact for int/Rational)
//        - Degree ≥ 3: rational root theorem + synthetic division
//
// SolveResult, term-classification and the per-degree solvers live in
// <algebra/solve_detail.hpp> (internal).

// ── Coefficient vector construction ──────────────────────────────────────────

// Returns [a_0, a_1, ..., a_n] where a_i is the coefficient of x^i.
template <Numeric N>
[[nodiscard]] auto polynomial_coefficients(std::unique_ptr<Expr<N>> expr,
                                            std::string_view var) -> std::vector<N> {
    auto simplified = simplify(std::move(expr));

    // Trivial: single number
    std::vector<detail::TermInfo<N>> terms;
    if (simplified->op == Expr<N>::Op::Number) {
        terms.push_back({simplified->value, 0});
    } else {
        if (!detail::walk_add_tree(*simplified, var, terms))
            throw std::runtime_error{"solve: cannot parse expression as univariate polynomial"};
    }

    if (terms.empty()) return {N{0}};

    int max_deg = 0;
    for (auto& t : terms) max_deg = std::max(max_deg, t.degree);

    std::vector<N> coeffs(max_deg + 1, N{0});
    for (auto& t : terms) coeffs[t.degree] += t.coeff;

    // Trim leading zeros
    while (coeffs.size() > 1 && coeffs.back() == N{0})
        coeffs.pop_back();
    return coeffs;
}

// ── Main entry point ──────────────────────────────────────────────────────────

// Solve expr = 0 for `var`.
template <Numeric N>
[[nodiscard]] auto solve(std::unique_ptr<Expr<N>> expr, std::string_view var) -> SolveResult {
    auto simplified = simplify(std::move(expr));

    // Trivial constant
    if (simplified->op == Expr<N>::Op::Number) {
        if (simplified->value == N{0})
            return {true, {"all x"}, "identity"};
        return {true, {"no solution"}, "constant"};
    }

    auto coeffs = polynomial_coefficients<N>(simplified->clone(), var);
    int degree = static_cast<int>(coeffs.size()) - 1;

    if (degree == 0)
        return {true, {"no solution"}, "constant"};
    if (degree == 1)
        return detail::solve_linear(coeffs[1], coeffs[0]);
    if (degree == 2)
        return detail::solve_quadratic(coeffs[2], coeffs[1], coeffs[0]);
    return detail::solve_higher(std::move(coeffs));
}

// ── Verify a root by substitution (uses replace + evaluate) ──────────────────

template <Numeric N>
[[nodiscard]] auto verify_root(const Expr<N>& expr, std::string_view var, N value) -> bool {
    auto clone = expr.clone();
    auto substituted = replace(std::move(clone), var, Expr<N>::number(value));
    return substituted->evaluate() == N{0};
}

} // namespace algebra
