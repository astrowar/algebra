#pragma once
#include <algebra/expr.hpp>
#include <algebra/manipulation.hpp>
#include <algebra/solve_detail.hpp>   // SolveResult + term-classification
#include <algebra/solve_solvers.hpp>  // per-degree solvers (linear/quadratic/higher)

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
//        - Degree ≥ 3: rational root theorem (numeric coeffs only; symbolic → Unknown)
//
// Coefficients are Expr trees, so symbolic parameters work:
//   solve(a*x + b == 0, x) → x = -b/a
//
// SolveResult, term-classification and the per-degree solvers live in
// <algebra/solve_detail.hpp> and <algebra/solve_solvers.hpp> (internal).

// ── Main entry point ──────────────────────────────────────────────────────────

// Solve expr = 0 for `var`. Coefficients may be symbolic (parameter expressions).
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
            return detail::solve::solve_linear(std::move(coeffs[1]), std::move(coeffs[0]));
        if (degree == 2)
            return detail::solve::solve_quadratic(std::move(coeffs[2]),
                                                   std::move(coeffs[1]),
                                                   std::move(coeffs[0]));
        return detail::solve::solve_higher(std::move(coeffs));
    } catch (const std::runtime_error&) {
        // Non-polynomial input (function calls, division by variable, etc.)
        SolveResult r;
        r.status = SolveStatus::Unknown;
        r.method = "not polynomial";
        return r;
    }
}

// ── Verify a root by substitution (uses replace + evaluate) ───────────────────

[[nodiscard]] inline auto verify_root(const Expr& expr, std::string_view var,
                                      NumValue value) -> bool {
    auto clone = expr.clone();
    auto substituted = replace(std::move(clone), var, Expr::number(value));
    return substituted->evaluate() == NumValue{std::int64_t{0}};
}

