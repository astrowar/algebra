#pragma once
// ── Rational functions — form + internal helpers (Phase 4) ───────────────────
// RationalForm (exact (num, den) polynomial pair) and the detail helpers
// (degree/bounds checks, symbol collection). Split out of rational.hpp.
#include <algebra/polynomial/polynomial.hpp>
#include <set>

 
#include <cstdint>
 

namespace algebra {
namespace detail {
namespace rational {
// An exact quotient of multivariate polynomials. An empty map is the zero
// polynomial, so `den` empty means "undefined everywhere" (e.g. 1/0).
//
// There is deliberately no default constructor. The form used to default to
// num = den = {1}, and an extraction branch that started from the default and
// emplaced into it produced `1 - e` instead of `-e`, while a branch that forgot
// to overwrite the numerator turned the literal 0 into 1/1 (ISSUES.md 2026-10-22
// R10: together(0) -> 1; R12: together(-3) -> 1, cancel_checked(-x) -> 1 - x).
// Both were impossible to see in the calling code. A value now has to say which
// form it means.
struct RationalForm {
    polynomial::CoefficientMap num;
    polynomial::CoefficientMap den;

    RationalForm() = delete;
    RationalForm(const RationalForm&) = default;
    RationalForm(RationalForm&&) = default;
    auto operator=(const RationalForm&) -> RationalForm& = default;
    auto operator=(RationalForm&&) -> RationalForm& = default;

    // 0/1.
    [[nodiscard]] static auto zero() -> RationalForm {
        return RationalForm(polynomial::CoefficientMap{},
                            polynomial::CoefficientMap{{polynomial::Monomial{}, Rational{1}}});
    }
    // 1/1.
    [[nodiscard]] static auto one() -> RationalForm {
        return RationalForm(polynomial::CoefficientMap{{polynomial::Monomial{}, Rational{1}}},
                            polynomial::CoefficientMap{{polynomial::Monomial{}, Rational{1}}});
    }
    // c/1 (c == 0 gives the zero polynomial in the numerator).
    [[nodiscard]] static auto constant(const Rational& c) -> RationalForm {
        polynomial::CoefficientMap n;
        if (c != Rational{0}) n = {{polynomial::Monomial{}, c}};
        return RationalForm(std::move(n),
                            polynomial::CoefficientMap{{polynomial::Monomial{}, Rational{1}}});
    }
    // An explicit pair. `den` empty is legal and means "undefined" — callers must
    // check zero_denominator() before treating the pair as a rational function.
    [[nodiscard]] static auto from(polynomial::CoefficientMap n,
                                   polynomial::CoefficientMap d) -> RationalForm {
        return RationalForm(std::move(n), std::move(d));
    }

    [[nodiscard]] auto zero_denominator() const -> bool { return den.empty(); }

    // Representation invariant: a CoefficientMap entry with a zero coefficient is
    // a bug (the map is a sparse polynomial: zero terms must be absent). Checked
    // at the extraction boundary in debug builds.
    [[nodiscard]] auto invariant() const -> bool {
        auto clean = [](const polynomial::CoefficientMap& m) {
            for (const auto& [mon, c] : m) {
                (void)mon;
                if (c == Rational{0}) return false;
            }
            return true;
        };
        return clean(num) && clean(den);
    }

private:
    RationalForm(polynomial::CoefficientMap n, polynomial::CoefficientMap d)
        : num(std::move(n)), den(std::move(d)) {}
};

// Total monomial degree lives with the map itself:
// detail::polynomial::monomial_degree / max_total_degree.

// Bounded: fits the resource limits of the rational tier.
// `max_degree` is int64 because PolyLimits::degree is: a narrowing here would
// silently accept (or reject) a monomial near the ceiling.
[[nodiscard]] auto map_within(const polynomial::CoefficientMap& m, int max_monomials,
                              std::int64_t max_degree) -> bool;

// Symbol IDENTITIES occurring in `e` (not names): a set<string> here would drag
// _Rb_tree<string,...> into every TU that walks a form, and identity is what the
// witness search actually needs. Names are decoded only for presentation.
auto collect_symbols(const Expr& e,
                     std::set<SymbolId>& out) -> void;

}  // namespace rational
}  // namespace detail
}  // namespace algebra
