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

#include <algorithm>
#include <limits>
#include <optional>
#include <string>
#include <string_view>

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

// Pseudo-remainder of f over g in R[x]: pre-scale f by lc(g)^(deg f − deg g),
// then long-divide, dividing leading coefficients exactly (the pre-scaling
// keeps each step integral). Stays in R; refuses on any non-exact step.
auto pseudo_remainder(const Univariate& f, const Univariate& g)
    -> std::optional<Univariate> {
    if (u_degree(f) < u_degree(g)) return Univariate(f);
    const std::int64_t i = u_degree(f) - u_degree(g);
    auto bpow = polynomial::pow_map(u_lc(g), i);
    if (!bpow) return std::nullopt;
    auto r0 = u_mul(f, *bpow);
    if (!r0) return std::nullopt;
    Univariate r = std::move(*r0);
    const std::int64_t deg_g = u_degree(g);
    while (!r.empty() && u_degree(r) >= deg_g) {
        auto [qcoeff, rrem] = divide(u_lc(r), g.rbegin()->second);   // exact
        if (!rrem.empty()) return std::nullopt;                      // not integral
        const std::int64_t m = u_degree(r) - deg_g;
        auto gm = u_shift(g, m);
        if (!gm) return std::nullopt;
        auto prod = u_mul(*gm, qcoeff);
        if (!prod) return std::nullopt;
        auto rn = u_sub(r, *prod);
        if (!rn) return std::nullopt;
        r = std::move(*rn);
    }
    return r;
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

    // Zero or one variable: the "ring" is ℚ itself, a field — one field gcd.
    if (vars.size() <= 1) {
        auto g = field_gcd(a, b, vars.empty() ? "" : vars.back());
        if (!g.complete) return g;   // overflow / budget refusal propagates up
        g.value = make_monic(std::move(g.value));
        if (!divide(a, g.value).second.empty() || !divide(b, g.value).second.empty())
            return make_refusal(Refusal::Verification);
        return g;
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
