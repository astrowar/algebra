// ── Definitions for <algebra/solve.hpp> (compiled once, not per TU)───────────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include "core/solve/solve_detail.hpp"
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
    // THE boundary: text becomes an identity once, here. Everything below the
    // public entry point compares SymbolIds, never decoded names (P4).
    const Var target = find_var(var);
    auto simplified = simplify(std::move(expr));

    // Trivial constant
    if (simplified->op == Expr::Op::Number) {
        SolveResult r;
        if (simplified->num() == NumValue{std::int64_t{0}}) {
            r.status = SolveStatus::All;   // the status says it; no text
            r.method = SolveMethod::Identity;
        } else {
            r.status = SolveStatus::None;
            r.method = SolveMethod::Constant;
        }
        return r;
    }

    // Non-polynomial input (function calls, division by variable, etc.) is
    // reported, not thrown: polynomial_coefficients returns nullopt.
    auto coeffs = detail::solve::polynomial_coefficients(simplified->clone(), target);
    if (!coeffs) {
        SolveResult r;
        r.status = SolveStatus::Unknown;
        r.method = SolveMethod::NotPolynomial;
        return r;
    }
    // coeffs.size() is bounded by detail::solve::kMaxSolveDegree + 1.
    const std::size_t degree = coeffs->size() - 1;

    if (degree == 0) {
        SolveResult r;
        r.status = SolveStatus::None;
        r.method = SolveMethod::Constant;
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
// Display names for the method codes — the reporting layer's table. Codes are
// what the engine speaks; these strings exist only at the print boundary and
// are never parsed back.
auto to_string(SolveMethod m) -> std::string_view {
    switch (m) {
        case SolveMethod::Unknown:              return "unknown";
        case SolveMethod::Identity:             return "identity";
        case SolveMethod::Constant:             return "constant";
        case SolveMethod::NotPolynomial:        return "not polynomial";
        case SolveMethod::Linear:               return "linear";
        case SolveMethod::Quadratic:            return "quadratic";
        case SolveMethod::QuadraticSymbolic:    return "quadratic (symbolic)";
        case SolveMethod::DegenerateQuadratic:  return "degenerate quadratic (a = 0)";
        case SolveMethod::QuadraticIrrational:  return "quadratic (irrational)";
        case SolveMethod::RationalRoot:         return "rational_root";
        case SolveMethod::NoRationalRoots:      return "no rational roots";
        case SolveMethod::SymbolicCoefficients: return "symbolic coefficients";
        case SolveMethod::BeyondCardanoFerrari: return "beyond Cardano/Ferrari";
        case SolveMethod::CoefficientOverflow:  return "coefficient overflow";
        case SolveMethod::Cubic:                return "cubic (cardano)";
        case SolveMethod::DegenerateCubic:      return "degenerate cubic (a = 0 or overflow)";
        case SolveMethod::Quartic:              return "quartic (ferrari)";
        case SolveMethod::DegenerateQuartic:    return "degenerate quartic (a = 0 or overflow)";
        case SolveMethod::ContentGcdDividedOut: return "content-gcd divided out";
    }
    return {};
}

}  // namespace algebra
