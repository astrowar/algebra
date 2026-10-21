// ── Definitions for <algebra/polynomial_ops.hpp> (compiled once, not per TU)──────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/polynomial/polynomial_ops.hpp>

#include <algorithm>
#include <memory>
#include <string_view>
#include <utility>
#include <vector>

namespace algebra::detail::poly_ops {

auto leading_monomial(const CoefficientMap& m) -> const Monomial& {
    return m.rbegin()->first;
}

auto leading_coeff(const CoefficientMap& m) -> const Rational& {
    return m.rbegin()->second;
}

auto monomial_divides(const Monomial& divisor,
                      const Monomial& dividend) -> bool {
    for (const auto& [name, deg] : divisor) {
        auto it = dividend.find(name);
        if (it == dividend.end() || it->second < deg) return false;
    }
    return true;
}

auto monomial_div(const Monomial& dividend,
                  const Monomial& divisor) -> Monomial {
    Monomial result = dividend;
    for (const auto& [name, deg] : divisor)
        result[name] -= deg;
    for (auto it = result.begin(); it != result.end(); ) {
        if (it->second == 0) it = result.erase(it);
        else ++it;
    }
    return result;
}

auto divide(CoefficientMap dividend, const CoefficientMap& divisor)
    -> std::pair<CoefficientMap, CoefficientMap> {
    CoefficientMap quot;
    while (!dividend.empty()) {
        const auto& lt_div = leading_monomial(divisor);
        const auto& lt_rem = leading_monomial(dividend);
        if (!monomial_divides(lt_div, lt_rem)) break;

        Monomial term_mon = monomial_div(lt_rem, lt_div);
        Rational term_coeff = dividend.at(lt_rem) / divisor.at(lt_div);

        polynomial::add_term(quot, term_mon, term_coeff);

        // Subtract term * divisor from remainder.
        CoefficientMap prod;
        polynomial::add_term(prod, term_mon, term_coeff);
        auto p = polynomial::mul_map(prod, divisor);
        if (p) {
            auto s = polynomial::sub_map(dividend, *p);
            if (s) dividend = std::move(*s);
            else break;
        } else break;
    }
    return {std::move(quot), std::move(dividend)};
}

auto gcd(CoefficientMap a, CoefficientMap b)
    -> CoefficientMap {
    while (!b.empty()) {
        auto [q, r] = divide(std::move(a), b);
        if (q.empty()) {
            CoefficientMap one;
            one[{}] = Rational{1};
            return one;
        }
        a = std::move(b);
        b = std::move(r);
    }
    // Normalize: make the leading coefficient positive (monic).
    if (!a.empty()) {
        const auto& lc = leading_coeff(a);
        if (lc != Rational{1}) {
            for (auto& [mon, c] : a)
                c = c / lc;
        }
        // If the leading coefficient is negative after monic normalization,
        // flip signs to keep it positive.
        if (leading_coeff(a) < Rational{0})
            for (auto& [mon, c] : a)
                c = -c;
    }
    return a;
}
}  // namespace algebra::detail::poly_ops

namespace algebra {

auto polynomial_divide(UExpr a,
                       UExpr b,
                       std::string_view var)
    -> std::pair<UExpr, UExpr> {
    (void)var;
    auto ea = expand(std::move(a));
    auto eb = expand(std::move(b));
    detail::polynomial::CoefficientMap ma, mb;
    if (!detail::polynomial::try_to_polynomial(*ea, ma))
        return std::make_pair(std::move(ea), std::move(eb));
    if (!detail::polynomial::try_to_polynomial(*eb, mb))
        return std::make_pair(std::move(ea), std::move(eb));
    if (mb.empty())
        throw std::runtime_error{"polynomial_divide: zero divisor"};
    auto [q, r] = detail::poly_ops::divide(std::move(ma), mb);
    return std::make_pair(detail::polynomial::from_polynomial(q),
                          detail::polynomial::from_polynomial(r));
}

auto polynomial_gcd(UExpr a,
                    UExpr b,
                    std::string_view var)
    -> UExpr {
    (void)var;
    auto ea = expand(std::move(a));
    auto eb = expand(std::move(b));
    detail::polynomial::CoefficientMap ma, mb;
    if (!detail::polynomial::try_to_polynomial(*ea, ma)) return ea;
    if (!detail::polynomial::try_to_polynomial(*eb, mb)) return eb;
    auto g = detail::poly_ops::gcd(std::move(ma), std::move(mb));
    return detail::polynomial::from_polynomial(g);
}

auto polynomial_remainder(UExpr a,
                          UExpr b,
                          std::string_view var)
    -> UExpr {
    auto [q, r] = polynomial_divide(std::move(a), std::move(b), var);
    (void)q;
    return std::move(r);
}
}  // namespace algebra
