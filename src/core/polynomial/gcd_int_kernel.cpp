// ── Definitions for <algebra/polynomial/polynomial_gcd.hpp> — integer univariate kernel: guarded int ops + dense view ────────
// Split de polynomial_gcd.cpp (PLANO_DIVISAO_ARQUIVOS.md lote 1b): movimento
// puro; o antigo namespace anônimo do kernel é agora poly_ops::poly_kernel
// (declarações em gcd_detail.hpp).
#include <algebra/polynomial/polynomial_gcd.hpp>
#include "core/polynomial/polynomial_detail.hpp"
#include <algebra/polynomial/polynomial_ops.hpp>
#include <algebra/core/limits.hpp>
#include <algebra/numeric/int128.hpp>
#include <algebra/numeric/int128_euclidean.hpp>
#include <algorithm>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
#include "core/polynomial/gcd_detail.hpp"

namespace algebra::detail::poly_ops {
namespace poly_kernel {

// ── Integer univariate kernel (polynomial-GCD guide §6 + §8) ─────────────────
//
// Why this exists: the field Euclid above is textbook-correct but pays the
// classic coefficient swell -- the measured baseline (ISSUES.md 2026-12-09)
// refuses with Overflow from degree ~3 onward on dense |c|<=9 inputs, silently
// degrading every caller's gcd to the neutral 1. This kernel implements the
// guide's fix for the UNIVARIATE-OVER-Q branch only; the multivariate recursion
// keeps field Euclid because symbolic coefficients must not flow through
// integer machinery (guide §1 scope rule).
//
//   §8  modular coprimality: a good prime (dividing neither leading coeff)
//       whose F_p[x] gcd has degree 0 PROVES coprimality over Q -- a
//       certificate, not a heuristic. Positive modular degree proves nothing
//       (reduction can manufacture factors) and falls through to the exact path.
//   §6  primitive PRS: integer pseudo-remainders with content extraction after
//       every step -- controlled growth instead of exponential swell. The final
//       b^(remaining) factor of the classic prem is omitted: the guide allows
//       it whenever the result is immediately primitive-normalized, and the
//       scalar only shifts content/sign, both irrelevant up to units for a gcd.
//
// Honesty contract preserved: every integer step runs through guarded helpers;
// anything leaving the int64 range refuses (Refusal::Overflow) exactly like the
// old path, and the final verification gate still proves the result divides.
// Guarded integer ops on the PUBLIC Int128 shim (NumValue::check_* is private
// API): compute in 128 bits, range-check explicitly, convert back. Same idiom
// num_value.hpp uses, so MSVC and GCC share one code path.
auto gsub(std::int64_t a, std::int64_t b) -> std::optional<std::int64_t> {
    const Int128 s = static_cast<Int128>(a) - static_cast<Int128>(b);
    if (s > Int128(kKernelBound) || s < Int128(kKernelMinBound)) return std::nullopt;
    return static_cast<std::int64_t>(s);
}

auto gmul(std::int64_t a, std::int64_t b) -> std::optional<std::int64_t> {
    const Int128 s = static_cast<Int128>(a) * static_cast<Int128>(b);
    if (s > Int128(kKernelBound) || s < Int128(kKernelMinBound)) return std::nullopt;
    return static_cast<std::int64_t>(s);
}

auto trim_tail(IntPoly& p) -> void {
    while (!p.empty() && p.back() == 0) p.pop_back();
}

// Nonnegative Euclid gcd. INT64_MIN-safe: absolute values live in Int128
// (negating INT64_MIN is fine there), so the walk never relies on undefined
// behaviour even at the full-range bounds.
// The Euclid loop itself is no longer here: it lives once in
// <algebra/core/euclidean.hpp> and this module supplies the coefficient type
// (Int128) whose primitives carry the checkedness. Narrowing at the end is safe by
// construction — a gcd divides both operands, so it cannot exceed them in magnitude.
auto igcd(std::int64_t a, std::int64_t b) -> std::int64_t {
    auto g = algebra::euclidean_gcd(static_cast<Int128>(a), static_cast<Int128>(b));
    // eu_abs/eu_mod refuse nothing for Int128, so nullopt means a programming error;
    // returning 0 keeps the caller's "found nothing common" path instead of guessing.
    return g ? static_cast<std::int64_t>(*g) : 0;
}

auto content_of(const IntPoly& p) -> std::int64_t {
    std::int64_t g = 0;
    for (std::int64_t c : p) {
        g = igcd(g, c);
        if (g == 1) return 1;   // early stop once the content collapses (guide §6)
    }
    return g;
}

// Divide through by the content (exact by construction); trailing zeros vanish.
auto primitive_part(IntPoly& p) -> bool {
    if (p.empty()) return true;
    const std::int64_t g = content_of(p);
    if (g <= 1) return true;
    for (auto& c : p) {
        if (c % g != 0) return false;   // cannot happen; defense in depth
        c /= g;
    }
    trim_tail(p);
    return true;
}

// Why a CoefficientMap skips the dense kernel: astronomical exponents (the old
// sparse-map Euclid completes there without allocating), negative exponents
// (Laurent -- outside the kernel's contract) or foreign symbols. All of these
// route to the field_gcd fallback instead of failing silently.

// Dense ascending rational view wrt `x`. Single-symbol keys only (guaranteed
// by the caller's variable collection, checked here anyway).
auto dense_rationals(const CoefficientMap& m, SymbolId x,
                     std::vector<Rational>& out) -> DenseStatus {
    out.clear();
    if (m.empty()) return DenseStatus::Ok;
    std::int64_t max_exp = 0;
    for (const auto& [mon, c] : m) {
        (void)c;
        for (const auto& [id, deg] : mon) {
            if (id != x) return DenseStatus::SparseFallback;   // foreign symbol: sparse path
            if (deg < 0 || deg > kKernelMaxExp) return DenseStatus::SparseFallback;
            if (deg > max_exp) max_exp = deg;
        }
    }
    out.assign(static_cast<std::size_t>(max_exp) + 1, Rational{0});
    for (const auto& [mon, c] : m) {
        std::int64_t e = 0;
        for (const auto& [id, deg] : mon) {
            if (id == x) e = deg;
        }
        out[static_cast<std::size_t>(e)] = c;
    }
    while (out.size() > 1 && out.back() == Rational{0}) out.pop_back();
    return DenseStatus::Ok;
}

// Clear denominators independently per input (guide §2, Q[x]), extract the
// integer content, return the PRIMITIVE part. Refuses past the kernel bound.
auto clear_and_primalize(const std::vector<Rational>& q, IntPoly& out) -> bool {
    out.clear();
    if (q.empty()) return true;
    std::int64_t lcm = 1;
    for (const auto& r : q) {
        std::int64_t num = r.numerator(), den = r.denominator();
        if (num == std::numeric_limits<std::int64_t>::min()) return false;
        if (den < 0) { num = -num; den = -den; }
        if (den == 0) return false;
        const std::int64_t g = igcd(lcm, den);
        auto grown = gmul(lcm / g, den);
        if (!grown) return false;
        lcm = *grown;
    }
    out.resize(q.size());
    for (std::size_t i = 0; i < q.size(); ++i) {
        std::int64_t num = q[i].numerator(), den = q[i].denominator();
        if (num == std::numeric_limits<std::int64_t>::min()) return false;
        if (den < 0) { num = -num; den = -den; }
        auto scaled = gmul(num, lcm / den);   // den | lcm by construction: exact
        if (!scaled) return false;
        out[i] = *scaled;
    }
    const std::int64_t g = content_of(out);
    if (g > 1)
        for (auto& c : out) {
            if (c % g != 0) return false;
            c /= g;
        }
    trim_tail(out);
    return !out.empty();   // a nonzero input map cannot vanish; false = anomaly
}

}  // namespace poly_kernel
}  // namespace algebra::detail::poly_ops
