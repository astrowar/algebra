#pragma once
// ── Polynomial coefficient extraction ─────────────────────────────────────────
// Public wrappers over the internal try_to_polynomial machinery:
//   is_polynomial(e)         → bool
//   coefficient(e, var, n)  → optional<NumValue>
//   coefficient_list(e, var) → vector<NumValue> [a_0, ..., a_n]

#include <algebra/expand.hpp>
#include <algebra/expr.hpp>
#include <algebra/polynomial.hpp>

#include <optional>
#include <string_view>
#include <vector>

namespace algebra {

// True when `e` is a polynomial (no function calls, no division by variables,
// no negative/fractional exponents, no Real coefficients).
[[nodiscard]] inline auto is_polynomial(const Expr& e) -> bool {
    detail::polynomial::CoefficientMap m;
    return detail::polynomial::try_to_polynomial(e, m);
}

// Extract the coefficient of var^n in the polynomial `e`.
// Returns nullopt if e is not a polynomial or the degree is absent.
[[nodiscard]] inline auto coefficient(const Expr& e, std::string_view var,
                                       int n) -> std::optional<NumValue> {
    detail::polynomial::CoefficientMap m;
    if (!detail::polynomial::try_to_polynomial(e, m))
        return std::nullopt;
    const std::string v{var};
    detail::polynomial::Monomial target{{v, static_cast<std::int64_t>(n)}};
    auto it = m.find(target);
    if (it == m.end()) return std::nullopt;
    return NumValue{it->second};
}

// All coefficients [a_0, a_1, ..., a_n] in ascending degree of `var`.
// Returns empty vector if e is not a univariate polynomial in var.
[[nodiscard]] inline auto coefficient_list(const Expr& e, std::string_view var)
    -> std::vector<NumValue> {
    detail::polynomial::CoefficientMap m;
    if (!detail::polynomial::try_to_polynomial(e, m))
        return {};
    const std::string v{var};
    // Find max degree in `var`.
    int max_deg = 0;
    for (const auto& [mon, c] : m) {
        (void)c;
        auto it = mon.find(v);
        if (it != mon.end())
            max_deg = std::max(max_deg, static_cast<int>(it->second));
        // If the monomial involves other variables, it's not univariate.
        for (const auto& [name, d] : mon)
            if (name != v)
                return {};
    }
    std::vector<NumValue> result(max_deg + 1, NumValue{std::int64_t{0}});
    for (const auto& [mon, c] : m) {
        auto it = mon.find(v);
        int deg = (it != mon.end()) ? static_cast<int>(it->second) : 0;
        result[deg] = NumValue{c};
    }
    return result;
}

}  // namespace algebra
