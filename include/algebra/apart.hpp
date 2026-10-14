#pragma once
// ── Apart: partial fraction decomposition ─────────────────────────────────────
// apart(1/(x*(x+1))) → 1/x - 1/(x+1)
//
// Full general algorithm:
//   1. Extract (num, den) via try_to_rational_form.
//   2. Factor den into irreducible linear + quadratic factors over Q.
//   3. Set up partial fraction ansatz terms for each factor's powers.
//   4. Solve the resulting linear system over Q (Gaussian elimination).
//   5. Build the result as a sum of (numerator_poly / factor^power) terms.

#include <algebra/expand.hpp>
#include <algebra/expr.hpp>
#include <algebra/polynomial.hpp>
#include <algebra/polynomial_from.hpp>
#include <algebra/polynomial_ops.hpp>
#include <algebra/rational_extract.hpp>
#include <algebra/simplify.hpp>

#include <algorithm>
#include <cstdint>
#include <memory>
#include <numeric>
#include <vector>

namespace algebra {
namespace detail {
namespace apart {

using polynomial::CoefficientMap;
using polynomial::Monomial;

// Find all rational roots of a univariate polynomial (rational root theorem).
[[nodiscard]] inline auto rational_roots(const CoefficientMap& poly,
                                         const std::string& var)
    -> std::vector<Rational> {
    // Extract coefficient vector [a_0, ..., a_n] (univariate check).
    std::vector<Rational> coeffs;
    int max_deg = 0;
    for (const auto& [mon, c] : poly) {
        (void)c;
        if (mon.size() > 1) return {};  // multivariate
        auto it = mon.find(var);
        if (it != mon.end()) max_deg = std::max(max_deg, static_cast<int>(it->second));
    }
    coeffs.resize(max_deg + 1, Rational{0});
    for (const auto& [mon, c] : poly) {
        auto it = mon.find(var);
        int deg = (it != mon.end()) ? static_cast<int>(it->second) : 0;
        coeffs[deg] = c;
    }
    if (coeffs.empty() || coeffs.back() == Rational{0})
        return {};

    // Rational root theorem: p | a_0 (numerator), q | a_n (numerator).
    // If a_0 == 0, then 0 is always a root.
    auto divisors = [](std::int64_t v) -> std::vector<std::int64_t> {
        std::vector<std::int64_t> d;
        auto av = v < 0 ? -v : v;
        if (av == 0) return {0};
        for (std::int64_t i = 1; i * i <= av; ++i) {
            if (av % i == 0) { d.push_back(i); if (i != av / i) d.push_back(av / i); }
        }
        return d;
    };

    auto pf = divisors(coeffs[0].numerator());
    auto qf = divisors(coeffs.back().numerator());
    if (qf.empty()) qf = {1};

    // Evaluate polynomial at x.
    auto eval = [&](Rational x) -> Rational {
        Rational r{0};
        for (std::size_t i = 0; i <= static_cast<std::size_t>(max_deg); ++i) {
            Rational xk{1};
            for (std::int64_t k = 0; k < static_cast<std::int64_t>(i); ++k)
                xk = xk * x;
            r = r + coeffs[i] * xk;
        }
        return r;
    };

    std::vector<Rational> roots;
    for (auto p : pf) {
        for (auto q : qf) {
            for (std::int64_t sign : {1, -1}) {
                Rational cand{sign * p, q};
                if (eval(cand) == Rational{0})
                    roots.push_back(cand);
            }
        }
    }
    // Deduplicate.
    std::sort(roots.begin(), roots.end(), [](const Rational& a, const Rational& b) {
        return a.numerator() * b.denominator() < b.numerator() * a.denominator();
    });
    roots.erase(std::unique(roots.begin(), roots.end(),
                            [](const Rational& a, const Rational& b) {
                                return a.numerator() * b.denominator()
                                       == b.numerator() * a.denominator();
                            }), roots.end());
    return roots;
}

// Divide a univariate polynomial by (x - r); return the quotient.
// Returns an empty map if (x - r) is not a factor.
[[nodiscard]] inline auto divide_by_linear(CoefficientMap poly,
                                           Rational r, const std::string& var)
    -> CoefficientMap {
    CoefficientMap divisor;
    polynomial::add_term(divisor, Monomial{{var, 1}}, Rational{1});
    polynomial::add_term(divisor, Monomial{}, -r);

    auto [q, rem] = poly_ops::divide(poly, divisor);
    if (!rem.empty())
        return {};  // not a factor
    return q;
}

// Factor a polynomial into linear factors + a remaining part.
struct FactorInfo {
    CoefficientMap poly;
    std::int64_t multiplicity;
    Rational lead_coeff;
};

[[nodiscard]] inline auto factor_univariate(CoefficientMap poly, const std::string& var)
    -> std::vector<FactorInfo> {
    std::vector<FactorInfo> factors;
    CoefficientMap rest = std::move(poly);

    for (int round = 0; round < 64 && !rest.empty(); ++round) {
        auto roots = rational_roots(rest, var);
        if (roots.empty()) break;
        bool found = false;
        for (auto& r : roots) {
            auto q = divide_by_linear(rest, r, var);
            if (!q.empty()) {
                FactorInfo fi;
                CoefficientMap factor;
                polynomial::add_term(factor, Monomial{{var, 1}}, Rational{1});
                polynomial::add_term(factor, Monomial{}, -r);
                fi.poly = std::move(factor);
                fi.multiplicity = 1;
                fi.lead_coeff = Rational{1};
                factors.push_back(std::move(fi));
                rest = std::move(q);
                found = true;
                break;
            }
        }
        if (!found) break;
    }

    // Remaining polynomial (irreducible quadratic or higher).
    // Skip non-zero constants (unit factors don't contribute to partial fractions).
    if (!rest.empty()) {
        bool is_unit = (rest.size() == 1 && rest.begin()->first.empty());
        if (!is_unit) {
            FactorInfo fi;
            fi.poly = std::move(rest);
            fi.multiplicity = 1;
            fi.lead_coeff = poly_ops::leading_coeff(fi.poly);
            factors.push_back(std::move(fi));
        }
    }
    return factors;
}

// Solve A * x = b. A may be rectangular (rows >= cols).
// Returns nullopt if inconsistent or singular.
[[nodiscard]] inline auto solve_linear_system(std::vector<std::vector<Rational>> A,
                                               std::vector<Rational> b)
    -> std::optional<std::vector<Rational>> {
    auto n_rows = A.size();
    auto n_cols = (n_rows > 0) ? A[0].size() : 0;
    if (n_rows == 0 || n_rows != b.size() || n_rows < n_cols)
        return std::nullopt;
    for (auto& row : A)
        if (row.size() != n_cols) return std::nullopt;

    // Gaussian elimination with partial pivoting.
    for (std::size_t col = 0; col < n_cols; ++col) {
        std::size_t pivot = col;
        for (std::size_t r = col + 1; r < n_rows; ++r)
            if (A[r][col] != Rational{0}) { pivot = r; break; }
        if (A[pivot][col] == Rational{0})
            return std::nullopt;
        if (pivot != col) {
            std::swap(A[pivot], A[col]);
            std::swap(b[pivot], b[col]);
        }
        auto inv = Rational{1} / A[col][col];
        for (std::size_t j = col; j < n_cols; ++j) A[col][j] = A[col][j] * inv;
        b[col] = b[col] * inv;
        for (std::size_t r = 0; r < n_rows; ++r) {
            if (r == col) continue;
            auto factor = A[r][col];
            if (factor == Rational{0}) continue;
            for (std::size_t j = col; j < n_cols; ++j)
                A[r][j] = A[r][j] - factor * A[col][j];
            b[r] = b[r] - factor * b[col];
        }
    }
    // Check consistency of extra rows (overdetermined case).
    for (std::size_t r = n_cols; r < n_rows; ++r) {
        if (b[r] != Rational{0})
            return std::nullopt;  // inconsistent
    }
    return b;  // solution in first n_cols entries (b has n_rows entries)
}

// Get degree of a monic factor in var.
[[nodiscard]] inline auto factor_degree(const CoefficientMap& f, const std::string& var)
    -> int {
    for (const auto& [mon, c] : f) {
        (void)c;
        auto it = mon.find(var);
        if (it != mon.end() && it->second > 0)
            return static_cast<int>(it->second);
    }
    return 0;
}

}  // namespace apart
}  // namespace detail

// ── Public API ─────────────────────────────────────────────────────────────────

[[nodiscard]] inline auto apart(std::unique_ptr<Expr> e) -> std::unique_ptr<Expr> {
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
    std::unique_ptr<Expr> result;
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
