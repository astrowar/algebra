// ── Definitions for <algebra/apart.hpp> (compiled once, not per TU)───────────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/manipulation/apart.hpp>

#include <algorithm>
#include <cstdint>
#include <memory>
#include <numeric>
#include <vector>

namespace algebra {

auto apart(UExpr e) -> UExpr {
    using CoefficientMap = detail::polynomial::CoefficientMap;
    using Monomial = detail::polynomial::Monomial;
    using detail::polynomial::add_term;
    using detail::polynomial::mul_map;
    using detail::poly_ops::divide;
    using detail::poly_ops::leading_coeff;
    (void)leading_coeff;

    // Extract (num, den).
    detail::rational::RationalForm rf;
    if (!detail::rational::try_to_rational_form(*e, rf))
        return e;

    // If den is 1, no partial fractions needed.
    if (rf.den.size() == 1
        && rf.den.begin()->first.empty()
        && rf.den.begin()->second == Rational{1})
        return simplify(detail::polynomial::from_polynomial(rf.num));

    // Find the main variable (first variable appearing in den).
    std::string var;
    for (const auto& [mon, c] : rf.den) {
        (void)c;
        if (!mon.empty()) { var = mon.begin()->first; break; }
    }
    if (var.empty())
        return simplify(detail::polynomial::from_polynomial(rf.num));

    // Check den is univariate in `var`.
    for (const auto& [mon, c] : rf.den) {
        (void)c;
        if (mon.size() > 1)
            return e;  // multivariate: return unchanged
        for (const auto& [name, d] : mon)
            if (name != var)
                return e;
    }

    // Factor the denominator.
    auto factors = detail::apart::factor_univariate(rf.den, var);
    if (factors.empty())
        return simplify(detail::polynomial::from_polynomial(rf.num));

    // Count total number of unknowns.
    int total_unknowns = 0;
    int total_degree = 0;
    for (const auto& f : factors) {
        int d = detail::apart::factor_degree(f.poly, var);
        if (d < 1) d = 1;
        total_unknowns += static_cast<int>(f.multiplicity) * d;
        total_degree += static_cast<int>(f.multiplicity) * d;
    }

    int num_eqs = total_degree + 1;
    if (num_eqs <= 0 || total_unknowns <= 0)
        return simplify(detail::polynomial::from_polynomial(rf.num));

    // Enumerate unknowns.
    struct UnknownRef {
        int factor_idx;
        int power;
        int coeff_deg;
    };
    std::vector<UnknownRef> unknowns;
    for (std::size_t fi = 0; fi < factors.size(); ++fi) {
        auto d = detail::apart::factor_degree(factors[fi].poly, var);
        if (d < 1) d = 1;
        for (std::int64_t p = 1; p <= factors[fi].multiplicity; ++p)
            for (int m = 0; m < d; ++m)
                unknowns.push_back({static_cast<int>(fi), static_cast<int>(p), m});
    }

    int n_unknowns = static_cast<int>(unknowns.size());
    if (n_unknowns != total_unknowns)
        return e;

    // Build the linear system: after cross-multiplying by den,
    // num = sum_j (A_j * (den / f_j^power))
    // Equate coefficients of x^0, ..., x^total_degree.
    std::vector<std::vector<Rational>> A(num_eqs, std::vector<Rational>(n_unknowns, Rational{0}));
    std::vector<Rational> b(num_eqs, Rational{0});

    // RHS: coefficients of num.
    for (const auto& [mon, c] : rf.num) {
        auto it = mon.find(var);
        int deg = (it != mon.end()) ? static_cast<int>(it->second) : 0;
        if (deg < num_eqs)
            b[deg] = c;
    }

    // LHS: for each unknown, compute its contribution to each degree.
    for (int ui = 0; ui < n_unknowns; ++ui) {
        auto& ur = unknowns[ui];
        auto& f = factors[ur.factor_idx];

        // Compute f^power.
        CoefficientMap fp = f.poly;
        for (std::int64_t i = 1; i < ur.power; ++i) {
            auto prod = detail::polynomial::mul_map(fp, f.poly);
            if (prod) fp = std::move(*prod);
        }

        // den / f^power (should be exact for valid factors).
        auto [qp, rem] = detail::poly_ops::divide(rf.den, fp);
        if (!rem.empty())
            return e;  // not actually a factor

        // Unknown at coefficient m contributes x^m * qp to the numerator.
        for (const auto& [mon, c] : qp) {
            auto it = mon.find(var);
            int deg_qp = (it != mon.end()) ? static_cast<int>(it->second) : 0;
            int target = deg_qp + ur.coeff_deg;
            if (target < num_eqs)
                A[target][ui] += c;
        }
    }

    // Solve.
    auto x = detail::apart::solve_linear_system(std::move(A), std::move(b));
    if (!x)
        return e;  // singular: cannot decompose

    // Build the result.
    UExpr result;
    for (std::size_t ui = 0; ui < unknowns.size(); ++ui) {
        if ((*x)[ui] == Rational{0}) continue;
        auto& ur = unknowns[ui];
        auto& f = factors[ur.factor_idx];

        // Build numerator: single term x^coeff_deg * c.
        CoefficientMap num_poly;
        detail::polynomial::add_term(num_poly, Monomial{{var, ur.coeff_deg}}, (*x)[ui]);

        // Build f^power.
        CoefficientMap fp = f.poly;
        for (std::int64_t i = 1; i < ur.power; ++i) {
            auto prod = detail::polynomial::mul_map(fp, f.poly);
            if (prod) fp = std::move(*prod);
        }

        auto num_expr = detail::polynomial::from_polynomial(num_poly);
        auto den_expr = detail::polynomial::from_polynomial(fp);
        auto term = Expr::div(std::move(num_expr), std::move(den_expr));
        if (!result)
            result = std::move(term);
        else
            result = Expr::add(std::move(result), std::move(term));
    }

    if (!result)
        return simplify(detail::polynomial::from_polynomial(rf.num));
    return simplify(std::move(result));
}
}  // namespace algebra
