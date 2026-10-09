#pragma once
// ── Exact multivariate polynomials — internal arithmetic (Phase 3) ────────────
// Coefficient-map representation and its overflow-checked exact arithmetic,
// behind the equality engine's polynomial tier (Algebra_Equality_Engine_Design.md
// §7.1, Phase 3). Internal: included by <algebra/polynomial.hpp>.
//
//   Monomial        variable name → nonnegative exponent (sorted by name).
//   CoefficientMap  monomial → exact coefficient (zero slots never stored).
//
// All arithmetic is overflow-checked: a step that would leave the exact int64
// range reports failure (nullopt) so the caller degrades to Unknown. The tier
// never relies on a value it cannot certify.

#include <algebra/numeric.hpp>

#include <algorithm>
#include <cstdint>
#include <limits>
#include <map>
#include <optional>
#include <string>

namespace algebra {
namespace detail {
namespace polynomial {
// Monomial: variable name → nonnegative exponent (sorted by name).
using Monomial = std::map<std::string, std::int64_t>;

// Exact coefficient map: monomial → coefficient. Zero slots are never
// stored, so an empty map is the zero polynomial.
using CoefficientMap = std::map<Monomial, Rational>;

// ── Overflow-checked coefficient arithmetic ───────────────────────────────────
// Rational multiplies raw int64 factors; the guards below ensure the factors
// stay in range before every operation. A step that would leave the range
// reports failure and the caller degrades to Unknown.

[[nodiscard]] inline auto fits_mul(std::int64_t a, std::int64_t b) -> bool {
    if (a == 0 || b == 0) return true;
    const std::uint64_t ua = a < 0 ? std::uint64_t(-(a + 1)) + 1u : std::uint64_t(a);
    const std::uint64_t ub = b < 0 ? std::uint64_t(-(b + 1)) + 1u : std::uint64_t(b);
    return ua <= std::uint64_t(std::numeric_limits<std::int64_t>::max()) / ub;
}

[[nodiscard]] inline auto fits_add(std::int64_t a, std::int64_t b) -> bool {
    if (b > 0 && a > std::numeric_limits<std::int64_t>::max() - b) return false;
    if (b < 0 && a < std::numeric_limits<std::int64_t>::min() - b) return false;
    return true;
}

[[nodiscard]] inline auto safe_mul(const Rational& a, const Rational& b)
    -> std::optional<Rational> {
    if (!fits_mul(a.numerator(), b.numerator()) ||
        !fits_mul(a.denominator(), b.denominator()))
        return std::nullopt;
    return a * b;
}

[[nodiscard]] inline auto safe_add(const Rational& a, const Rational& b)
    -> std::optional<Rational> {
    if (!fits_mul(a.numerator(), b.denominator()) ||
        !fits_mul(b.numerator(), a.denominator()) ||
        !fits_mul(a.denominator(), b.denominator()))
        return std::nullopt;
    if (!fits_add(a.numerator() * b.denominator(), b.numerator() * a.denominator()))
        return std::nullopt;
    return a + b;
}

[[nodiscard]] inline auto safe_sub(const Rational& a, const Rational& b)
    -> std::optional<Rational> {
    return safe_add(a, -b);
}

// ── Map operations (all overflow-checked) ─────────────────────────────────────

// Add the term mon·c to the map; false on overflow.
[[nodiscard]] inline auto add_term(CoefficientMap& m, const Monomial& mon,
                                   const Rational& c) -> bool {
    auto it = m.find(mon);
    if (it == m.end()) {
        if (c != Rational{0}) m.emplace(mon, c);
        return true;
    }
    auto s = safe_add(it->second, c);
    if (!s) return false;
    it->second = *s;
    if (it->second == Rational{0}) m.erase(it);
    return true;
}

[[nodiscard]] inline auto add_map(const CoefficientMap& a, const CoefficientMap& b)
    -> std::optional<CoefficientMap> {
    CoefficientMap out = a;
    for (const auto& [mon, c] : b)
        if (!add_term(out, mon, c)) return std::nullopt;
    return out;
}

[[nodiscard]] inline auto sub_map(const CoefficientMap& a, const CoefficientMap& b)
    -> std::optional<CoefficientMap> {
    CoefficientMap out = a;
    for (const auto& [mon, c] : b)
        if (!add_term(out, mon, -c)) return std::nullopt;
    return out;
}

[[nodiscard]] inline auto mul_map(const CoefficientMap& a, const CoefficientMap& b)
    -> std::optional<CoefficientMap> {
    if (a.empty() || b.empty()) return CoefficientMap{};
    CoefficientMap out;
    for (const auto& [ma, ca] : a)
        for (const auto& [mb, cb] : b) {
            Monomial mon = ma;
            for (const auto& [name, deg] : mb) {
                if (deg > std::numeric_limits<std::int64_t>::max() - mon[name])
                    return std::nullopt;
                mon[name] += deg;
            }
            auto c = safe_mul(ca, cb);
            if (!c) return std::nullopt;
            if (!add_term(out, mon, *c)) return std::nullopt;
        }
    return out;
}

// t^i for integer-valued t; nullopt when intermediates would overflow.
// 0^0 = 1, matching the evaluator's convention.
[[nodiscard]] inline auto safe_pow_int(const Rational& t, std::int64_t i)
    -> std::optional<Rational> {
    Rational acc{1};
    for (std::int64_t k = 0; k < i; ++k) {
        if (!fits_mul(acc.numerator(), t.numerator()) ||
            !fits_mul(acc.denominator(), t.denominator()))
            return std::nullopt;
        acc *= t;
    }
    return acc;
}

// Substitute t for x in the map; nullopt on overflow, empty map = zero.
[[nodiscard]] inline auto substitute(const CoefficientMap& m, const std::string& x,
                                     const Rational& t) -> std::optional<CoefficientMap> {
    CoefficientMap out;
    for (const auto& [mon, c] : m) {
        Monomial rest;
        std::int64_t ex = 0;
        for (const auto& [name, deg] : mon) {
            if (name == x) ex = deg;
            else rest.emplace(name, deg);
        }
        auto p = safe_pow_int(t, ex);
        if (!p) return std::nullopt;
        auto term = safe_mul(c, *p);
        if (!term) return std::nullopt;
        if (!add_term(out, rest, *term)) return std::nullopt;
    }
    return out;
}

}  // namespace polynomial
}  // namespace detail

}  // namespace algebra
