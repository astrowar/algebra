#pragma once
// ── 128-bit signed integer for overflow checks and exact intermediates ────────
// The tree uses a 128-bit scratch width wherever an int64 product/quotient must
// be computed exactly and range-checked instead of allowed to wrap (the gcd,
// the LCM scaling, the root finders …). GCC/Clang spell it `__int128`; MSVC has
// no such type, so it gets this struct with the SAME semantics:
//   - two's-complement representation (lo: low 64 bits, hi: high 64 bits);
//   - + - * compute the low 128 bits of the exact product/sum (two's-complement
//     bits are sign-agnostic, so no special-casing);
//   - / % truncate toward zero and the remainder takes the sign of the
//     dividend, exactly like C++11 integer division;
//   - comparisons are signed; mixing with int64 works through the converting
//     constructor (there is deliberately NO implicit conversion back to int64 —
//     that would make `x < 0` ambiguous between the user-defined and the
//     built-in candidates).
// Products of two Int128 values are expected to FIT in 128 bits (every caller
// range-checks its inputs or its result); like __int128, overflow wraps silently.

#include <cstdint>

#if defined(__SIZEOF_INT128__)

namespace algebra {

using Int128 = __int128;

}  // namespace algebra

#else  // MSVC (and any other compiler without a 128-bit mode)

#include <intrin.h>

namespace algebra {

struct Int128 {
    std::uint64_t lo = 0;
    std::int64_t hi = 0;

    constexpr Int128() = default;
    constexpr Int128(std::int64_t v) noexcept
        : lo(static_cast<std::uint64_t>(v)), hi(v < 0 ? -1 : 0) {}

