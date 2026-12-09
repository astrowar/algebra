// ── Definitions for <algebra/polynomial/polynomial_gcd.hpp> ─────────────────
//
// The multivariate GCD, by the standard recursive decomposition (Gauss's
// lemma over the polynomial ring): the gcd of a, b over ℚ[V] is the product of
//   (a) the gcd of the *contents* — the gcd of the coefficient polynomials in
//       the remaining variables, a strictly smaller problem that recurses
//       down to a field, and
//   (b) the gcd of the *primitive parts*, computed over the fraction field of
//       the remaining-variable ring. Field division is exact, so the ordinary
//       Euclidean algorithm converges there; by Gauss's lemma that field gcd is
//       the primitive gcd over the ring, recovered by clearing denominators and
//       dividing out the (recursive) content.
//
// A final verification gate makes the whole thing *sound*: the function either
// returns a common divisor that was checked to divide both inputs, or 1 — it
// never returns a polynomial that does not divide both.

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

namespace algebra::detail::poly_ops {

using polynomial::CoefficientMap;
using polynomial::Monomial;

// A working map that crossed the named budget (kMaxGcdWorkMonomials) stops
// being worth the cost; the caller degrades to the honest answer 1. This is
// the *performance* bound R32 defers to TODO_POLYNOMIAL.md: correctness is
// total, the swell is what is refused.
auto within_budget(const CoefficientMap& m) -> bool {
    return static_cast<int>(m.size()) <= kMaxGcdWorkMonomials;
}

// Why a recursive gcd step stopped short of a completed gcd. A refusal is a
// *degradation to 1*, not a coprimality proof — the public GcdStatus surfaces it.
enum class Refusal { None, Overflow, ResourceLimit, Verification };

// The outcome of one recursive gcd computation, carrying both the value and
// whether it is a *completed* gcd or a refusal. `value` is the (monic) gcd when
// complete and the neutral 1 when a step was refused.
struct GcdOut {
    bool complete = false;
    CoefficientMap value;
    Refusal reason = Refusal::Overflow;
};

GcdOut make_coprime() { return GcdOut{true, CoefficientMap{{{}, Rational{1}}}, Refusal::None}; }
GcdOut make_common(CoefficientMap v) { return GcdOut{true, std::move(v), Refusal::None}; }
GcdOut make_refusal(Refusal r) { return GcdOut{false, CoefficientMap{{{}, Rational{1}}}, r}; }

// The deeper (overflow) refusal wins when several steps are refused at once.
// A completed step (None) carries no reason, so it never masks a refusal.
auto worse_reason(Refusal a, Refusal b) -> Refusal {
    if (a == Refusal::None) return b;
    if (b == Refusal::None) return a;
    auto rank = [](Refusal r) { return static_cast<int>(r); };  // Overflow<ResourceLimit<Verification
    return rank(a) >= rank(b) ? a : b;
}

// Forward declarations for the helpers defined further down.
auto divide_by_content(const Univariate& u, const CoefficientMap& d)
    -> std::optional<Univariate>;
auto field_gcd(CoefficientMap a, CoefficientMap b, std::string_view x) -> GcdOut;
auto gcd_checked_impl(CoefficientMap a, CoefficientMap b) -> GcdOut;

// ── Univariate-in-x helpers ──────────────────────────────────────────────────

auto u_degree(const Univariate& u) -> std::int64_t {
    return u.empty() ? 0 : u.rbegin()->first;
}
auto u_lc(const Univariate& u) -> const CoefficientMap& {
    return u.rbegin()->second;
}
auto u_shift(const Univariate& u, std::int64_t shift)
    -> std::optional<Univariate> {
    if (shift < 0) return std::nullopt;
    Univariate out;
    for (const auto& [exp, c] : u) {
        if (shift > std::numeric_limits<std::int64_t>::max() - exp)
            return std::nullopt;
        auto it = out.find(exp + shift);
        auto s = (it == out.end()) ? polynomial::add_map(CoefficientMap{}, c)
                                  : polynomial::add_map(it->second, c);
        if (!s) return std::nullopt;
        if (it == out.end()) out.emplace(exp + shift, std::move(*s));
        else it->second = std::move(*s);
    }
    return out;
}
auto u_mul(const Univariate& a, const CoefficientMap& factor)
    -> std::optional<Univariate> {
    if (a.empty()) return Univariate{};
    Univariate out;
    for (const auto& [exp, c] : a) {
        auto p = polynomial::mul_map(c, factor);
        if (!p) return std::nullopt;
        auto s = polynomial::add_map(out[exp], *p);
        out[exp] = std::move(*s);
    }
    return out;
}
auto u_sub(const Univariate& a, const Univariate& b) -> std::optional<Univariate> {
    Univariate out = a;
    for (const auto& [exp, c] : b) {
        auto it = out.find(exp);
        auto s = (it == out.end()) ? polynomial::sub_map(CoefficientMap{}, c)
                                  : polynomial::sub_map(it->second, c);
        if (!s) return std::nullopt;
        if (it == out.end()) {
            if (!s->empty()) out.emplace(exp, std::move(*s));
        } else {
            if (s->empty()) out.erase(it);
            else it->second = std::move(*s);
        }
    }
    return out;
}

// ── A fraction field over R = ℚ[remaining variables] ───────────────────────
struct Frac {
    CoefficientMap num;
    CoefficientMap den;   // non-empty; default is the zero element 0/1
    Frac() : num{}, den{{{}, Rational{1}}} {}
    Frac(CoefficientMap n, CoefficientMap d) : num(std::move(n)), den(std::move(d)) {}
    [[nodiscard]] auto zero() const -> bool { return num.empty(); }
};

auto fr_mul(const Frac& a, const Frac& b) -> std::optional<Frac> {
    auto n = polynomial::mul_map(a.num, b.num);
    if (!n) return std::nullopt;
    auto d = polynomial::mul_map(a.den, b.den);
    if (!d) return std::nullopt;
    return Frac(std::move(*n), std::move(*d));
}
auto fr_add(const Frac& a, const Frac& b, bool neg) -> std::optional<Frac> {
    auto ad = polynomial::mul_map(a.num, b.den);
    if (!ad) return std::nullopt;
    auto bd = polynomial::mul_map(b.num, a.den);
    if (!bd) return std::nullopt;
    auto n = neg ? polynomial::sub_map(*ad, *bd) : polynomial::add_map(*ad, *bd);
    if (!n) return std::nullopt;
    auto d = polynomial::mul_map(a.den, b.den);
    if (!d) return std::nullopt;
    return Frac(std::move(*n), std::move(*d));
}
auto fr_div(const Frac& a, const Frac& b) -> std::optional<Frac> {
    auto n = polynomial::mul_map(a.num, b.den);
    if (!n) return std::nullopt;
    auto d = polynomial::mul_map(a.den, b.num);
    if (!d || d->empty()) return std::nullopt;   // division by zero
    return Frac(std::move(*n), std::move(*d));
}

// Univariate-in-x with Frac coefficients.
using FUni = std::map<std::int64_t, Frac>;

auto funi_degree(const FUni& u) -> std::int64_t {
    return u.empty() ? 0 : u.rbegin()->first;
}
auto funi_lc(const FUni& u) -> const Frac& { return u.rbegin()->second; }
auto funi_shift(const FUni& u, std::int64_t k) -> std::optional<FUni> {
    if (k < 0) return std::nullopt;
    FUni out;
    for (const auto& [exp, c] : u) {
        if (k > std::numeric_limits<std::int64_t>::max() - exp) return std::nullopt;
        out[exp + k] = c;
    }
    return out;
}
auto funi_mul(const FUni& a, const FUni& b) -> std::optional<FUni> {
    FUni out;
    for (const auto& [ea, ca] : a)
        for (const auto& [eb, cb] : b) {
            if (eb > std::numeric_limits<std::int64_t>::max() - ea) return std::nullopt;
            auto p = fr_mul(ca, cb);
            if (!p) return std::nullopt;
            auto s = fr_add(out[ea + eb], *p, false);
            if (!s) return std::nullopt;
            if (s->zero()) out.erase(ea + eb);
            else out[ea + eb] = *s;
        }
    return out;
}
auto funi_sub(const FUni& a, const FUni& b, bool neg) -> std::optional<FUni> {
    FUni out = a;
    for (const auto& [e, cb] : b) {
        auto s = fr_add(out[e], cb, neg);
        if (!s) return std::nullopt;
        if (s->zero()) out.erase(e);
        else out[e] = *s;
    }
    // Drop any zero terms already present in `a` so the degree is honest.
    for (auto it = out.begin(); it != out.end(); )
        it = it->second.zero() ? out.erase(it) : std::next(it);
    return out;
}

// Field long division over Frac(R)[x]: f = q·g + r, deg r < deg g.
auto field_divide(FUni f, const FUni& g)
    -> std::optional<std::pair<FUni, FUni>> {
    FUni q;
    if (funi_degree(f) < funi_degree(g)) return std::make_pair(FUni{}, std::move(f));
    const std::int64_t deg_g = funi_degree(g);
    while (!f.empty() && funi_degree(f) >= deg_g) {
        auto c = fr_div(funi_lc(f), funi_lc(g));
        if (!c) return std::nullopt;
        const std::int64_t m = funi_degree(f) - deg_g;
        FUni cm{{0, *c}};                  // the single quotient coefficient, x^0
        auto cmsh = funi_shift(cm, m);     // → c·x^m
        if (!cmsh) return std::nullopt;
        auto qn = funi_sub(q, *cmsh, false);
        if (!qn) return std::nullopt;
        q = std::move(*qn);
        auto prod = funi_mul(*cmsh, g);
        if (!prod) return std::nullopt;
        auto fn = funi_sub(f, *prod, true);
        if (!fn) return std::nullopt;
        f = std::move(*fn);
    }
    return std::make_pair(std::move(q), std::move(f));
}

// ── Public conversions ───────────────────────────────────────────────────────

auto to_univariate(const CoefficientMap& m, std::string_view x)
    -> std::optional<Univariate> {
    Univariate u;
    for (const auto& [mon, c] : m) {
        std::int64_t ex = 0;
        Monomial rest;
        for (const auto& [name, deg] : mon) {
            if (name == x) ex = deg;
            else rest.emplace(name, deg);
        }
        auto s = polynomial::add_map(u[ex], CoefficientMap{{rest, c}});
        if (!s) return std::nullopt;
        u[ex] = std::move(*s);
    }
    return u;
}

auto from_univariate(const Univariate& u, std::string_view x)
    -> CoefficientMap {
    CoefficientMap out;
    for (const auto& [ex, c] : u) {
        for (const auto& [mon, cc] : c) {
            Monomial m = mon;
            if (ex > 0) {
                if (ex > std::numeric_limits<std::int64_t>::max() - m[std::string(x)])
                    return out;
                m[std::string(x)] += ex;
            }
            if (!polynomial::add_term(out, m, cc))
                return out;   // overflow: return what we have
        }
    }
    return out;
}

auto x_degree(const Univariate& u) -> std::int64_t { return u_degree(u); }

auto make_monic(CoefficientMap m) -> CoefficientMap {
    if (m.empty()) return m;
    Rational lc = m.rbegin()->second;
    if (lc != Rational{0} && lc != Rational{1}) {
        bool ok = true;
        for (const auto& [mon, c] : m) {
            (void)mon;
            if (!polynomial::safe_mul(c.numerator(), lc.denominator()) ||
                !polynomial::safe_mul(c.denominator(), lc.numerator()))
                ok = false;
        }
        if (ok)
            for (auto& [mon, c] : m) {
                (void)mon;
                c = c / lc;
            }
    }
    if (m.rbegin()->second < Rational{0})
        for (auto& [mon, c] : m) {
            (void)mon;
            c = -c;
        }
    return m;
}

// gcd of the x-coefficients of `u` (its content) — recurses over the ring and
// reports a refusal when any coefficient-gcd is itself refused.
auto content_checked(const Univariate& u) -> GcdOut {
    GcdOut g{true, CoefficientMap{}, Refusal::None};   // start at the zero polynomial
    for (const auto& [exp, c] : u) {
        (void)exp;
        auto step = gcd_checked_impl(c, g.value);      // recurse: strictly fewer variables
        if (!step.complete) return make_refusal(step.reason);
        g.value = std::move(step.value);
    }
    return g;
}
// Value-only adapter (see the header): the content's value regardless of refusals.
auto content(const Univariate& u) -> CoefficientMap {
    return content_checked(u).value;
}

// Divide every x-coefficient of `u` by the ring element `d` (exact when `d`
// is the content). Refuses if any coefficient is not divisible.
auto divide_by_content(const Univariate& u, const CoefficientMap& d)
    -> std::optional<Univariate> {
    Univariate out;
    if (u.empty()) return out;
    if (d.empty()) return u;
    for (const auto& [exp, c] : u) {
        auto [q, r] = divide(c, d);
        if (!r.empty()) return std::nullopt;   // not actually a common factor
        if (!q.empty()) out.emplace(exp, std::move(q));
    }
    return out;
}

// Field Euclidean gcd over Frac(R)[x], then clear denominators and reduce to
// the primitive part over R (Gauss: the ring gcd of the primitive inputs).
// Returns a refusal (with the reason) rather than a value when a step overflows
// or crosses the named budget.
auto field_gcd(CoefficientMap a, CoefficientMap b, std::string_view x) -> GcdOut {
    auto to_funi = [&x](const CoefficientMap& m) -> FUni {
        FUni u;
        CoefficientMap one{{{}, Rational{1}}};
        for (const auto& [mon, c] : m) {
            std::int64_t ex = 0;
            Monomial rest;
            for (const auto& [n, d] : mon)
                if (n == x) ex = d;
                else rest.emplace(n, d);   // coefficient = the rest, x removed
            CoefficientMap coeff;
            coeff[rest] = c;              // rest may be empty == the 1 monomial
            auto s = fr_add(u[ex], Frac(coeff, one), false);
            u[ex] = *s;
        }
        return u;
    };
    FUni fa = to_funi(a), fb = to_funi(b);
    if (fa.empty()) return make_common(std::move(b));
    if (fb.empty()) return make_common(std::move(a));
    while (!fb.empty()) {
        auto qr = field_divide(fa, fb);   // fa = q·fb + r, deg r < deg fb (by value)
        if (!qr) return make_refusal(Refusal::Overflow);
        fa = std::move(fb);                // fa ← fb;  fb ← r   (degree strictly falls)
        fb = std::move(qr->second);
    }
    // fa is the field gcd. Clear denominators: D = product of all denominators;
    // the coefficient of x^i becomes (D / den_i) · num_i, which lives in R.
    CoefficientMap D{{{}, Rational{1}}};
    for (const auto& [e, fr] : fa) {
        (void)e;
        auto d = polynomial::mul_map(D, fr.den);
        if (!d) return make_refusal(Refusal::Overflow);
        D = std::move(*d);
    }
    if (!within_budget(D)) return make_refusal(Refusal::ResourceLimit);   // denominator swell
    CoefficientMap out;
    for (const auto& [e, fr] : fa) {
        auto [qdiv, rdiv] = divide(D, fr.den);   // D / den_i, exact
        if (!rdiv.empty()) return make_refusal(Refusal::Verification);
        auto term = polynomial::mul_map(qdiv, fr.num);
        if (!term) return make_refusal(Refusal::Overflow);
        for (const auto& [mon, cc] : *term) {
            Monomial mm = mon;
            if (e > 0) {
                if (e > std::numeric_limits<std::int64_t>::max() - mm[std::string(x)])
                    return make_refusal(Refusal::Overflow);
                mm[std::string(x)] += e;
            }
            if (!polynomial::add_term(out, mm, cc)) return make_refusal(Refusal::Overflow);
        }
    }
    // Make it primitive over R, then monic.
    if (!within_budget(out)) return make_refusal(Refusal::ResourceLimit);   // numerator swell
    auto u = to_univariate(out, x);
    if (u) {
        CoefficientMap ct = content(*u);
        if (!ct.empty() && !(ct.size() == 1 && ct[{}] == Rational{1})) {
            auto pr = divide_by_content(*u, ct);
            if (pr) out = from_univariate(*pr, x);
        }
    }
    return make_common(make_monic(std::move(out)));
}

// ── Top level ────────────────────────────────────────────────────────────────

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
namespace {

using IntPoly = std::vector<std::int64_t>;  // ascending; zero = empty vector;
                                            // nonzero => last coeff != 0 (guide §4)

// Full int64 range (was +-2^62): the library-wide guard allows anything
// representable, and the extra 2x headroom flips medium-magnitude PRS cases
// that used to refuse (measured 2026-12-09). INT64_MIN edges are handled
// explicitly: igcd walks in Int128, and the final sign flip refuses rather
// than negating INT64_MIN.
constexpr std::int64_t kKernelBound = std::numeric_limits<std::int64_t>::max();
constexpr std::int64_t kKernelMinBound = std::numeric_limits<std::int64_t>::min();
constexpr std::int64_t kKernelMaxExp = 1 << 20;  // dense-array sanity cap per exponent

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
auto igcd(std::int64_t a, std::int64_t b) -> std::int64_t {
    const Int128 ax = a < 0 ? -static_cast<Int128>(a) : static_cast<Int128>(a);
    const Int128 by = b < 0 ? -static_cast<Int128>(b) : static_cast<Int128>(b);
    Int128 x = ax, y = by;
    while (y != Int128{0}) {
        const Int128 r = x % y;
        x = y;
        y = r;
    }
    return static_cast<std::int64_t>(x);   // |x| <= INT64_MAX by construction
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
enum class DenseStatus { Ok, SparseFallback };

// Dense ascending rational view wrt `x`. Single-symbol keys only (guaranteed
// by the caller's variable collection, checked here anyway).
auto dense_rationals(const CoefficientMap& m, const std::string& x,
                     std::vector<Rational>& out) -> DenseStatus {
    out.clear();
    if (m.empty()) return DenseStatus::Ok;
    std::int64_t max_exp = 0;
    for (const auto& [mon, c] : m) {
        (void)c;
        for (const auto& [name, deg] : mon) {
            if (name != x) return DenseStatus::SparseFallback;
            if (deg < 0 || deg > kKernelMaxExp) return DenseStatus::SparseFallback;
            if (deg > max_exp) max_exp = deg;
        }
    }
    out.assign(static_cast<std::size_t>(max_exp) + 1, Rational{0});
    for (const auto& [mon, c] : m) {
        std::int64_t e = 0;
        for (const auto& [name, deg] : mon) {
            if (name == x) e = deg;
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

// ── §6 primitive pseudo-remainder sequence ───────────────────────────────────

// Pseudo-remainder with NO final b^remaining factor (allowed variant: callers
// primitive-normalize immediately; the omitted scalar is content/sign only).
auto prem_primitive(const IntPoly& A, const IntPoly& B) -> std::optional<IntPoly> {
    if (A.empty()) return IntPoly{};
    if (B.empty()) return std::nullopt;            // division by zero: caller error
    if (A.size() < B.size()) return A;             // guide: remainder is A itself
    const std::int64_t blc = B.back();
    const std::size_t gd = B.size() - 1;
    IntPoly R = A;
    while (!R.empty() && R.size() - 1 >= gd) {
        const std::size_t k = R.size() - 1 - gd;
        const std::int64_t t = R.back();           // lc(R)
        IntPoly out(std::max(R.size(), k + B.size()), 0);
        for (std::size_t i = 0; i < R.size(); ++i) {
            auto s = gmul(blc, R[i]);
            if (!s) return std::nullopt;
            out[i] = *s;
        }
        for (std::size_t j = 0; j < B.size(); ++j) {
            auto pr = gmul(t, B[j]);
            if (!pr) return std::nullopt;
            auto d = gsub(out[j + k], *pr);
            if (!d) return std::nullopt;
            out[j + k] = *d;
        }
        R.swap(out);
        trim_tail(R);                              // cancellations shrink R honestly
    }
    return R;
}

// §6 gcd_primitive over PRIMITIVE integer inputs: positive-lc primitive gcd,
// nullopt on guard refusal. A constant remainder of primitive inputs is ±1,
// so size<=1 surfaces as the unit case (caller maps it to coprime).
auto gcd_prim_int(const IntPoly& Ain, const IntPoly& Bin) -> std::optional<IntPoly> {
    IntPoly a = Ain, b = Bin;
    if (a.empty() || b.empty()) return std::nullopt;   // caller handles zeros
    if (a.size() < b.size()) std::swap(a, b);          // deg A >= deg B
    while (!b.empty()) {
        if (b.size() == 1) return IntPoly{1};          // unit remainder (guide §6)
        auto r = prem_primitive(a, b);
        if (!r) return std::nullopt;
        if (!primitive_part(*r)) return std::nullopt;
        a = std::move(b);
        b = std::move(*r);
    }
    if (a.back() < 0) {
        // Negating INT64_MIN is undefined -- refuse honestly instead.
        for (std::int64_t c : a)
            if (c == std::numeric_limits<std::int64_t>::min()) return std::nullopt;
        for (auto& c : a) c = -c;
    }
    return a;
}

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

}  // namespace

// Turn an internal GcdOut into the public GcdResult. A *completed* gcd classifies
// by its value: a nonzero-constant (unit) gcd is Coprime, a nonconstant gcd is
// Common. A refusal maps its Refusal reason to the matching incomplete status, and
// its `value` is the neutral 1 (a degradation, NOT a coprimality proof).
auto to_public(GcdOut g) -> GcdResult {
    if (g.complete) {
        bool unit = g.value.size() == 1 && g.value.begin()->first.empty();
        return {unit ? GcdStatus::Coprime : GcdStatus::Common, std::move(g.value)};
    }
    GcdStatus st = g.reason == Refusal::Overflow ? GcdStatus::Overflow
                 : g.reason == Refusal::ResourceLimit ? GcdStatus::ResourceLimit
                 : GcdStatus::VerificationFailed;
    return {st, std::move(g.value)};
}

// The checked multivariate gcd. The value math is the R31/R32 content ×
// primitive-part (fraction-field) gcd; what is added is *completion tracking* so
// a step that degrades to 1 is labelled (Overflow / ResourceLimit / Verification)
// instead of masquerading as a coprime answer. This also fixes a latent defect:
// the old code did `*field_gcd(...)` on the multivariate path, dereferencing an
// optional it never checked — a refused field-gcd was undefined behaviour there.
auto gcd_checked_impl(CoefficientMap a, CoefficientMap b) -> GcdOut {
    if (a.empty()) return make_common(make_monic(std::move(b)));   // gcd(0, b) = b
    if (b.empty()) return make_common(make_monic(std::move(a)));   // gcd(a, 0) = a

    // Fast paths (each returns the very answer the general path would compute,
    // so no result ever changes -- only the work of getting there is skipped).
    // (1) a nonzero constant is a unit: gcd(unit, p) is the monic unit 1.
    if (polynomial::is_unit(a) || polynomial::is_unit(b)) return make_coprime();
    // (2) both single-term: the gcd is the term-wise minimum monomial (monic),
    //     or a unit when the two share no variable.
    if (a.size() == 1 && b.size() == 1) {
        const Monomial& ma = a.begin()->first;
        const Monomial& mb = b.begin()->first;
        Monomial g;
        for (const auto& [name, ea] : ma)   // only shared variables survive
            if (auto it = mb.find(name); it != mb.end())
                g[name] = std::min(ea, it->second);
        if (g.empty()) return make_coprime();
        return make_common(make_monic(CoefficientMap{{g, Rational{1}}}));
    }
    // (3) identical inputs: gcd(a, a) is a itself, made monic. Guarded by the
    //     working budget so an over-budget identical pair still falls through
    //     to the general path and is refused exactly as before; within budget
    //     the (a == b) comparison is the only cost.
    if (within_budget(a) && a.size() == b.size() && a == b)
        return make_common(make_monic(std::move(a)));

    // (4) over-budget input: refuse up front. The working set for a polynomial
    //     this large already exceeds the budget, and the general path would
    //     build a decomposition (univariate split + content recursion + the
    //     pseudo-remainder sequence) that peaks several times the input itself
    //     before any internal budget check can fire. Refusing at the top means
    //     the peak is the input's own size, not the swell — the honest
    //     ResourceLimit answer the budget exists to give.
    if (!within_budget(a) || !within_budget(b))
        return make_refusal(Refusal::ResourceLimit);

    std::vector<std::string> vars;
    for (const auto& [mon, c] : a) {
        (void)c;
        for (const auto& [name, deg] : mon) {
            (void)deg;
            if (std::find(vars.begin(), vars.end(), name) == vars.end())
                vars.push_back(name);
        }
    }
    for (const auto& [mon, c] : b) {
        (void)c;
        for (const auto& [name, deg] : mon) {
            (void)deg;
            if (std::find(vars.begin(), vars.end(), name) == vars.end())
                vars.push_back(name);
        }
    }
    std::sort(vars.begin(), vars.end());

    // Zero or one variable: the "ring" is ℚ itself. The integer kernel takes
    // over here (polynomial-GCD guide §6/§8): densify -> clear denominators
    // independently -> certify coprimality modularly when a good prime allows
    // -> otherwise run the primitive PRS. Astronomical/negative exponents keep
    // the sparse-map field Euclid (field_gcd) as fallback for those shapes.
    if (vars.size() <= 1) {
        const std::string x = vars.empty() ? std::string() : vars.back();
        // Integer kernel path (guide §6/§8): densify, clear denominators,
        // certify coprimality modularly when possible, else primitive PRS.
        std::vector<Rational> qa, qb;
        const DenseStatus dsa = dense_rationals(a, x, qa);
        const DenseStatus dsb = dense_rationals(b, x, qb);
        if (dsa == DenseStatus::SparseFallback || dsb == DenseStatus::SparseFallback) {
            // Exotic shapes (astronomical/Laurent exponents, foreign symbols)
            // keep the old sparse-map Euclid, which completes there without
            // allocating a dense array.
            auto g = field_gcd(a, b, x);
            if (!g.complete) return g;
            g.value = make_monic(std::move(g.value));
            if (!divide(a, g.value).second.empty() || !divide(b, g.value).second.empty())
                return make_refusal(Refusal::Verification);
            return g;
        }
        IntPoly ia, ib;
        if (!clear_and_primalize(qa, ia) || !clear_and_primalize(qb, ib))
            return make_refusal(Refusal::Overflow);
        if (ia.size() <= 1 || ib.size() <= 1)
            return make_coprime();          // nonzero constant = unit over Q (guide §2)
        if (certify_coprime_modular(ia, ib))
            return make_coprime();          // §8 certificate: proven, not assumed
        auto gi = gcd_prim_int(ia, ib);
        if (!gi) {
            // §9 dispatcher rung: the integer sequence swelled past the guard
            // while the true gcd may still be small -- reconstruct from
            // machine-word F_p[x] gcds; maximality proven by smallest-degree
            // + exact division (try_modular_candidate), never guessed.
            gi = gcd_modular_certified(ia, ib, x, a, b);
            if (!gi) return make_refusal(Refusal::Overflow);
        }
        if (gi->size() <= 1) return make_coprime();
        CoefficientMap out;
        for (std::size_t i = 0; i < gi->size(); ++i) {
            // The dense vector keeps interior zeros; the coefficient map must
            // NOT (the legacy path rebuilt through add_term, which erases them --
            // a stray {x,1}:0 term changed print()/equality shapes downstream).
            if ((*gi)[i] == 0) continue;
            Monomial key = (i == 0) ? Monomial{} : Monomial{{x, static_cast<std::int64_t>(i)}};
            out[key] = Rational((*gi)[i]);
        }
        auto g = make_monic(std::move(out));
        if (!divide(a, g).second.empty() || !divide(b, g).second.empty())
            return make_refusal(Refusal::Verification);
        return make_common(g);
    }

    const std::string x = vars.back();   // main variable (largest name, grevlex)
    auto ua = to_univariate(a, x);
    auto ub = to_univariate(b, x);
    if (!ua || !ub) return make_refusal(Refusal::Overflow);

    // The content recursion is the second swell point: bound its arguments so a
    // deep multivariate input stops recursing at a known cost instead of paying
    // for the whole sub-gcd.
    auto ca = content_checked(*ua);
    auto cb = content_checked(*ub);
    if (!ca.complete || !cb.complete)
        return make_refusal(worse_reason(ca.complete ? Refusal::None : ca.reason,
                                          cb.complete ? Refusal::None : cb.reason));
    if (!within_budget(ca.value) || !within_budget(cb.value))
        return make_refusal(Refusal::ResourceLimit);
    // The gcd of the two contents is a strictly smaller problem (it recurses);
    // bound its arguments first, then compute it as a checked gcd in its own
    // right.
    auto gcont = gcd_checked_impl(ca.value, cb.value);
    if (!gcont.complete) return make_refusal(gcont.reason);
    if (!within_budget(gcont.value)) return make_refusal(Refusal::ResourceLimit);
    CoefficientMap g_content = gcont.value;
    auto da = divide_by_content(*ua, g_content);
    auto db = divide_by_content(*ub, g_content);
    if (!da || !db) return make_refusal(Refusal::Overflow);   // content bookkeeping refused

    auto g_prim = field_gcd(from_univariate(*da, x), from_univariate(*db, x), x);
    if (!g_prim.complete) return make_refusal(g_prim.reason);
    CoefficientMap g = std::move(g_prim.value);
    if (!g_content.empty()) {
        auto gc = polynomial::mul_map(g_content, g);
        if (!gc) return make_refusal(Refusal::Overflow);
        g = std::move(*gc);
    }
    g = make_monic(std::move(g));

    // Soundness gate: keep `g` only if it genuinely divides both inputs.
    if (!divide(a, g).second.empty() || !divide(b, g).second.empty())
        return make_refusal(Refusal::Verification);
    return GcdOut{true, std::move(g), Refusal::None};
}

// Public, value-only adapter (the pre-existing signature). A refusal and a true
// coprime both surface as 1 here — that ambiguity is exactly what
// gcd_multivariate_checked exists to resolve.
auto gcd_multivariate(const CoefficientMap& a, const CoefficientMap& b)
    -> CoefficientMap {
    // Over-budget inputs are refused before any copy is made: the working set
    // for such a polynomial exceeds the budget, so building it (or the two
    // by-value copies the checked core needs) would peak far above the input.
    if (!within_budget(a) || !within_budget(b))
        return CoefficientMap{{{}, Rational{1}}};
    return gcd_checked_impl(a, b).value;
}

// Public, checked adapter (see the header): distinguishes a completed gcd from a
// budget/overflow/verification refusal.
auto gcd_multivariate_checked(const CoefficientMap& a, const CoefficientMap& b)
    -> GcdResult {
    if (!within_budget(a) || !within_budget(b))
        return to_public(make_refusal(Refusal::ResourceLimit));
    return to_public(gcd_checked_impl(a, b));
}

}  // namespace algebra::detail::poly_ops
