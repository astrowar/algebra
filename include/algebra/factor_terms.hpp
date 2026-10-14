#pragma once
// ── Factor terms: extract the greatest common monomial factor ─────────────────
// factor_terms(6*x^2 + 9*x, "x") → 3 * x * (2*x + 3)
//
// Unlike factor() (which attempts algebraic factoring), factor_terms only
// extracts the GCD of all monomial coefficients and the minimum variable
// power shared by every term.

#include <algebra/expand.hpp>
#include <algebra/expr.hpp>
#include <algebra/polynomial.hpp>
#include <algebra/polynomial_from.hpp>
#include <algebra/simplify.hpp>

#include <algorithm>
#include <memory>
#include <string_view>

namespace algebra {

[[nodiscard]] inline auto factor_terms(std::unique_ptr<Expr> e, std::string_view var)
    -> std::unique_ptr<Expr> {
    using NV = NumValue;
    auto expanded = expand(std::move(e));

    detail::polynomial::CoefficientMap m;
    if (!detail::polynomial::try_to_polynomial(*expanded, m))
        return expanded;

    if (m.empty())
        return expanded;

    const std::string v{var};

    // 1. GCD of all coefficients.
    Rational coeff_gcd{1};
    for (const auto& [mon, c] : m) {
        if (c == Rational{0}) continue;
        if (coeff_gcd == Rational{1}) {
            coeff_gcd = c;
        } else {
            // Rational GCD: gcd(n1,n2) / lcm(d1,d2)
            auto gcd_int = [](std::int64_t a, std::int64_t b) -> std::int64_t {
                if (a < 0) a = -a;
                if (b < 0) b = -b;
                while (b != 0) { auto t = b; b = a % b; a = t; }
                return a;
            };
            auto n1 = coeff_gcd.numerator(), n2 = c.numerator();
            auto d1 = coeff_gcd.denominator(), d2 = c.denominator();
            auto gn = gcd_int(n1, n2);
            auto ld = (d1 == 0 || d2 == 0) ? 0 : d1 / gcd_int(d1, d2) * d2;
            if (ld == 0) ld = 1;
            coeff_gcd = Rational{gn, ld};
        }
    }

    // 2. Minimum exponent of `var` across all monomials.
    int min_deg = 0;
    bool first = true;
    for (const auto& [mon, c] : m) {
        (void)c;
        auto it = mon.find(v);
        int deg = (it != mon.end()) ? static_cast<int>(it->second) : 0;
        if (first) { min_deg = deg; first = false; }
        else min_deg = std::min(min_deg, deg);
    }

    // If no factoring needed (GCD=1 and min_deg=0), return unchanged.
    if (coeff_gcd == Rational{1} && min_deg == 0)
        return expanded;

    // 3. Build the factored-out prefix: coeff_gcd * var^min_deg
    std::unique_ptr<Expr> prefix;
    if (coeff_gcd != Rational{1}) {
        auto neg = (coeff_gcd < Rational{0});
        auto abs_c = neg ? -coeff_gcd : coeff_gcd;
        prefix = Expr::number(NV{abs_c});
        if (neg) prefix = Expr::neg(std::move(prefix));
    }
    if (min_deg > 0) {
        auto xv = Expr::variable(v);
        auto varpow = (min_deg == 1)
            ? std::move(xv)
            : Expr::pow(std::move(xv), Expr::number(NV{min_deg}));
        prefix = prefix
            ? Expr::mul(std::move(prefix), std::move(varpow))
            : std::move(varpow);
    }

    // 4. Build the remaining polynomial (each monomial shifted down by min_deg).
    detail::polynomial::CoefficientMap rest;
    for (auto& [mon, c] : m) {
        detail::polynomial::Monomial new_mon = mon;
        if (min_deg > 0) {
            auto it = new_mon.find(v);
            if (it != new_mon.end()) {
                it->second -= min_deg;
                if (it->second == 0) new_mon.erase(it);
            }
        }
        detail::polynomial::add_term(rest, new_mon, c / coeff_gcd);
    }

    auto inner = detail::polynomial::from_polynomial(rest);
    if (!prefix)
        return simplify(std::move(inner));
    return simplify(Expr::mul(std::move(prefix), std::move(inner)));
}

}  // namespace algebra
