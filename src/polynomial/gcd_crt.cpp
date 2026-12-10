// ── Definitions for <algebra/polynomial/polynomial_gcd.hpp> — S9 modular GCD via CRT reconstruction ────────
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

// ── §9 Modular GCD via CRT reconstruction (guide §9.2-9.5) ─────────────────
// When the integer PRS swells past the guard, the TRUE gcd often stays small
// (the bench grids construct answers with tiny coefficients while
// intermediates explode ~deg*C^2). Small-prime F_p[x] gcds run in machine
// words with zero swell; CRT folds them coefficientwise into an exact integer
// candidate. Maximality per §9.5: the SMALLEST degree observed across good
// primes bounds the true degree from above, so a candidate whose degree
// matches it and which divides both inputs is proven. Width discipline:
// residues live in [0,M), updates form M*t with M <= 2^100 and t < p < 2^21
// -> < 2^121, inside Int128; the layer guard refuses growth past 2^100
// rather than wrap silently.

// Six certified primes spanning 2^17..2^21 (primality checked at adoption):
// four layers cover the whole int64 coefficient range through centering
// (M ~ 2^76 > 2*2^63 with margin); early termination usually needs fewer.
constexpr std::int64_t kCrtPrimes[] = {
    131101, 352441, 586627, 827851, 1075303, 1325761,
};
auto crt_layer(std::vector<Int128>& acc, Int128& mod, const IntPoly& h_scaled,
               std::int64_t p) -> bool {
    const Int128 next_mod = mod * Int128{p};
    const Int128 base = Int128{1LL << 50};
    if (next_mod > base * base) return false;             // 2^100 width ceiling
    const std::int64_t mmod = static_cast<std::int64_t>(mod % Int128{p});
    if (mmod == 0) return false;                 // distinct primes: unreachable
    const std::int64_t minv = fpinv(mmod, p);
    for (std::size_t i = 0; i < acc.size(); ++i) {
        const std::int64_t ci = static_cast<std::int64_t>(acc[i] % Int128{p});
        const std::int64_t hi = i < h_scaled.size() ? h_scaled[i] : 0;
        std::int64_t diff = (hi - ci) % p;
        if (diff < 0) diff += p;
        const std::int64_t t = (diff * minv) % p;          // < p^2 < 2^42
        acc[i] = acc[i] + mod * Int128{t};                 // guarded above
    }
    mod = next_mod;
    return true;
}

auto fp_make_monic(IntPoly g, std::int64_t p) -> IntPoly {
    trim_tail(g);
    if (g.empty()) return g;
    const std::int64_t inv = fpinv(g.back(), p);
    for (auto& c : g) c = fpmul(c, inv, p);
    trim_tail(g);
    return g;
}

// Centered-residue reconstruction + primitive part + the §9.5 proof: the
// degree must equal the smallest observed modular degree AND the candidate
// must divide both original inputs (map-level exact division).
auto try_modular_candidate(const std::vector<Int128>& acc, const Int128& mod,
                           std::size_t best_deg, const std::string& x,
                           const CoefficientMap& orig_a, const CoefficientMap& orig_b)
    -> std::optional<IntPoly> {
    if (acc.empty() || acc.size() - 1 != best_deg) return std::nullopt;
    IntPoly cand(acc.size());
    for (std::size_t i = 0; i < acc.size(); ++i) {
        Int128 v = acc[i];
        if (v + v > mod) v = v - mod;                 // center into (-M/2, M/2]
        if (v > Int128(kKernelBound) || v < Int128(kKernelMinBound))
            return std::nullopt;                      // outside the int64 backend
        cand[i] = static_cast<std::int64_t>(v);
    }
    trim_tail(cand);
    if (cand.empty() || cand.size() - 1 != best_deg) return std::nullopt;
    if (!primitive_part(cand)) return std::nullopt;
    CoefficientMap cm;
    for (std::size_t i = 0; i < cand.size(); ++i) {
        if (cand[i] == 0) continue;              // sparse-map contract: no zero slots
        Monomial key = (i == 0) ? Monomial{} : Monomial{{x, static_cast<std::int64_t>(i)}};
        cm[key] = Rational(cand[i]);
    }
    if (!divide(orig_a, cm).second.empty()) return std::nullopt;
    if (!divide(orig_b, cm).second.empty()) return std::nullopt;
    return cand;                                // PROVEN maximal common divisor
}

auto gcd_modular_certified(const IntPoly& ia, const IntPoly& ib, const std::string& x,
                           const CoefficientMap& orig_a, const CoefficientMap& orig_b)
    -> std::optional<IntPoly> {
    const std::int64_t gamma = igcd(ia.back(), ib.back());   // §9.2 lc-gcd scale
    std::optional<std::size_t> best_deg;
    std::vector<Int128> acc;
    Int128 mod{1};
    for (std::int64_t p : kCrtPrimes) {
        if (ia.back() % p == 0 || ib.back() % p == 0) continue;   // bad prime (§9.3)
        IntPoly g = fp_gcd(reduce_mod(ia, p), reduce_mod(ib, p), p);
        trim_tail(g);
        if (g.empty()) continue;                               // defense in depth
        g = fp_make_monic(std::move(g), p);
        const std::size_t d = g.size() - 1;
        if (d == 0) return IntPoly{1};                         // coprime surfaces here too
        if (best_deg && d > *best_deg) continue;               // unlucky: inflated degree
        if (!best_deg || d < *best_deg) {                      // lower bound: restart CRT
            best_deg = d;
            acc.assign(d + 1, Int128{0});
            mod = Int128{1};
        }
        IntPoly hs(d + 1, 0);
        const std::int64_t gm = gamma % p;
        for (std::size_t i = 0; i <= d; ++i) hs[i] = fpmul(gm, g[i], p);
        if (!crt_layer(acc, mod, hs, p)) break;                // ceiling: use what we have
        if (auto cand = try_modular_candidate(acc, mod, *best_deg, x, orig_a, orig_b))
            return cand;
    }
    if (best_deg && !acc.empty())
        if (auto cand = try_modular_candidate(acc, mod, *best_deg, x, orig_a, orig_b))
            return cand;
    return std::nullopt;   // no verified candidate: honest refusal downstream
}

}  // namespace poly_kernel
}  // namespace algebra::detail::poly_ops
