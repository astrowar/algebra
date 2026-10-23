#pragma once
// ── Exact integer helpers (internal) ─────────────────────────────────────────
// A greatest common divisor that reports instead of overflowing.
//
// The tree carried three versions of this: the cancel path's int128-guarded
// rational gcd (the only one that refused), a local lambda in `factor` (which
// wrapped: negating INT64_MIN is UB), and `Rational::gcd` (kept where it is — it
// only ever sees a numerator and a denominator already in range, and Rational is
// fully constexpr, so it cannot call out of line). One rule for the rest of the
// engine: a GCD whose result does not fit int64 is reported, never guessed.
//
// Include <algebra/numeric.hpp> from user code; these are detail helpers.
#include <algebra/numeric/rational_number.hpp>

#include <cstdint>
#include <optional>

namespace algebra {
namespace detail {
namespace numeric {

// gcd(|a|, |b|), Euclid in int64. nullopt when an operand's absolute value is
// not representable (INT64_MIN): the caller refuses rather than working from a
// wrapped operand.
[[nodiscard]] auto gcd_exact(std::int64_t a, std::int64_t b)
    -> std::optional<std::int64_t>;

// GCD of two exact rationals: gcd(p1*q2, p2*q1) / (q1*q2), with the
// cross-products taken in 128 bits so they cannot wrap. When the result would
// leave int64 it comes back as 1 — "found nothing common", which makes the
// caller cancel or factor nothing instead of inventing a factor.
[[nodiscard]] auto rational_gcd(const Rational& a, const Rational& b)
    -> Rational;

}  // namespace numeric
}  // namespace detail
}  // namespace algebra
