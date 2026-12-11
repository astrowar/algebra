// ── GCD diagnosis bench (§13 of the polynomial-GCD guide) ───────────────────
// Baseline harness for the univariate-over-Q path of gcd_multivariate_checked:
//   * mandatory regression table (known monic answers over Q),
//   * performance grid over degree x coefficient-bit-width x common-factor
//     structure, with KNOWN expected gcds built as A = G*U, B = G*V,
//   * soundness spot-check: the returned divisor must divide both inputs,
//   * refusal census: how often the algorithm degrades instead of completing
//     (the diagnostic the guide asks for before any rewrite).
// Fixed seed, deterministic; every cell reports wall time, status and the
// resulting degree so intermediate swell stays visible. ASCII-only output.
#include <algebra/core/limits.hpp>
#include <algebra/numeric/int128.hpp>
#include <algebra/numeric/rational_number.hpp>
#include "core/polynomial/polynomial_detail.hpp"
#include <algebra/polynomial/polynomial_gcd.hpp>
#include <algebra/polynomial/polynomial_ops.hpp>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <numeric>
#include <random>
#include <string>
#include <vector>

using algebra::Rational;
using algebra::Int128;
using algebra::detail::polynomial::CoefficientMap;
using algebra::detail::polynomial::Monomial;
using algebra::detail::poly_ops::gcd_multivariate_checked;
using algebra::detail::poly_ops::GcdResult;
using algebra::detail::poly_ops::GcdStatus;

