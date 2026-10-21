#pragma once
// ── Rational functions — form + internal helpers (Phase 4) ───────────────────
// RationalForm (exact (num, den) polynomial pair) and the detail helpers
// (degree/bounds checks, symbol collection). Split out of rational.hpp.
#include <algebra/domain/domain.hpp>
#include <algebra/polynomial/polynomial.hpp>

#include <cstddef>
#include <cstdint>
#include <map>
#include <set>
#include <string>

namespace algebra {
namespace detail {
namespace rational {
// An exact quotient of multivariate polynomials. An empty map is the zero
// polynomial, so `den` empty means "undefined everywhere" (e.g. 1/0).
struct RationalForm {
    polynomial::CoefficientMap num{{polynomial::Monomial{}, Rational{1}}};
    polynomial::CoefficientMap den{{polynomial::Monomial{}, Rational{1}}};

    [[nodiscard]] auto zero_denominator() const -> bool { return den.empty(); }
};

[[nodiscard]] auto monomial_degree(const polynomial::Monomial& m) -> std::int64_t;

// Bounded: fits the resource limits of the rational tier.
[[nodiscard]] auto map_within(const polynomial::CoefficientMap& m, int max_monomials,
                              int max_degree) -> bool;

auto collect_symbols(const Expr& e,
                     std::set<std::string>& out) -> void;

}  // namespace rational
}  // namespace detail
}  // namespace algebra
