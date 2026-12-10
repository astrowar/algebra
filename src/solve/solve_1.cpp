// ── Definitions for <algebra/solve.hpp> (compiled once, not per TU)───────────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/solve/solve.hpp>
#include <algebra/solve/solve_solvers.hpp>

#include <algorithm>
#include <cstdint>
#include <map>
#include <optional>
#include <string_view>
#include <vector>

namespace algebra {

auto solve(UExpr expr, std::string_view var)
    -> SolveResult {
    auto simplified = simplify(std::move(expr));

    // Trivial constant
    if (simplified->op == Expr::Op::Number) {
        SolveResult r;
        if (simplified->num() == NumValue{std::int64_t{0}}) {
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

    // Non-polynomial input (function calls, division by variable, etc.) is
    // reported, not thrown: polynomial_coefficients returns nullopt.
    auto coeffs = detail::solve::polynomial_coefficients(simplified->clone(), var);
    if (!coeffs) {
        SolveResult r;
        r.status = SolveStatus::Unknown;
        r.method = "not polynomial";
        return r;
    }
    // coeffs.size() is bounded by detail::solve::kMaxSolveDegree + 1.
    const std::size_t degree = coeffs->size() - 1;

    if (degree == 0) {
        SolveResult r;
        r.status = SolveStatus::None;
        r.roots.push_back("no solution");
        r.method = "constant";
        return r;
    }
    if (degree == 1)
        return detail::solve::solve_linear(std::move((*coeffs)[1]), std::move((*coeffs)[0]));
    if (degree == 2)
        return detail::solve::solve_quadratic(std::move((*coeffs)[2]),
                                             std::move((*coeffs)[1]),
                                             std::move((*coeffs)[0]));
    return detail::solve::solve_higher(std::move(*coeffs));
}

auto verify_root(const Expr& expr, std::string_view var,
                 NumValue value) -> bool {
    auto clone = expr.clone();
    auto substituted = replace(std::move(clone), var, Expr::number(value));
    return substituted->evaluate() == NumValue{std::int64_t{0}};
}
}  // namespace algebra
