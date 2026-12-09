// ── Definitions for <algebra/systems_bounds.hpp> (compiled once, not per TU)──────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
// Include the parent first: <systems.hpp> pulls this child header in at
// the bottom of its own body, so a direct child include would mark it seen
// before its declarations exist.
#include <algebra/numeric/int128.hpp>
#include <algebra/systems/systems.hpp>
#include <algebra/systems/systems_bounds.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <map>
#include <optional>
#include <vector>

namespace algebra::detail::systems {

auto ipow(std::int64_t w, std::int64_t e)
    -> std::optional<Rational> {
    Int128 r = 1;
    for (std::int64_t k = 0; k < e; ++k) {
        r *= w;
        if (r > std::numeric_limits<std::int64_t>::max()
            || r < std::numeric_limits<std::int64_t>::min())
            return std::nullopt;
    }
    return Rational{static_cast<std::int64_t>(r)};
}

auto iroot_floor(std::int64_t n, std::int64_t e)
    -> std::optional<std::int64_t> {
    if (e == 1) return n;
    std::int64_t lo = 0, hi = n;
    if (hi > 0) {
        while (lo < hi) {
            std::int64_t mid = lo + (hi - lo + 1) / 2;
            Int128 p = 1;
            bool big = false;
            for (std::int64_t k = 0; k < e; ++k) {
                p *= mid;
                if (p > n) { big = true; break; }
            }
            if (big) hi = mid - 1; else lo = mid;
        }
    }
    return lo;
}

auto iroot_ceil(std::int64_t n, std::int64_t e)
    -> std::optional<std::int64_t> {
    if (e == 1) return n;
    auto f = iroot_floor(n, e);
    if (!f) return std::nullopt;
    Int128 p = 1;
    for (std::int64_t k = 0; k < e; ++k) p *= *f;
    if (p == n) return *f;
    return *f + 1;
}

// The Int128 intermediates only exist so `1 - num` / `num + den - 1` cannot
// overflow. Rational stores int64 numerator and denominator, and the `den == 1`
// case returns early, so every quotient below is bounded by the numerator and
// the narrowing to int64 is safe — the cast is annotated rather than silencing
// the check globally, so a future widening of Rational's storage trips tidy.
auto rfloor(const Rational& n) -> std::int64_t {
    if (n.denominator() == 1) return n.numerator();
    Int128 num = n.numerator(), den = n.denominator();
    if (num >= 0) return static_cast<std::int64_t>(num / den);   // NOLINT(bugprone-narrowing-conversions)
    return static_cast<std::int64_t>(-((1 - num) / den));        // NOLINT(bugprone-narrowing-conversions)
}

auto rceil(const Rational& n) -> std::int64_t {
    if (n.denominator() == 1) return n.numerator();
    Int128 num = n.numerator(), den = n.denominator();
    if (num <= 0) return static_cast<std::int64_t>(num / den);   // NOLINT(bugprone-narrowing-conversions)
    return static_cast<std::int64_t>((num + den - 1) / den);     // NOLINT(bugprone-narrowing-conversions)
}

auto floor_root(const Rational& n, std::int64_t e)
    -> std::optional<std::int64_t> {
    if (e % 2 == 0) {
        if (n < Rational{0}) return std::nullopt;
        auto nf = rfloor(n);
        if (nf < 0) return std::nullopt;
        return iroot_floor(nf, e);
    }
    if (n >= Rational{0}) {
        auto nf = rfloor(n);
        if (nf < 0) return std::nullopt;
        return iroot_floor(nf, e);
    }
    // n < 0, e odd: k^e ≤ n  ⇔  k ≤ −ceil_root(−n, e)
    auto cf = rceil(-n);
    if (cf < 0) return std::nullopt;
    auto c = iroot_ceil(cf, e);
    if (!c) return std::nullopt;
    return -(*c);
}

auto ceil_root(const Rational& n, std::int64_t e)
    -> std::optional<std::int64_t> {
    if (e % 2 == 0) {
        if (n < Rational{0}) return 0;   // v^e ≥ 0 ≥ n holds at k = 0
        auto nc = rceil(n);
        if (nc < 0) return std::nullopt;
        return iroot_ceil(nc, e);
    }
    if (n <= Rational{0}) {
        // For odd e, k^e ≥ n with n ≤ 0 is true for all k ≥ −ceil_root(−n)…
        // the interval of interest is bounded below only when n < 0:
        auto cf = n == Rational{0} ? 0 : rceil(-n);
        auto c = iroot_ceil(cf, e);
        if (!c) return std::nullopt;
        return -(*c);
    }
    auto nc = rceil(n);
    if (nc < 0) return std::nullopt;
    return iroot_ceil(nc, e);
}

auto power_range(const Box& b, std::int64_t e) -> Range {
    const bool lo_inf = !b.lo.has_value();
    const bool hi_inf = !b.hi.has_value();
    auto pow_end = [&](std::int64_t w) -> std::optional<Rational> { return ipow(w, e); };
    if (e % 2 == 1) {
        Range r;
        r.lo_inf = lo_inf; r.hi_inf = hi_inf;
        if (!lo_inf) { auto p = pow_end(*b.lo); if (!p) r.lo_inf = true; else r.lo = *p; }
        if (!hi_inf) { auto p = pow_end(*b.hi); if (!p) r.hi_inf = true; else r.hi = *p; }
        return r;
    }
    // Even power — nonnegative, V-shaped at 0.
    Range r;
    auto hi_pow = [&] {
        if (hi_inf) { r.hi_inf = true; return; }
        auto p = pow_end(*b.hi);
        if (!p) { r.hi_inf = true; return; }
        r.hi = *p;
    };
    if (lo_inf) {
        // w ≤ hi (or all ℤ): the minimum of w^e is 0 only when 0 is in the box.
        if (hi_inf) { r.lo = Rational{0}; r.hi_inf = true; return r; }
        if (*b.hi > 0) { r.lo = Rational{0}; hi_pow(); return r; }
        r.lo_inf = true; r.hi_inf = false;
        hi_pow();
        return r;
    }
    r.lo_inf = false;
    if (*b.lo >= 0) {
        auto p = pow_end(*b.lo);
        if (!p) r.lo_inf = true; else r.lo = *p;
        hi_pow();
        return r;
    }
    // lo < 0: minimum is 0 iff 0 is in the box, else at the endpoint closer to 0.
    if (*b.hi >= 0) {
        r.lo = Rational{0};
        hi_pow();
        return r;
    }
    // Box entirely negative: range is [hi^e, lo^e] (|hi| ≤ |lo|).
    auto p_hi = pow_end(*b.hi);
    auto p_lo = pow_end(*b.lo);
    if (!p_hi || !p_lo) { r.lo_inf = true; r.hi_inf = true; return r; }
    r.lo = *p_hi;
    r.hi = *p_lo;
    return r;
}
}  // namespace algebra::detail::systems
