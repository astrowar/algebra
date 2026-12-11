// ── Definitions for <algebra/apart.hpp> (compiled once, not per TU)───────────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include "core/polynomial/polynomial_detail.hpp"
#include <algebra/manipulation/apart.hpp>
#include <algebra/polynomial/dense_poly.hpp>
#include <algebra/polynomial/polynomial_ops.hpp>
#include <algebra/polynomial/polynomial_gcd.hpp>

#include <algorithm>
#include <cstdint>
#include <memory>
#include <numeric>
#include <vector>

namespace algebra::detail::apart {

auto rational_roots(const CoefficientMap& poly,
                    const std::string& var)
    -> std::vector<Rational> {
    // Extract coefficient vector [a_0, ..., a_n] (univariate check).
    std::vector<Rational> coeffs;
    for (const auto& [mon, c] : poly) {
        (void)c;
        if (mon.size() > 1) return {};  // multivariate
    }
    // The coefficient vector is indexed by degree, so the int64 degree gets its
    // ceiling decided here, next to the resize it guards.
    const std::int64_t max_deg = detail::polynomial::degree_in_var(poly, var);
    if (max_deg > kDefaultMaxPolyDegree) return {};
    coeffs.resize(static_cast<std::size_t>(max_deg) + 1, Rational{0});
    for (const auto& [mon, c] : poly)
        coeffs[static_cast<std::size_t>(detail::polynomial::degree_of_var(mon, var))] = c;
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

auto divide_by_linear(CoefficientMap poly,
                      Rational r, const std::string& var)
    -> CoefficientMap {
    CoefficientMap divisor;
    if (!polynomial::add_term(divisor, Monomial{{var, 1}}, Rational{1}) ||
        !polynomial::add_term(divisor, Monomial{}, -r))
        return {};  // coefficient overflow: report "not a factor"

    auto [q, rem] = poly_ops::divide(poly, divisor);
    if (!rem.empty())
        return {};  // not a factor
    return q;
}

namespace {

// Partial derivative of a CoefficientMap with respect to `var`.
// Returns an empty map on overflow (callers treat it as "cannot split").
auto poly_derivative(CoefficientMap p, const std::string& var)
    -> CoefficientMap {
    CoefficientMap d;
    for (auto& [mon, c] : p) {
        auto it = mon.find(var);
        if (it == mon.end() || it->second == 0) continue;   // constant in var
        const std::int64_t e = it->second;
        Monomial m2 = mon;
        auto it2 = m2.find(var);
        it2->second = e - 1;
        if (it2->second == 0) m2.erase(it2);
        if (!polynomial::add_term(d, m2, c * Rational{e}))
            return {};   // overflow: give up splitting
    }
    return d;
}

// Split `rest` into pairwise-coprime bases with multiplicities:
// returns [(c_k, k)] with rest = ∏ c_k^k, obtained by the repeated
// gcd-with-derivative iteration (s_k = ∏_{e_i ≥ k} p_i, c_k = s_k/s_{k+1}).
// The bases need not be irreducible: apart's ansatz stays valid (and the
// linear system stays non-singular) as long as the bases are pairwise
// coprime, which the construction guarantees. This is what peels repeated
// *irreducible* factors like (x^2+1)^2 apart — the rational-root loop above
// cannot see them (TODO_CAPACIDAD.md §10).
// Returns nullopt when a division is not exact (should not happen; callers
// fall back to the old single-factor behaviour).
auto square_free_split(const CoefficientMap& rest, const std::string& var)
    -> std::optional<std::vector<std::pair<CoefficientMap, std::int64_t>>> {
    std::vector<CoefficientMap> s;   // s[k-1] = ∏_{e_i ≥ k} p_i
    CoefficientMap r = rest;
    for (int round = 0; round < 64; ++round) {
        if (r.empty() || polynomial::is_unit(r)) break;
        auto d = poly_derivative(r, var);
        if (d.empty()) { s.push_back(std::move(r)); break; }  // constant-ish: stop
        // Full kernel instead of the legacy leading-term Euclid (guide §14
        // integration): the old path degraded to 1 on swell-prone pairs, which
        // masqueraded as "square-free"; the checked variant separates a
        // completed coprimality proof from an honest refusal, and callers
        // already document nullopt -> single-factor fallback behaviour.
        auto gr = poly_ops::gcd_multivariate_checked(r, d);
        if (!gr.completed()) return std::nullopt;   // refusal: fall back honestly
        auto g = gr.value;                          // monic-normalized gcd
        if (polynomial::is_unit(g)) { s.push_back(std::move(r)); break; }  // square-free
        auto [q, rem] = poly_ops::divide(r, g);
        if (!rem.empty()) return std::nullopt;   // gcd must divide exactly
        s.push_back(std::move(q));
        r = std::move(g);
    }
    if (s.empty()) return std::nullopt;
    std::vector<std::pair<CoefficientMap, std::int64_t>> out;
    for (std::size_t k = 0; k < s.size(); ++k) {
        CoefficientMap c;
        if (k + 1 < s.size()) {
            auto [q, rem] = poly_ops::divide(s[k], s[k + 1]);
            if (!rem.empty()) return std::nullopt;
            c = std::move(q);
        } else {
            c = s[k];
        }
        if (polynomial::is_unit(c)) continue;   // no prime has exponent exactly k+1
        out.emplace_back(std::move(c), static_cast<std::int64_t>(k + 1));
    }
    if (out.empty()) return std::nullopt;
    return out;
}

}  // namespace

auto factor_univariate(CoefficientMap poly, const std::string& var)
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
                CoefficientMap factor;
                if (!polynomial::add_term(factor, Monomial{{var, 1}}, Rational{1}) ||
                    !polynomial::add_term(factor, Monomial{}, -r))
                    break;   // overflow: stop factoring, `rest` stays unfactored
                FactorInfo fi;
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

    // Remaining polynomial: no more rational roots, but it may still hold
    // repeated *irreducible* factors such as (x^2+1)^2. Split those into
    // coprime bases with multiplicities (TODO_CAPACIDAD.md §10); when the
    // split is unavailable (overflow, unexpected remainder) keep the old
    // behaviour: one factor holding the whole rest.
    if (!rest.empty()) {
        bool is_unit = (rest.size() == 1 && rest.begin()->first.empty());
        if (!is_unit) {
            auto parts = square_free_split(rest, var);
            if (parts) {
                for (auto& [base, mult] : *parts) {
                    FactorInfo fi;
                    fi.poly = std::move(base);
                    fi.multiplicity = mult;
                    fi.lead_coeff = poly_ops::leading_coeff(fi.poly);
                    factors.push_back(std::move(fi));
                }
            } else {
                FactorInfo fi;
                fi.poly = std::move(rest);
                fi.multiplicity = 1;
                fi.lead_coeff = poly_ops::leading_coeff(fi.poly);
                factors.push_back(std::move(fi));
            }
        }
    }
    return factors;
}
}  // namespace algebra::detail::apart