// ── Linear system solver (Cramer's rule, 2x2) ─────────────────────────────────
// Solves a 2x2 linear system of equations for two variables. Each equation is
// of the form expr = 0 (all terms on one side). The system must be linear in
// the solve variables; coefficients may be symbolic (parameter expressions).
//
// Example:
//   solve_system({x + y - 6a - 3b, -2*x + y - 9a}, {"x", "y"})
//   → x = -a + b, y = 7a + 2b
//
[[nodiscard]] inline auto solve_system(std::vector<std::unique_ptr<Expr>> equations,
                                        std::vector<std::string> vars)
    -> std::map<std::string, std::unique_ptr<Expr>> {
    if (equations.size() != 2 || vars.size() != 2)
        throw std::runtime_error{"solve_system: only 2x2 linear systems supported"};

    // Extract linear coefficients from each equation.
    auto eq1 = detail::solve::extract_linear_eq(*equations[0], vars);
    auto eq2 = detail::solve::extract_linear_eq(*equations[1], vars);

    // Helper: get coefficient of a variable (0 if absent).
    auto get_coeff = [&](const detail::solve::LinearEq& eq, const std::string& v)
        -> std::unique_ptr<Expr> {
        auto it = eq.coeffs.find(v);
        if (it == eq.coeffs.end()) return Expr::number_int(0);
        return it->second->clone();
    };

    // Equation i: a_i1*x + a_i2*y = b_i  where b_i = -constant_i
    auto a11 = get_coeff(eq1, vars[0]);
    auto a12 = get_coeff(eq1, vars[1]);
    auto b1 = Expr::neg(eq1.constant->clone());

    auto a21 = get_coeff(eq2, vars[0]);
    auto a22 = get_coeff(eq2, vars[1]);
    auto b2 = Expr::neg(eq2.constant->clone());

    // Cramer's rule:
    //   det = a11*a22 - a21*a12
    //   x   = (b1*a22 - b2*a12) / det
    //   y   = (a11*b2 - a21*b1)  / det
    //
    // a11..a22 are moved into det; b1/b2 each appear in two numerators.
    // Clone each coefficient once for its second (or first) use-site so no
    // unique_ptr is ever moved twice.
    auto a11_y  = a11->clone();  // y_num
    auto a12_x  = a12->clone();  // x_num
    auto a21_y  = a21->clone(); // y_num
    auto a22_x  = a22->clone(); // x_num
    auto b1_y   = b1->clone();  // y_num
    auto b2_x   = b2->clone();  // x_num

    auto det = Expr::sub(Expr::mul(std::move(a11), std::move(a22)),
                         Expr::mul(std::move(a21), std::move(a12)));
    auto det_clone = det->clone();

    auto x_num = Expr::sub(Expr::mul(std::move(b1), std::move(a22_x)),
                           Expr::mul(std::move(b2_x), std::move(a12_x)));
    auto y_num = Expr::sub(Expr::mul(std::move(a11_y), std::move(b2)),
                           Expr::mul(std::move(a21_y), std::move(b1_y)));

    // Reduce Div(tree, Number) by expanding the tree, then canceling
    // each numeric leaf against the denominator.
    auto reduce_by_number = [](std::unique_ptr<Expr> e) -> std::unique_ptr<Expr> {
        if (e->op != Expr::Op::Div) return e;
        if (e->rhs->op != Expr::Op::Number || e->rhs->is_one()) return e;
        if (e->lhs->op != Expr::Op::Add && e->lhs->op != Expr::Op::Sub)
            return algebra::simplify(std::move(e));

        auto di = e->rhs->num.as_int();
        if (!di || *di == 0) return algebra::simplify(std::move(e));
        auto den = e->rhs->clone();

        // Expand numerator: distribute Mul(Number, Add/Sub) into flat terms.
        auto num = algebra::expand(std::move(e->lhs));

        auto try_cancel = [&](std::unique_ptr<Expr> num_part, std::unique_ptr<Expr> other)
            -> std::optional<std::unique_ptr<Expr>> {
            if (num_part->op != Expr::Op::Number) return std::nullopt;
            auto ni = num_part->num.as_int();
            if (!ni || *ni % *di != 0) return std::nullopt;
            auto q = *ni / *di;
            if (q == 1) return std::make_optional(std::move(other));
            if (q == -1) return std::make_optional(Expr::neg(std::move(other)));
            return std::make_optional(Expr::mul(Expr::number_int(q), std::move(other)));
        };

        auto reduce_leaf = [&](std::unique_ptr<Expr> term) -> std::unique_ptr<Expr> {
            if (term->op == Expr::Op::Neg && term->lhs
                && term->lhs->op == Expr::Op::Mul) {
                auto inner = std::move(term->lhs);
                if (inner->lhs->op == Expr::Op::Number) {
                    auto n = inner->lhs->clone();
                    auto o = inner->rhs->clone();
                    auto r = try_cancel(std::move(inner->lhs), std::move(inner->rhs));
                    if (r) return Expr::neg(std::move(*r));
                    return Expr::neg(Expr::div(Expr::mul(std::move(n), std::move(o)),
                                             den->clone()));
                } else if (inner->rhs->op == Expr::Op::Number) {
                    auto n = inner->rhs->clone();
                    auto o = inner->lhs->clone();
                    auto r = try_cancel(std::move(inner->rhs), std::move(inner->lhs));
                    if (r) return Expr::neg(std::move(*r));
                    return Expr::neg(Expr::div(Expr::mul(std::move(o), std::move(n)),
                                             den->clone()));
                }
                return Expr::neg(Expr::div(std::move(inner), den->clone()));
            }
            if (term->op == Expr::Op::Mul) {
                if (term->lhs->op == Expr::Op::Number) {
                    auto n = term->lhs->clone();
                    auto o = term->rhs->clone();
                    auto r = try_cancel(std::move(term->lhs), std::move(term->rhs));
                    if (r) return std::move(*r);
                    return Expr::div(Expr::mul(std::move(n), std::move(o)), den->clone());
                }
                if (term->rhs->op == Expr::Op::Number) {
                    auto n = term->rhs->clone();
                    auto o = term->lhs->clone();
                    auto r = try_cancel(std::move(term->rhs), std::move(term->lhs));
                    if (r) return std::move(*r);
                    return Expr::div(Expr::mul(std::move(o), std::move(n)), den->clone());
                }
            }
            if (term->op == Expr::Op::Number) {
                auto ti = term->num.as_int();
                if (ti && *ti % *di == 0) return Expr::number_int(*ti / *di);
            }
            return Expr::div(std::move(term), den->clone());
        };

        auto rec = [&](auto&& self, std::unique_ptr<Expr> node) -> std::unique_ptr<Expr> {
            if (node->op == Expr::Op::Add || node->op == Expr::Op::Sub) {
                auto op = node->op;
                auto l = self(self, std::move(node->lhs));
                auto r = self(self, std::move(node->rhs));
                return (op == Expr::Op::Add)
                    ? Expr::add(std::move(l), std::move(r))
                    : Expr::sub(std::move(l), std::move(r));
            }
            return reduce_leaf(std::move(node));
        };
        return algebra::simplify(rec(rec, std::move(num)));
    };

    auto x = reduce_by_number(algebra::simplify(Expr::div(std::move(x_num), std::move(det))));
    auto y = reduce_by_number(algebra::simplify(Expr::div(std::move(y_num), std::move(det_clone))));

    std::map<std::string, std::unique_ptr<Expr>> result;
    result[vars[0]] = std::move(x);
    result[vars[1]] = std::move(y);
    return result;
}

} // namespace algebra
