// ── Integration Engine v2 — exact rational/polynomial square roots (§2.02 #11 phi detector) ──────────────────────────────────────────
// Split de engine.cpp (PLANO_DIVISAO_ARQUIVOS.md lote 1): movimento puro — corpos
// originais; namespace anônimo -> algebra::engine::detail (engine_detail.hpp).
#include "core/polynomial/polynomial_detail.hpp"
#include <algebra/integration_engine/engine.hpp>
#include "core/integration_engine/engine_detail.hpp"

#include <algebra/derivative/derivative.hpp>
#include <algebra/equality/equality_check.hpp>
#include <algebra/funclib/funclib.hpp>
#include <algebra/matching/matching.hpp>
#include <algebra/simplify/simplify.hpp>
#include <algebra/manipulation/together.hpp>
#include <algebra/manipulation/cancel.hpp>
#include <algebra/manipulation/apart.hpp>
#include <algebra/manipulation/expand.hpp>
#include <algebra/manipulation/product_pairs.hpp>
#include <algebra/polynomial/polynomial.hpp>
#include <algebra/polynomial/polynomial_from.hpp>

#include <cstdint>
#include <cmath>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace algebra::engine {
namespace detail {
// Exact polynomial square root: φ with φ² = Q, or nullopt when Q is not a perfect
// square over ℚ (odd degree, non-square leading coefficient, or a non-exact step).
// Written out because the recognisers need φ itself, not just its existence.
auto poly_square_root(const CoefficientMap& q, std::string_view var) -> std::optional<CoefficientMap> {
    const int deg = poly_degree(q, var);
    if (deg < 0 || (deg % 2) != 0)
        return std::nullopt;
    const int half = deg / 2;
    // Leading coefficient of φ: an exact rational square root of q's leading one.
    Rational lead{0};
    for (const auto& [mon, c] : q) {
        if (static_cast<int>(detail::polynomial::degree_of_var(mon, var)) == deg)
            lead = c;
    }
    const auto sl = exact_rational_sqrt(lead);
    if (!sl || *sl == Rational{0})
        return std::nullopt;

    CoefficientMap phi;
    if (!detail::polynomial::add_term(phi, mono_pow(var, half), *sl))
        return std::nullopt;
    // Match coefficients from the top down: q_{half+k} = 2·φ_half·φ_k + (known terms).
    for (int k = half - 1; k >= 0; --k) {
        Rational target{0};
        for (const auto& [mon, c] : q) {
            if (static_cast<int>(detail::polynomial::degree_of_var(mon, var)) == half + k)
                target = c;
        }
        Rational acc{0};
        for (int i = k + 1; i < half; ++i) {
            Rational ci{0}, cj{0};
            for (const auto& [mon, c] : phi)
                if (static_cast<int>(detail::polynomial::degree_of_var(mon, var)) == i)
                    ci = c;
            for (const auto& [mon, c] : phi)
                if (static_cast<int>(detail::polynomial::degree_of_var(mon, var)) == half + k - i)
                    cj = c;
            acc = acc + ci * cj;
        }
        const auto ck = (target - acc) / (Rational{2} * (*sl));
        if (!detail::polynomial::add_term(phi, mono_pow(var, k), ck))
            return std::nullopt;
    }
    // Verify by multiplication: a wrong φ must never reach confirmed().
    auto sq = detail::polynomial::mul_map(phi, phi);
    if (!sq || *sq != q)
        return std::nullopt;
    return phi;
}

// ── §2.02 formula #17, general coefficients ────────────────────────────────
// ∫ f'/(p² + q²f²) dx = (1/pq)·arctan(qf/p).  The unit case (1/(1+x²)) already
// lives in atan_rule; this generalises to exact rational p, q with integrand
// C·f': den = p² + k·f², num = C·f'. p and q are demanded EXACT (perfect-square
// rationals up to 10¹²); an irrational scale declines honestly rather than
// smuggling a Real coefficient into an exact pipeline.

// Exact rational square root, bounded trial search; nullopt when not a perfect
// square within the bound or when negative.
auto exact_rational_sqrt(Rational r) -> std::optional<Rational> {
    auto n = r.numerator();
    auto d = r.denominator();
    if (n < 0 || d <= 0)
        return std::nullopt;
    auto isqrt_bounded = [](std::int64_t v, std::optional<std::int64_t>& out) -> bool {
        if (v > 1'000'000'000'000LL)
            return false; // beyond the search bound: honest refusal
        std::int64_t a = static_cast<std::int64_t>(std::sqrt(static_cast<double>(v)));
        while (a > 0 && a * a > v)
            --a;
        while ((a + 1) * (a + 1) <= v && (a + 1) <= 1'000'000)
            ++a;
        if (a * a == v) {
            out = a;
            return true;
        }
        return false;
    };
    std::optional<std::int64_t> sn, sd;
    if (!isqrt_bounded(n, sn) || !isqrt_bounded(d, sd))
        return std::nullopt;
    return Rational{*sn, *sd};
}

} // namespace detail
} // namespace algebra::engine
