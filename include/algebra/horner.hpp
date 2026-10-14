#pragma once
// ── Horner form: nested multiplication layout ──────────────────────────────────
// horner_form(x^3 + 2x^2 + 3x + 4, "x") → ((x + 2) * x + 3) * x + 4
//
// For a univariate polynomial [a_0, a_1, ..., a_n] in var, builds:
//   a_n, then (a_n * var + a_{n-1}), then (... * var + a_{n-2}), ...
// Multivariate: the coefficients are sub-polynomials in other variables
// (reconstructed via from_polynomial on the grouped sub-maps).

#include <algebra/expand.hpp>
#include <algebra/expr.hpp>
#include <algebra/polynomial.hpp>
#include <algebra/polynomial_from.hpp>
#include <algebra/simplify.hpp>

#include <algorithm>
#include <map>
#include <memory>
#include <string_view>
#include <vector>

namespace algebra {

[[nodiscard]] inline auto horner_form(std::unique_ptr<Expr> e, std::string_view var)
    -> std::unique_ptr<Expr> {
    using NV = NumValue;
    using CoefficientMap = detail::polynomial::CoefficientMap;
    using Monomial = detail::polynomial::Monomial;

    auto expanded = expand(std::move(e));
    CoefficientMap m;
    if (!detail::polynomial::try_to_polynomial(*expanded, m))
        return expanded;
    if (m.empty())
        return expanded;

    const std::string v{var};

    // Find max degree in `var`.
    int max_deg = 0;
    for (const auto& [mon, c] : m) {
        (void)c;
        auto it = mon.find(v);
        if (it != mon.end())
            max_deg = std::max(max_deg, static_cast<int>(it->second));
    }

    // Group by degree in `var`; each group is a polynomial in other vars.
    std::vector<CoefficientMap> by_deg(max_deg + 1);
    for (const auto& [mon, c] : m) {
        Monomial rest;
        int deg = 0;
        for (const auto& [name, d] : mon) {
            if (name == v) deg = static_cast<int>(d);
            else rest.emplace(name, d);
        }
        detail::polynomial::add_term(by_deg[deg], rest, c);
    }

    // Build nested: start from highest degree.
    std::unique_ptr<Expr> acc;
    for (int d = max_deg; d >= 0; --d) {
        auto coeff = detail::polynomial::from_polynomial(by_deg[d]);
        if (!acc) {
            acc = std::move(coeff);
        } else {
            auto var_node = (d - 1 >= 0)
                ? Expr::variable(v)
                : Expr::variable(v);
            auto mul = Expr::mul(std::move(acc), std::move(var_node));
            acc = Expr::add(std::move(mul), std::move(coeff));
        }
    }

    return simplify(std::move(acc));
}

}  // namespace algebra
