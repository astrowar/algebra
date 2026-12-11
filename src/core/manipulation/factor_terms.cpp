// ── Definitions for <algebra/factor_terms.hpp> (compiled once, not per TU)────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/manipulation/factor_terms.hpp>
#include <algebra/polynomial/polynomial.hpp>
#include <algebra/manipulation/expand.hpp>

#include "core/numeric/numeric_detail.hpp"
#include "core/polynomial/polynomial_detail.hpp"

#include <algorithm>
#include <cstdint>
#include <memory>
#include <string_view>

namespace algebra {

auto factor_terms(UExpr e, std::string_view var)
    -> UExpr {
    using NV = NumValue;
    auto expanded = expand(std::move(e));

    detail::polynomial::CoefficientMap m;
    if (!detail::polynomial::try_to_polynomial(*expanded, m))
        return expanded;

    if (m.empty())
        return expanded;

    const SymbolId v = find_symbol(var);   // nome -> identidade, UMA vez (borda)

    // 1. GCD of all coefficients, through the one int-safe rational GCD
    //    (detail::numeric::rational_gcd — it refuses rather than wrapping).
    //    The first non-zero coefficient seeds the GCD and keeps its sign, which
    //    is what lets a negative common factor be pulled out. The loop used to
    //    re-seed whenever the running GCD reached 1, so gcd(3,5,7) came back as
    //    whichever coefficient the map order put last, and a factor of that size
    //    was pulled out of a primitive polynomial (3x² + 5x + 7 → 3·(x² + 5/3·x
    //    + 7/3)). A GCD is a lower bound over all coefficients, never a re-read.
    Rational coeff_gcd{0};
    bool seeded = false;
    for (const auto& [mon, c] : m) {
        if (c == Rational{0}) continue;
        coeff_gcd = seeded ? detail::numeric::rational_gcd(coeff_gcd, c) : c;
        seeded = true;
    }
    if (!seeded) return expanded;   // no non-zero coefficient to factor

    // 2. Minimum exponent of `var` across all monomials, read at int64 width:
    //    the value indexes nothing, it becomes a tree exponent and a shift of the
    //    map, so narrowing it to `int` would wrap an exponent that the tree can
    //    hold (see R24).
    std::int64_t min_deg = 0;
    bool first = true;
    for (const auto& [mon, c] : m) {
        (void)c;
        const std::int64_t deg = detail::polynomial::degree_of_var(mon, v);
        if (first) { min_deg = deg; first = false; }
        else min_deg = std::min(min_deg, deg);
    }

    // If no factoring needed (GCD=1 and min_deg=0), return unchanged.
    if (coeff_gcd == Rational{1} && min_deg == 0)
        return expanded;

    // 3. Build the factored-out prefix: coeff_gcd * var^min_deg
    UExpr prefix;
    if (coeff_gcd != Rational{1}) {
        auto neg = (coeff_gcd < Rational{0});
        auto abs_c = neg ? -coeff_gcd : coeff_gcd;
        prefix = Expr::number(NV{abs_c});
        if (neg) prefix = Expr::neg(std::move(prefix));
    }
    if (min_deg > 0) {
        auto xv = Expr::variable(name_of(v));   // borda: identidade -> no da arvore
        auto varpow = (min_deg == 1)
            ? std::move(xv)
            : Expr::pow(std::move(xv), Expr::number(NV{min_deg}));
        prefix = prefix
            ? Expr::mul(std::move(prefix), std::move(varpow))
            : std::move(varpow);
    }

    // 4. Build the remaining polynomial (each monomial shifted down by min_deg).
    detail::polynomial::CoefficientMap rest;
    bool overflow = false;
    for (auto& [mon, c] : m) {
        detail::polynomial::Monomial new_mon = mon;
        if (min_deg > 0) {
            auto it = new_mon.find(v);
            if (it != new_mon.end()) {
                it->second -= min_deg;
                if (it->second == 0) new_mon.erase(it);
            }
        }
        if (!detail::polynomial::add_term(rest, new_mon, c / coeff_gcd)) {
            overflow = true;   // Rational overflow: no honest factorisation
            break;
        }
    }
    if (overflow) return expanded;

    auto inner = detail::polynomial::from_polynomial(rest);
    if (!prefix)
        return simplify(std::move(inner));
    return simplify(Expr::mul(std::move(prefix), std::move(inner)));
}
}  // namespace algebra