    // static_cast<std::int64_t>(x) after the caller's range check: the low word
    // IS the value whenever hi is 0 or -1. Explicit so mixed comparisons keep a
    // single viable candidate (see the header comment).
    explicit operator std::int64_t() const noexcept {
        return static_cast<std::int64_t>(lo);
    }
    // Contextual conversion only (if/while); never a silent numeric coercion.
    explicit operator bool() const noexcept { return lo != 0 || hi != 0; }
};

// ── Core arithmetic (named, so the operators below cannot recurse into
//    themselves through implicit conversions) ──────────────────────────────────
namespace int128_detail {

// MSVC carry intrinsics RETURN the carry/borrow flag and store the sum or
// difference through the pointer argument (the opposite of what the names
// suggest at a glance) — hence the explicit temporaries below.
[[nodiscard]] inline auto sadd(Int128 a, Int128 b) -> Int128 {
    std::uint64_t sum_lo = 0, sum_hi = 0;
    // The intrinsic RETURNS the carry-out; feeding a stale zero into the next
    // word silently drops the propagation (that is how 2-3 came back hi=0).
    const std::uint64_t carry = _addcarry_u64(0, a.lo, b.lo, &sum_lo);
    _addcarry_u64(static_cast<unsigned char>(carry),
                  static_cast<std::uint64_t>(a.hi),
                  static_cast<std::uint64_t>(b.hi), &sum_hi);
    Int128 r;
    r.lo = sum_lo;
    r.hi = static_cast<std::int64_t>(sum_hi);
    return r;
}

[[nodiscard]] inline auto ssub(Int128 a, Int128 b) -> Int128 {
    std::uint64_t dif_lo = 0, dif_hi = 0;
    const std::uint64_t borrow = _subborrow_u64(0, a.lo, b.lo, &dif_lo);
    _subborrow_u64(static_cast<unsigned char>(borrow),
                   static_cast<std::uint64_t>(a.hi),
                   static_cast<std::uint64_t>(b.hi), &dif_hi);
    Int128 r;
    r.lo = dif_lo;
    r.hi = static_cast<std::int64_t>(dif_hi);
    return r;
}

// Low 128 bits of the product. Two's-complement bits are identical for signed
// and unsigned multiplication, so no sign handling is needed here.
[[nodiscard]] inline auto smul(Int128 a, Int128 b) -> Int128 {
    std::uint64_t w1 = 0;
    const std::uint64_t w0 = _umul128(a.lo, b.lo, &w1);
    // Cross terms land at bit 64; their own overflow leaves the 128-bit window
    // (the caller's range check owns that case), so only the low words count.
    const std::uint64_t w2 = a.lo * static_cast<std::uint64_t>(b.hi);
    const std::uint64_t w3 = static_cast<std::uint64_t>(a.hi) * b.lo;
    Int128 r;
    r.lo = w0;
    r.hi = static_cast<std::int64_t>(w1 + w2 + w3);
    return r;
}

[[nodiscard]] inline auto sneg(Int128 a) -> Int128 {
    // Two's complement: ~a + 1.
    std::uint64_t sum_lo = 0, sum_hi = 0;
    const std::uint64_t carry = _addcarry_u64(0, ~a.lo, 1, &sum_lo);
    _addcarry_u64(static_cast<unsigned char>(carry), ~static_cast<std::uint64_t>(a.hi),
                  0, &sum_hi);
    Int128 r;
    r.lo = sum_lo;
    r.hi = static_cast<std::int64_t>(sum_hi);
    return r;
}

[[nodiscard]] inline auto mag(Int128 v) -> Int128 {
    return v.hi < 0 ? sneg(v) : v;
}

// Unsigned compare on magnitude fields (hi >= 0 for both).
[[nodiscard]] inline auto ucmp(Int128 a, Int128 b) -> int {
    const std::uint64_t ah = static_cast<std::uint64_t>(a.hi);
    const std::uint64_t bh = static_cast<std::uint64_t>(b.hi);
    if (ah != bh) return ah < bh ? -1 : 1;
    if (a.lo == b.lo) return 0;
    return a.lo < b.lo ? -1 : 1;
}

[[nodiscard]] inline auto usub(Int128 a, Int128 b) -> Int128 {
    std::uint64_t dif_lo = 0, dif_hi = 0;
    const std::uint64_t borrow = _subborrow_u64(0, a.lo, b.lo, &dif_lo);
    _subborrow_u64(static_cast<unsigned char>(borrow),
                   static_cast<std::uint64_t>(a.hi),
                   static_cast<std::uint64_t>(b.hi), &dif_hi);
    Int128 r;
    r.lo = dif_lo;
    r.hi = static_cast<std::int64_t>(dif_hi);
    return r;
}

// Binary long division over magnitudes (|a|, |b| with b != 0). 128 shift/sub
// steps; the callers are gcd loops and root guards, not innermost hot paths.
struct DivMod { Int128 q; Int128 r; };

[[nodiscard]] inline auto udivmod(Int128 a, Int128 b) -> DivMod {
    DivMod out{};
    for (int bit = 127; bit >= 0; --bit) {
        // r = (r << 1) | bit(bit of a)
        const std::uint64_t new_hi =
            (static_cast<std::uint64_t>(out.r.hi) << 1) | (out.r.lo >> 63);
        out.r.lo <<= 1;
        out.r.hi = static_cast<std::int64_t>(new_hi);
        const std::uint64_t a_word =
            bit >= 64 ? static_cast<std::uint64_t>(a.hi) : a.lo;
        const int shift = bit >= 64 ? bit - 64 : bit;
        if ((a_word >> shift) & 1) out.r.lo |= 1;
        if (ucmp(out.r, b) >= 0) {
            out.r = usub(out.r, b);
            if (bit >= 64)
                out.q.hi |= static_cast<std::int64_t>(std::uint64_t{1} << (bit - 64));
            else
                out.q.lo |= std::uint64_t{1} << bit;
        }
    }
    return out;
}

// Signed division/remainder, truncating toward zero (C++11 integer semantics,
// same as __int128): quotient sign = xor of signs, remainder sign = dividend.
[[nodiscard]] inline auto sdivmod(Int128 a, Int128 b) -> DivMod {
    const bool q_neg = (a.hi < 0) != (b.hi < 0);
    const bool r_neg = a.hi < 0;
    DivMod m = udivmod(mag(a), mag(b));
    if (q_neg) m.q = sneg(m.q);
    if (r_neg) m.r = sneg(m.r);
    return m;
}

[[nodiscard]] inline auto scmp(Int128 a, Int128 b) -> int {
    if (a.hi != b.hi) return a.hi < b.hi ? -1 : 1;
    if (static_cast<std::uint64_t>(a.lo) == static_cast<std::uint64_t>(b.lo))
        return 0;
    return static_cast<std::uint64_t>(a.lo) < static_cast<std::uint64_t>(b.lo) ? -1
                                                                               : 1;
}

}  // namespace int128_detail

// ── Operators (ADL-found; mixed Int128/int64 works through the ctor) ─────────
[[nodiscard]] inline auto operator-(Int128 a) -> Int128 {
    return int128_detail::sneg(a);
}
[[nodiscard]] inline auto operator+(Int128 a, Int128 b) -> Int128 {
    return int128_detail::sadd(a, b);
}
[[nodiscard]] inline auto operator-(Int128 a, Int128 b) -> Int128 {
    return int128_detail::ssub(a, b);
}
[[nodiscard]] inline auto operator*(Int128 a, Int128 b) -> Int128 {
    return int128_detail::smul(a, b);
}
[[nodiscard]] inline auto operator/(Int128 a, Int128 b) -> Int128 {
    return int128_detail::sdivmod(a, b).q;
}
[[nodiscard]] inline auto operator%(Int128 a, Int128 b) -> Int128 {
    return int128_detail::sdivmod(a, b).r;
}
[[nodiscard]] inline auto operator==(Int128 a, Int128 b) -> bool {
    return int128_detail::scmp(a, b) == 0;
}
[[nodiscard]] inline auto operator!=(Int128 a, Int128 b) -> bool {
    return int128_detail::scmp(a, b) != 0;
}
[[nodiscard]] inline auto operator<(Int128 a, Int128 b) -> bool {
    return int128_detail::scmp(a, b) < 0;
}
[[nodiscard]] inline auto operator<=(Int128 a, Int128 b) -> bool {
    return int128_detail::scmp(a, b) <= 0;
}
[[nodiscard]] inline auto operator>(Int128 a, Int128 b) -> bool {
    return int128_detail::scmp(a, b) > 0;
}
[[nodiscard]] inline auto operator>=(Int128 a, Int128 b) -> bool {
    return int128_detail::scmp(a, b) >= 0;
}

inline auto operator+=(Int128& a, Int128 b) -> Int128& {
    a = int128_detail::sadd(a, b);
    return a;
}
inline auto operator-=(Int128& a, Int128 b) -> Int128& {
    a = int128_detail::ssub(a, b);
    return a;
}
inline auto operator*=(Int128& a, Int128 b) -> Int128& {
    a = int128_detail::smul(a, b);
    return a;
}
inline auto operator/=(Int128& a, Int128 b) -> Int128& {
    a = int128_detail::sdivmod(a, b).q;
    return a;
}
inline auto operator%=(Int128& a, Int128 b) -> Int128& {
    a = int128_detail::sdivmod(a, b).r;
    return a;
}

}  // namespace algebra

#endif  // __SIZEOF_INT128__