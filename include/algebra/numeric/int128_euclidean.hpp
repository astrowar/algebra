#pragma once
// ── The Int128 instance of the Euclidean property (numeric module's own) ─────────
// `Int128` is where checkedness lives in this library: it is wide enough that
// |INT64_MIN| and cross-products of two rationals fit, which is exactly why the gcd
// kernels route their arithmetic through it. So the primitives demanded by
// <algebra/core/euclidean.hpp> are defined HERE — inside the module that owns the
// type — and every other module just names the property.
//
// Two refusals are modelled, and both matter:
//   * `eu_mod(a, 0)` — no remainder exists; the algorithm checks for zero first, but
//     a wrong caller must not get UB from `%`.
//   * narrowing back to int64 is NOT done here: |INT64_MIN| has no int64 absolute
//     value, so an int64-typed gcd refuses on input instead of wrapping. Callers that
//     need the int64 answer run in Int128 and narrow at the end, where the result is
//     provably in range (a gcd divides both operands).
#include <algebra/core/euclidean.hpp>
#include <algebra/numeric/int128.hpp>

#include <optional>

namespace algebra {

// Specialisation owned by the numeric module: Int128 is where checkedness lives.
template <>
struct EuclideanOps<Int128> {
    [[nodiscard]] static auto zero() -> Int128 { return Int128{0}; }

    // |a| always fits Int128 by construction (that is the reason for the width), so
    // this never refuses — optionality is the interface's rule, not a caveat here.
    [[nodiscard]] static auto abs(const Int128& a) -> std::optional<Int128> {
        return a < Int128{0} ? -a : a;
    }

    [[nodiscard]] static auto mod(const Int128& a, const Int128& b) -> std::optional<Int128> {
        if (b == Int128{0}) return std::nullopt;   // division by zero: refuse, never trap
        return a % b;
    }
};

}  // namespace algebra