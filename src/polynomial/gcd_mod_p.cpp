// ── Definitions for <algebra/polynomial/polynomial_gcd.hpp> — F_p[x] machine-word modular arithmetic (guide S8) ────────
// Split de polynomial_gcd.cpp (PLANO_DIVISAO_ARQUIVOS.md lote 1b): movimento
// puro; o antigo namespace anônimo do kernel é agora poly_ops::poly_kernel
// (declarações em gcd_detail.hpp).
#include <algebra/polynomial/polynomial_gcd.hpp>
#include <algebra/polynomial/polynomial_detail.hpp>
#include <algebra/polynomial/polynomial_ops.hpp>
#include <algebra/core/limits.hpp>
#include <algebra/numeric/int128.hpp>
#include <algorithm>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
#include <algebra/polynomial/gcd_detail.hpp>

namespace algebra::detail::poly_ops {
namespace poly_kernel {


// ── F_p[x]: machine-word modular arithmetic (guide §8) ───────────────────────
// Probe primes stay far below 2^31, so residues and their products fit int64
// without any 128-bit scratch (p^2 < 2^62 for p < 2^31).

auto fpnorm(std::int64_t v, std::int64_t p) -> std::int64_t {
    std::int64_t r = v % p;
    return r < 0 ? r + p : r;
}

auto fpmul(std::int64_t a, std::int64_t b, std::int64_t p) -> std::int64_t { return (a * b) % p; }

auto fpinv(std::int64_t a, std::int64_t p) -> std::int64_t {
    // Extended Euclid: a*x = 1 (mod p) for prime p and a mod p != 0.
    std::int64_t old_r = fpnorm(a, p), r = p;
    std::int64_t old_s = 1, s = 0;
    while (r != 0) {
        const std::int64_t q = old_r / r;
        const std::int64_t nr = old_r - q * r;   // magnitudes <= p < 2^31: plain ops safe
        old_r = r; r = nr;
        const std::int64_t ns = old_s - q * s;   // |s| <= p keeps q*s < 2^62
        old_s = s; s = ns;
    }
    return fpnorm(old_s, p);
}

auto reduce_mod(const IntPoly& src, std::int64_t p) -> IntPoly {
    IntPoly r;
    r.reserve(src.size());
    for (std::int64_t c : src) r.push_back(fpnorm(c, p));
    trim_tail(r);
    return r;
}

// Division with a monic-normalized divisor over F_p; fills quotient + remainder.
auto fp_divrem(const IntPoly& f_in, const IntPoly& g_in, std::int64_t p,
               IntPoly& q_out, IntPoly& r_out) -> bool {
    IntPoly f = reduce_mod(f_in, p);
    IntPoly g = reduce_mod(g_in, p);
    if (g.empty()) return false;                 // zero divisor
    q_out.clear();
    r_out = std::move(f);
    const std::int64_t glc_inv = fpinv(g.back(), p);
    for (auto& c : g) c = fpmul(c, glc_inv, p);  // scale the divisor monic once
    trim_tail(g);
    const std::size_t gd = g.size() - 1;
    while (!r_out.empty() && r_out.size() - 1 >= gd) {
        const std::size_t k = r_out.size() - 1 - gd;
        const std::int64_t coeff = r_out.back();   // g monic => quotient coeff
        if (q_out.size() < k + 1) q_out.resize(k + 1, 0);
        q_out[k] = fpnorm(q_out[k] + coeff, p);
        for (std::size_t j = 0; j < g.size(); ++j) {
            std::int64_t nv = r_out[j + k] - fpmul(coeff, g[j], p);
            nv %= p;
            if (nv < 0) nv += p;
            r_out[j + k] = nv;
        }
        trim_tail(r_out);
    }
    trim_tail(q_out);
    return true;
}

// Euclid in F_p[x]; only the DEGREE of the result matters for the certificate.
auto fp_gcd(const IntPoly& a_in, const IntPoly& b_in, std::int64_t p) -> IntPoly {
    IntPoly a = reduce_mod(a_in, p), b = reduce_mod(b_in, p);
    while (!b.empty()) {
        IntPoly q, r;
        if (!fp_divrem(a, b, p, q, r)) return IntPoly{};
        a = std::move(b);
        b = std::move(r);
    }
    return a;
}

constexpr std::int64_t kProbePrimes[] = {
    2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37, 41, 43, 47, 53,
    59, 61, 67, 71, 73, 79, 83, 89, 97, 101,
};

// Guide §8: PROVE coprimality over Q when some good prime yields a degree-0
// modular gcd. A positive degree is inconclusive and falls through.
auto certify_coprime_modular(const IntPoly& ia, const IntPoly& ib) -> bool {
    for (std::int64_t p : kProbePrimes) {
        if (ia.back() % p == 0 || ib.back() % p == 0) continue;   // bad prime
        const IntPoly ra = reduce_mod(ia, p), rb = reduce_mod(ib, p);
        if (ra.empty() || rb.empty()) continue;                   // defense in depth
        const IntPoly g = fp_gcd(ra, rb, p);
        if (g.size() <= 1) return true;                           // COPRIME proven
    }
    return false;                                                 // inconclusive
}

}  // namespace poly_kernel
}  // namespace algebra::detail::poly_ops
