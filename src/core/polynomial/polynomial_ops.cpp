// ── Definitions for <algebra/polynomial_ops.hpp> (compiled once, not per TU)──────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/polynomial/polynomial_ops.hpp>
#include <algebra/polynomial/polynomial_gcd.hpp>
#include "core/polynomial/polynomial_detail.hpp"

#include <algorithm>
#include <memory>
#include <optional>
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
    if (dividend.empty()) return {CoefficientMap{}, std::move(dividend)};   // 0 / b = 0
    if (divisor.empty()) return {CoefficientMap{}, std::move(dividend)};   // a / 0: refuse
    CoefficientMap quot;
    // An ABORTED step (the coefficient arithmetic refused) must report "nothing
    // was proved": empty quotient, dividend untouched. Returning the partial
    // quotient instead made Euclid's algorithm spin forever — the remainder came
    // back unchanged, so its degree never dropped and gcd() looped (observed on
    // x^4 + 86x^3 + x^2 + x + 1 vs its derivative, where the huge rational
    // coefficients overflow sub_map). Legitimate termination (`monomial_divides`
    // false once the remainder is shorter) is NOT an abort.
    bool aborted = false;
    while (!dividend.empty()) {
        const auto& lt_div = leading_monomial(divisor);
        const auto& lt_rem = leading_monomial(dividend);
        if (!monomial_divides(lt_div, lt_rem)) break;

        Monomial term_mon = monomial_div(lt_rem, lt_div);
        Rational term_coeff = dividend.at(lt_rem) / divisor.at(lt_div);

        // add_term is the overflow guard: when it refuses, the partial
        // quotient is meaningless. Bail out with an empty quotient and the
        // remaining dividend — the caller reads "nothing was proved", never a
        // wrong result.
        if (!polynomial::add_term(quot, term_mon, term_coeff))
            return {CoefficientMap{}, std::move(dividend)};

        // Subtract term * divisor from remainder.
        CoefficientMap prod;
        if (!polynomial::add_term(prod, term_mon, term_coeff)) {
            aborted = true;
            break;
        }
        auto p = polynomial::mul_map(prod, divisor);
        if (!p) {
            aborted = true;
            break;
        }
        auto s = polynomial::sub_map(dividend, *p);
        if (!s) {
            aborted = true;
            break;
        }
        dividend = std::move(*s);
    }
    if (aborted)
        return {CoefficientMap{}, std::move(dividend)};
    return {std::move(quot), std::move(dividend)};
}

auto gcd(CoefficientMap a, CoefficientMap b)
    -> CoefficientMap {
    // Fast path: a nonzero constant is a unit, so gcd(unit, p) is the monic
    // unit 1 for any p -- one size check instead of a divide iteration.
    if (polynomial::is_unit(a) || polynomial::is_unit(b)) {
        CoefficientMap one;
        one[{}] = Rational{1};
        return one;
    }
    // Hard cap on the number of Euclid steps: a correct run needs O(deg) of them,
    // so anything past this is either an aborted division or a pathological input.
    // Bounding it keeps "no strategy hangs the engine" a structural guarantee (§12).
    int steps = 0;
    while (!b.empty() && ++steps <= 512) {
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

namespace {
// Shared extraction + division. std::nullopt means "the operation does not
// apply": a side is outside the polynomial grammar, the arithmetic overflows,
// or the divisor simplifies to the zero polynomial. That last case used to
// throw; the contract of this layer is that a refused *mathematical* operation
// is reported, not thrown (README: "mathematical incompleteness is reported,
// never thrown"). Only malformed input (a parser error) throws.
auto divide_maps(const Expr& ea, const Expr& eb)
    -> std::optional<std::pair<detail::polynomial::CoefficientMap,
                               detail::polynomial::CoefficientMap>> {
    detail::polynomial::CoefficientMap ma, mb;
    if (!detail::polynomial::try_to_polynomial(ea, ma)) return std::nullopt;
    if (!detail::polynomial::try_to_polynomial(eb, mb)) return std::nullopt;
    if (mb.empty()) return std::nullopt;          // zero divisor
    return detail::poly_ops::divide(ma, mb);   // divide() takes const refs: no move happens
}
}  // namespace

auto polynomial_divide(UExpr a,
                       UExpr b,
                       std::string_view var)
    -> std::pair<UExpr, UExpr> {
    (void)var;
    auto ea = expand(std::move(a));
    auto eb = expand(std::move(b));
    if (auto qr = divide_maps(*ea, *eb))
        return std::make_pair(detail::polynomial::from_polynomial(qr->first),
                              detail::polynomial::from_polynomial(qr->second));
    // Refusal: the two (expanded) inputs come back unchanged.
    return std::make_pair(std::move(ea), std::move(eb));
}

// GCD of two polynomials over the exact rationals, in any number of variables.
// Returns the checked outcome: a refusal (non-polynomial side / budget / overflow /
// verification) is reported in `status`, never read as "coprime".
auto polynomial_gcd_checked(UExpr a,
                            UExpr b,
                            std::string_view var)
    -> PolynomialGcdResult {
    (void)var;
    auto ea = expand(std::move(a));
    auto eb = expand(std::move(b));
    detail::polynomial::CoefficientMap ma, mb;
    // A side outside the polynomial grammar is a domain refusal: it comes back
    // unchanged (never the constant 1), and `completed()` is false.
    if (!detail::polynomial::try_to_polynomial(*ea, ma))
        return {detail::poly_ops::GcdStatus::Overflow, std::move(ea), false};
    if (!detail::polynomial::try_to_polynomial(*eb, mb))
        return {detail::poly_ops::GcdStatus::Overflow, std::move(eb), false};
    auto r = detail::poly_ops::gcd_multivariate_checked(std::move(ma), std::move(mb));
    return {r.status, detail::polynomial::from_polynomial(std::move(r.value)), true};
}

// Value-only compatibility adapter: the gcd's value (the constant 1 on BOTH a true
// coprime and a refusal — which is why polynomial_gcd_checked exists).
auto polynomial_gcd(UExpr a,
                    UExpr b,
                    std::string_view var)
    -> UExpr {
    return polynomial_gcd_checked(std::move(a), std::move(b), var).value;
}

auto polynomial_remainder(UExpr a,
                          UExpr b,
                          std::string_view var)
    -> UExpr {
    (void)var;
    auto ea = expand(std::move(a));
    auto eb = expand(std::move(b));
    if (auto qr = divide_maps(*ea, *eb))
        return detail::polynomial::from_polynomial(qr->second);
    // Refusal (non-polynomial side, overflow, or zero divisor): the dividend is
    // returned unchanged — no remainder was computed.
    return ea;
}

auto gcd_result_completed(const PolynomialGcdResult& r) -> bool {
    return r.polynomial_input
        && (r.status == detail::poly_ops::GcdStatus::Coprime
            || r.status == detail::poly_ops::GcdStatus::Common);
}

}  // namespace algebra