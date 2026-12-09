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
#include <algebra/numeric/rational_number.hpp>
#include <algebra/polynomial/polynomial_detail.hpp>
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
        if (coeffs[i] != 0) m[Monomial{{"x", static_cast<std::int64_t>(i)}}] = Rational(coeffs[i]);
    return m;
}

auto poly_from_ratios(const std::vector<Rational>& rs) -> CoefficientMap {
    CoefficientMap m;
    for (std::size_t i = 0; i < rs.size(); ++i)
        if (rs[i] != Rational{0}) m[Monomial{{"x", static_cast<std::int64_t>(i)}}] = rs[i];
    return m;
}

// Integer convolution with an exact __int128 accumulator; false if any product
// term leaves the int64 input bound (caller regenerates smaller coefficients).
auto int_mul(const std::vector<std::int64_t>& a, const std::vector<std::int64_t>& b,
             std::vector<std::int64_t>& out) -> bool {
    out.assign(a.size() + b.size() - 1, 0);
    for (std::size_t i = 0; i < a.size(); ++i) {
        for (std::size_t j = 0; j < b.size(); ++j) {
            __int128 acc = static_cast<__int128>(out[i + j]) +
                           static_cast<__int128>(a[i]) * static_cast<__int128>(b[j]);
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
    const auto X = [](std::int64_t e) { return Monomial{{"x", e}}; };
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
        bool ok = val_ok && div_ok && res.completed();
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
        const char* check = !last.completed()
            ? (exact ? "refused(degenerate-match)" : "refused")
            : (exact ? (div ? "ok" : "DIVIDES-BAD") : "ANOMALY(U,V not coprime?)");
        std::printf("%6zu %18s %5zu %8u %10.2f %14s %s\n",
                    cell.degree, cell.coef, cell.gdeg, runs, best_ms,
                    status_name(last.status), check);
    }
}

}  // namespace

int main() {
    std::printf("gcd bench | seed=20261209 | kMaxGcdWorkMonomials=%d | input guard |c|<2^62\n",
                algebra::kMaxGcdWorkMonomials);
    std::mt19937_64 rng(20261209);
    int failures = run_regression_table();
    run_grid(rng);
    std::printf("\nregression failures: %d\n", failures);
    return failures == 0 ? 0 : 1;
}