namespace {

constexpr std::int64_t kBound = static_cast<std::int64_t>(1) << 62;  // input guard

auto status_name(GcdStatus s) -> const char* {
    switch (s) {
        case GcdStatus::Coprime: return "Coprime";
        case GcdStatus::Common: return "Common";
        case GcdStatus::ResourceLimit: return "ResourceLimit";
        case GcdStatus::Overflow: return "Overflow";
        case GcdStatus::VerificationFailed: return "VerificationFailed";
    }
    return "?";
}

// Dense univariate CoefficientMap from ascending integer coefficients.
auto dense_x_poly(std::vector<std::int64_t> coeffs) -> CoefficientMap {
    CoefficientMap m;
    for (std::size_t i = 0; i < coeffs.size(); ++i)
        if (coeffs[i] != 0) m[Monomial{{algebra::make_var("x").id(), static_cast<std::int64_t>(i)}}] = Rational(coeffs[i]);
    return m;
}

auto poly_from_ratios(const std::vector<Rational>& rs) -> CoefficientMap {
    CoefficientMap m;
    for (std::size_t i = 0; i < rs.size(); ++i)
        if (rs[i] != Rational{0}) m[Monomial{{algebra::make_var("x").id(), static_cast<std::int64_t>(i)}}] = rs[i];
    return m;
}

// Integer convolution through the PUBLIC Int128 shim (raw __int128 does not
// exist on MSVC); exact range check against the input guard.
auto int_mul(const std::vector<std::int64_t>& a, const std::vector<std::int64_t>& b,
             std::vector<std::int64_t>& out) -> bool {
    out.assign(a.size() + b.size() - 1, 0);
    for (std::size_t i = 0; i < a.size(); ++i) {
        for (std::size_t j = 0; j < b.size(); ++j) {
            const Int128 acc = static_cast<Int128>(out[i + j])
                             + static_cast<Int128>(a[i]) * static_cast<Int128>(b[j]);
            if (acc > kBound || acc < -kBound) return false;
            out[i + j] = static_cast<std::int64_t>(acc);
        }
    }
    return true;
}

auto trim_leading_zeros(std::vector<std::int64_t>& v) -> void {
    while (v.size() > 1 && v.back() == 0) v.pop_back();
}

auto random_poly(std::mt19937_64& rng, std::size_t degree, std::int64_t mag)
    -> std::vector<std::int64_t> {
    std::uniform_int_distribution<std::int64_t> dist(-mag, mag);
    std::vector<std::int64_t> v(degree + 1);
    for (auto& c : v) c = dist(rng);
    v.back() = dist(rng);
    if (v.back() == 0) v.back() = 1;  // honest degree
    trim_leading_zeros(v);
    return v;
}

// Structural comparison, normalized first: the library stores constant terms
// under the EMPTY monomial {} while dense builders naturally write {"x",0};
// both denote the same polynomial, so comparison strips zero-degree symbols.
auto canonical(CoefficientMap m) -> CoefficientMap {
    CoefficientMap out;
    for (const auto& [mon, c] : m) {
        if (c == Rational{0}) continue;
        Monomial key;
        for (const auto& [name, deg] : mon)
            if (deg != 0) key[name] = deg;
        auto s = out.insert_or_assign(key, c);
        (void)s;
    }
    return out;
}

auto maps_equal(const CoefficientMap& a, const CoefficientMap& b) -> bool {
    return canonical(a) == canonical(b);
}

auto divides_into(const CoefficientMap& big, const CoefficientMap& small) -> bool {
    if (small.empty()) return true;
    auto q_r = algebra::detail::poly_ops::divide(big, small);
    return q_r.second.empty();
}

// ── Mandatory regression table (§13) ─────────────────────────────────────────
auto run_regression_table() -> int {
    struct Row { std::string what; CoefficientMap a; CoefficientMap b; CoefficientMap expect; };
    const algebra::SymbolId x_id = algebra::make_var("x").id();
    const auto X = [x_id](std::int64_t e) { return Monomial{{x_id, e}}; };
    std::vector<Row> rows = {
        {"gcd(0,0)=0", {}, {}, {}},
        {"gcd(0,2x+2)=x+1", {}, dense_x_poly({2, 2}), dense_x_poly({1, 1})},
        {"gcd(6,12)=1 (over Q)", dense_x_poly({6}), dense_x_poly({12}), dense_x_poly({1})},
        {"gcd(2x+1,4x+2)=x+1/2", dense_x_poly({1, 2}), dense_x_poly({2, 4}), poly_from_ratios({Rational{1, 2}, Rational{1}})},
        {"gcd(x^2-1,x^2-3x+2)=x-1", dense_x_poly({-1, 0, 1}), dense_x_poly({2, -3, 1}), dense_x_poly({-1, 1})},
        {"gcd(x,x+5)=1 [unlucky prime 5]", dense_x_poly({0, 1}), dense_x_poly({5, 1}), dense_x_poly({1})},
        {"gcd(5x+1,x+1)=1 [reject prime 5]", dense_x_poly({1, 5}), dense_x_poly({1, 1}), dense_x_poly({1})},
        {"gcd((x-1)^5,(x-1)^3)=(x-1)^3", dense_x_poly({-1, 5, -10, 10, -5, 1}),
         dense_x_poly({-1, 3, -3, 1}), dense_x_poly({-1, 3, -3, 1})},
        {"gcd(x^100+1,x)=1", [X](  ) { CoefficientMap m; m[X(0)] = Rational{1}; m[X(100)] = Rational{1}; return m; }(),
         dense_x_poly({0, 1}), dense_x_poly({1})},
    };
    int failures = 0;
    std::printf("== regression table (monic over Q) ==\n");
    for (const auto& r : rows) {
        GcdResult res = gcd_multivariate_checked(r.a, r.b);
        bool val_ok = maps_equal(res.value, r.expect);
        bool div_ok = divides_into(r.a, res.value) && divides_into(r.b, res.value);
        bool ok = val_ok && div_ok && algebra::detail::poly_ops::gcd_completed(res);
        if (!ok) ++failures;
        std::printf("%-42s %-16s value=%s divides=%s  %s\n", r.what.c_str(),
                    status_name(res.status), val_ok ? "ok" : "DIFF",
                    div_ok ? "ok" : "BAD", ok ? "PASS" : "FAIL");
    }
    return failures;
}

// ── Performance grid with known answers ──────────────────────────────────────
struct Cell { std::size_t degree; const char* coef; std::size_t gdeg; };

auto run_grid(std::mt19937_64& rng) -> void {
    const std::vector<Cell> grid = {
        {10, "small(|c|<=9)", 0}, {10, "small(|c|<=9)", 5},
        {20, "medium(|c|<=1e9)", 0}, {20, "medium(|c|<=1e9)", 5},
        {50, "small(|c|<=9)", 0}, {50, "medium(|c|<=1e9)", 5},
        {100, "small(|c|<=9)", 0}, {100, "medium(|c|<=1e9)", 5},
        {200, "small(|c|<=9)", 0},
    };
    std::printf("\n== performance grid (median of runs; known expected gcd) ==\n");
    std::printf("%6s %18s %5s %8s %10s %14s %s\n",
                "deg", "coef", "gdeg", "runs", "ms/run", "status", "check");
    for (const auto& cell : grid) {
        // Explicit factor magnitudes per mode so the PRODUCT lands at the intended
        // coefficient scale: small -> all factors <=3 (A coeffs ~ deg*9),
        // medium -> G <=9, U/V <=1e6 (A coeffs ~ deg*9e6, guard-safe up to deg 200).
        const std::int64_t mag_g = (cell.coef[0] == 's') ? 3 : 9;
        const std::int64_t mag_uv = (cell.coef[0] == 's') ? 3 : 1000000;
        const unsigned runs = cell.degree <= 50 ? 3 : 1;
        std::vector<std::int64_t> g = random_poly(rng, cell.gdeg, mag_g);
        std::vector<std::int64_t> u = random_poly(rng, cell.degree - cell.gdeg, mag_uv);
        std::vector<std::int64_t> v = random_poly(rng, cell.degree - cell.gdeg, mag_uv);
        std::vector<std::int64_t> a, b;
        if (!int_mul(g, u, a) || !int_mul(g, v, b)) {
            std::printf("%6zu %18s %5zu %8s -- input construction overflowed; cell skipped\n",
                        cell.degree, cell.coef, cell.gdeg, "-");
            continue;
        }
        trim_leading_zeros(a);
        trim_leading_zeros(b);
        CoefficientMap ma = dense_x_poly(a), mb = dense_x_poly(b);
        const std::int64_t lc = g.back();
        std::vector<Rational> expect_ratios(g.size());
        for (std::size_t i = 0; i < g.size(); ++i) expect_ratios[i] = Rational(g[i], lc);
        const CoefficientMap expect = poly_from_ratios(expect_ratios);

        double best_ms = 0;
        std::vector<double> samples;
        GcdResult last{};
        for (unsigned r = 0; r < runs; ++r) {
            auto t0 = std::chrono::steady_clock::now();
            last = gcd_multivariate_checked(ma, mb);
            auto t1 = std::chrono::steady_clock::now();
            samples.push_back(std::chrono::duration<double, std::milli>(t1 - t0).count());
        }
        std::sort(samples.begin(), samples.end());
        best_ms = samples[samples.size() / 2];
        const bool exact = maps_equal(last.value, expect);
        const bool div = divides_into(ma, last.value) && divides_into(mb, last.value);
        // A refusal degrades to the neutral 1, which COINCIDES with the true
        // answer on coprime pairs -- never let that read as success.
        const char* check = !algebra::detail::poly_ops::gcd_completed(last)
            ? (exact ? "refused(degenerate-match)" : "refused")
            : (exact ? (div ? "ok" : "DIVIDES-BAD") : "ANOMALY(U,V not coprime?)");
        std::printf("%6zu %18s %5zu %8u %10.2f %14s %s\n",
                    cell.degree, cell.coef, cell.gdeg, runs, best_ms,
                    status_name(last.status), check);
    }
}

// Mirror of the library's monic normalization (divide by lc, then sign-flip).
auto monic_copy(CoefficientMap m) -> CoefficientMap {
    if (m.empty()) return m;
    const Rational lc = m.rbegin()->second;
    if (lc == Rational{0}) return m;
    for (auto& [mon, c] : m) c = c / lc;
    if (m.rbegin()->second < Rational{0})
        for (auto& [mon, c] : m) c = -c;
    return m;
}

auto scale_map(const CoefficientMap& m, std::int64_t k) -> CoefficientMap {
    CoefficientMap out;
    for (const auto& [mon, c] : m) out[mon] = c * Rational{k};
    return out;
}

// Convolve ascending integer polys (guide-style known-answer builder).
auto convolve_small(const std::vector<std::int64_t>& a, const std::vector<std::int64_t>& b,
                    std::vector<std::int64_t>& out) -> bool {
    return int_mul(a, b, out);
}

// Roots-of-product builders: U = prod(x - r_i), V = prod(x - s_j) with the root
// sets DISJOINT => U,V share no linear factor => coprime over Q by rigour
// (both split completely over Z, and a common factor would force a shared root).
auto linear_factors(const std::vector<std::int64_t>& roots, std::vector<std::int64_t>& out) -> bool {
    out = {1};   // ascending: the constant 1
    for (const std::int64_t r : roots) {
        std::vector<std::int64_t> step{-r, 1};   // x - r ascending
        std::vector<std::int64_t> next;
        if (!convolve_small(out, step, next)) return false;
        out.swap(next);
    }
    return true;
}

// §13 property battery + known-answer family. Returns failure count.
auto run_property_sweep(std::mt19937_64& rng) -> int {
    int failures = 0, completed = 0, refused = 0, cofactor_skips = 0;
    std::vector<std::string> problems;
    const auto note = [&](const std::string& s) {
        ++failures;
        if (problems.size() < 6) problems.push_back(s);
    };

    for (int trial = 0; trial < 120; ++trial) {
        const bool constructed = (trial % 2 == 0);
        CoefficientMap ma, mb, expect;
        std::vector<std::int64_t> gvec;
        if (constructed) {
            const std::size_t gdeg = 1 + (trial / 2) % 6;          // 1..6
            const std::size_t fdeg = 4 + (trial / 2) % 15;         // 4..18 factors
            std::vector<std::int64_t> pool;
            for (std::int64_t v = -4; v <= 4; ++v) pool.push_back(v);
            std::shuffle(pool.begin(), pool.end(), rng);
            const std::size_t half = pool.size() / 2;
            std::vector<std::int64_t> ur(pool.begin(), pool.begin() + half);
            std::vector<std::int64_t> vr(pool.begin() + std::min(half + 1, pool.size()), pool.end());
            ur.resize(std::min(fdeg, ur.size()));
            vr.resize(std::min(fdeg, vr.size()));
            std::vector<std::int64_t> u, v, a, b;
            // Large G magnitudes keep construction well inside the guard while
            // pushing PRS intermediates past it -- known-answer stress for §9.
            gvec = random_poly(rng, gdeg, 10000);
            if (!linear_factors(ur, u) || !linear_factors(vr, v)
                || !convolve_small(gvec, u, a) || !convolve_small(gvec, v, b)) {
                continue;   // construction overflowed the guard: skip deterministically
            }
            trim_leading_zeros(a);
            trim_leading_zeros(b);
            ma = dense_x_poly(a);
            mb = dense_x_poly(b);
            std::vector<Rational> er(gvec.size());
            const std::int64_t lc = gvec.back();
            for (std::size_t i = 0; i < gvec.size(); ++i) er[i] = Rational(gvec[i], lc);
            expect = canonical(poly_from_ratios(er));
        } else {
            const std::size_t deg = 3 + (trial / 2) % 40;
            // Three magnitude tiers cycling: small / medium / LARGE. The large
            // tier pushes PRS intermediates past the int64 guard on purpose so
            // the §9 modular-CRT rung gets exercised on real sweeps.
            const std::int64_t mag =
                (trial % 3 == 0) ? 9 : ((trial % 3 == 1) ? 100000 : 1000000000LL);
            std::vector<std::int64_t> va = random_poly(rng, deg, mag);
            std::vector<std::int64_t> vb = random_poly(rng, deg, mag);
            ma = dense_x_poly(va);
            mb = dense_x_poly(vb);
        }

        GcdResult r = gcd_multivariate_checked(ma, mb);
        if (!algebra::detail::poly_ops::gcd_completed(r)) {
            ++refused;
            if (constructed)
                note("constructed pair refused (status=" + std::string(status_name(r.status)) + ")");
            continue;
        }
        ++completed;
        const CoefficientMap cv = canonical(r.value);

        // P1 divisibility of both inputs
        if (!divides_into(ma, r.value) || !divides_into(mb, r.value))
            note("P1 divisibility failed");
        // P2 symmetry
        GcdResult rs = gcd_multivariate_checked(mb, ma);
        if (!algebra::detail::poly_ops::gcd_completed(rs) || canonical(rs.value) != cv)
            note("P2 symmetry failed");
        // P3 scalar invariance (unit scaling cannot change the monic gcd)
        GcdResult rk = gcd_multivariate_checked(scale_map(ma, 3), scale_map(mb, 3));
        if (!algebra::detail::poly_ops::gcd_completed(rk) || canonical(rk.value) != cv)
            note("P3 scalar-invariance failed");
        // P4 idempotence: gcd(a,a) = monic(a)
        GcdResult ri = gcd_multivariate_checked(ma, ma);
        if (!algebra::detail::poly_ops::gcd_completed(ri) || canonical(ri.value) != canonical(monic_copy(ma)))
            note("P4 idempotence failed");
        // P5 known answer on the constructed family
        if (constructed && cv != expect)
            note("P5 known-answer mismatch");
        // P6 cofactors coprime (recursion-tolerant: refusals counted, not failures)
        auto qa = algebra::detail::poly_ops::divide(ma, r.value).first;
        auto qb = algebra::detail::poly_ops::divide(mb, r.value).first;
        GcdResult rc = gcd_multivariate_checked(qa, qb);
        if (algebra::detail::poly_ops::gcd_completed(rc)) {
            if (!algebra::detail::poly_ops::gcd_is_coprime(rc)) note("P6 cofactors not coprime");
        } else {
            ++cofactor_skips;
        }
    }

    std::printf("\n== property sweep (§13): %d trials ==\n", 120);
    std::printf("completed=%d refused=%d cofactor-recursion-skipped=%d failures=%d\n",
                completed, refused, cofactor_skips, failures);
    for (const auto& p : problems) std::printf("  PROBLEM: %s\n", p.c_str());
    return failures;
}

}  // namespace

int main() {
    std::printf("gcd bench | seed=20261209 | kMaxGcdWorkMonomials=%d | input guard |c|<2^62\n",
                algebra::kMaxGcdWorkMonomials);
    std::mt19937_64 rng(20261209);
    int failures = run_regression_table();
    run_grid(rng);
    failures += run_property_sweep(rng);
    std::printf("\nregression+property failures: %d\n", failures);
    return failures == 0 ? 0 : 1;
}