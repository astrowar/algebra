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
}  // namespace algebra::detail::apart
