#pragma once
// ── Diophantine systems — box derivation (Phase 7, internal) ───────────────────
// Exact box (interval) reasoning over the integer variables. A box is only
// ever SHRNK by sound rules:
//   • inequality atoms on a single variable (sign facts, linear bounds)
//   • equation atoms via the dominant-monomial rule: a v^e = −R, where R's
//     bounds are computed exactly from the OTHER variables' current boxes;
//     every monomial of R must involve only already-boxed variables.
// The derivation runs to a fixpoint (boxes only shrink ⇒ it terminates).
// An overflow or an uncomputable bound widens to ±∞ — never to a wrong value.
#include <algebra/polynomial.hpp>   // CoefficientMap + overflow-checked arithmetic
#include <algebra/systems.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <map>
#include <optional>
#include <vector>

namespace algebra {
namespace detail {
namespace systems {

// ── Exact range with ±∞ ends ───────────────────────────────────────────────────

struct Range {
    bool     lo_inf = false;   // lower end = −∞
    bool     hi_inf = false;   // upper end = +∞
    Rational lo{0}, hi{0};     // meaningful ends

    [[nodiscard]] static auto all() -> Range { return Range{true, true, {}, {}}; }
    [[nodiscard]] static auto point(Rational v) -> Range { return Range{false, false, v, v}; }
    [[nodiscard]] auto empty() const -> bool {
        return !lo_inf && !hi_inf && lo > hi;
    }
    // Sum of ranges (endpoint-wise; infinities propagate).
    [[nodiscard]] auto operator+(const Range& o) const -> Range {
        Range r;
        r.lo_inf = lo_inf || o.lo_inf;
        r.hi_inf = hi_inf || o.hi_inf;
        if (!r.lo_inf) {
            auto s = detail::polynomial::safe_add(lo, o.lo);
            if (!s) r.lo_inf = true; else r.lo = *s;
        }
        if (!r.hi_inf) {
            auto s = detail::polynomial::safe_add(hi, o.hi);
            if (!s) r.hi_inf = true; else r.hi = *s;
        }
        return r;
    }
    // Product of ranges (all factors nonnegative — the caller guarantees this
    // by working with power ranges, which are ≥ 0).
    [[nodiscard]] auto operator*(const Range& o) const -> Range {
        Range r;
        r.lo_inf = lo_inf || o.lo_inf;
        r.hi_inf = hi_inf || o.hi_inf;
        if (!r.lo_inf) {
            auto p = detail::polynomial::safe_mul(lo, o.lo);
            if (!p) r.lo_inf = true; else r.lo = *p;
        }
        if (!r.hi_inf) {
            auto p = detail::polynomial::safe_mul(hi, o.hi);
            if (!p) r.hi_inf = true; else r.hi = *p;
        }
        return r;
    }
    // Scale by an exact coefficient (sign flips the ends).
    [[nodiscard]] auto scale(const Rational& c) const -> Range {
        if (c == Rational{0}) return Range::point(Rational{0});
        auto mul = [&](const Rational& a) -> std::optional<Rational> {
            return detail::polynomial::safe_mul(a, c);
        };
        Range r;
        if (c > Rational{0}) {
            r.lo_inf = lo_inf; r.hi_inf = hi_inf;
            if (!r.lo_inf) { auto p = mul(lo); if (!p) r.lo_inf = true; else r.lo = *p; }
            if (!r.hi_inf) { auto p = mul(hi); if (!p) r.hi_inf = true; else r.hi = *p; }
        } else {
            r.lo_inf = hi_inf; r.hi_inf = lo_inf;
            if (!r.lo_inf) { auto p = mul(hi); if (!p) r.lo_inf = true; else r.lo = *p; }
            if (!r.hi_inf) { auto p = mul(lo); if (!p) r.hi_inf = true; else r.hi = *p; }
        }
        return r;
    }
};

// ── Exact integer power / root ────────────────────────────────────────────────

// w^e for w, e ≥ 0 integers; nullopt on int64 overflow (caller widens to ∞).
[[nodiscard]] inline auto ipow(std::int64_t w, std::int64_t e)
    -> std::optional<Rational> {
    __int128 r = 1;
    for (std::int64_t k = 0; k < e; ++k) {
        r *= w;
        if (r > std::numeric_limits<std::int64_t>::max()
            || r < std::numeric_limits<std::int64_t>::min())
            return std::nullopt;
    }
    return Rational{static_cast<std::int64_t>(r)};
}

// Largest k ≥ 0 with k^e ≤ n (n ≥ 0); nullopt on overflow.
[[nodiscard]] inline auto iroot_floor(std::int64_t n, std::int64_t e)
    -> std::optional<std::int64_t> {
    if (e == 1) return n;
    std::int64_t lo = 0, hi = n;
    if (hi > 0) {
        while (lo < hi) {
            std::int64_t mid = lo + (hi - lo + 1) / 2;
            __int128 p = 1;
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

// Smallest k ≥ 0 with k^e ≥ n (n ≥ 0); nullopt on overflow.
[[nodiscard]] inline auto iroot_ceil(std::int64_t n, std::int64_t e)
    -> std::optional<std::int64_t> {
    if (e == 1) return n;
    auto f = iroot_floor(n, e);
    if (!f) return std::nullopt;
    __int128 p = 1;
    for (std::int64_t k = 0; k < e; ++k) p *= *f;
    if (p == n) return *f;
    return *f + 1;
}

// Floor of an exact rational (round toward −∞).
[[nodiscard]] inline auto rfloor(const Rational& n) -> std::int64_t {
    if (n.denominator() == 1) return n.numerator();
    __int128 num = n.numerator(), den = n.denominator();
    if (num >= 0) return static_cast<std::int64_t>(num / den);
    return static_cast<std::int64_t>(-( (1 - num) / den ));
}
// Ceiling of an exact rational.
[[nodiscard]] inline auto rceil(const Rational& n) -> std::int64_t {
    if (n.denominator() == 1) return n.numerator();
    __int128 num = n.numerator(), den = n.denominator();
    if (num <= 0) return static_cast<std::int64_t>(num / den);
    return static_cast<std::int64_t>((num + den - 1) / den);
}

// Largest integer k with k^e ≤ n (exact rational n); nullopt when unbounded
// or not representable. For even e, n must be ≥ 0 (else nullopt).
[[nodiscard]] inline auto floor_root(const Rational& n, std::int64_t e)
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

// Smallest integer k with k^e ≥ n (exact rational n); symmetric above.
[[nodiscard]] inline auto ceil_root(const Rational& n, std::int64_t e)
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

// ── Monomial ranges ─────────────────────────────────────────────────────────────

// The range of w^e (e ≥ 1) over the box of w; ±∞ when not derivable.
// Even e: w^e ≥ 0; odd e: sign follows w.
[[nodiscard]] inline auto power_range(const Box& b, std::int64_t e) -> Range {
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

// Range of the monomial c · ∏ w^e over the current boxes.
[[nodiscard]] inline auto monomial_range(const polynomial::Monomial& mon,
                                         const Rational& c,
                                         const std::map<std::string, Box>& boxes)
    -> Range {
    Range r = Range::point(Rational{1});
    for (const auto& [w, e] : mon)
        r = r * power_range(boxes.at(w), e);
    return r.scale(c);
}

// Sum the per-monomial ranges of a coefficient map.
[[nodiscard]] inline auto map_range(const polynomial::CoefficientMap& m,
                                    const std::map<std::string, Box>& boxes)
    -> Range {
    Range sum = Range::point(Rational{0});
    for (const auto& [mon, c] : m)
        sum = sum + monomial_range(mon, c, boxes);
    return sum;
}

// ── Box refinement from one atom ──────────────────────────────────────────────

struct Refine {
    Box box;                // candidate refinement of the target variable
    bool infeasible = false;
    bool derived = false;
};

// Equation atom: P = Σ m = 0. Take the dominant pure-power monomial
// a·v^e (highest v-exponent, no other variable); the remaining monomials R
// must involve only already-boxed variables. Then v^e = −R/a and exact roots
// of the resulting interval give a (possibly empty) refinement.
[[nodiscard]] inline auto refine_from_equation(const Atom& a, const std::string& v,
                                               const std::map<std::string, Box>& boxes)
    -> Refine {
    Refine r;
    auto m = a.polynomial();
    if (!m) return r;
    if (m->empty()) return r;                      // 0 = 0: tautology
    if (m->size() == 1 && m->begin()->first.empty()) {
        r.infeasible = true;                        // nonzero constant
        return r;
    }
    // Univariate in v (every monomial involves only v): Cauchy bound on the
    // largest root — sound for ANY univariate polynomial:
    //   a·v^e + b_{e-1}·v^{e-1} + ... + b_0 = 0  ⇒  |v| ≤ 1 + max_i |b_i/a|
    // So a single-variable equation always yields a finite box.
    {
        bool uni = true;
        for (const auto& [mon, c] : *m) {
            (void)c;
            for (const auto& [w, ex] : mon) {
                if (w != v) { uni = false; break; }
            }
            if (!uni) break;
        }
        if (uni) {
            Rational a_lead{0};
            std::int64_t e_lead = 0;
            for (const auto& [mon, c] : *m) {
                if (mon.size() == 1 && mon.at(v) > e_lead) { e_lead = mon.at(v); a_lead = c; }
            }
            if (e_lead < 1 || a_lead == Rational{0}) return r;
            Rational M{0};
            for (const auto& [mon, c] : *m) {
                if (!mon.empty() && mon.size() == 1 && mon.at(v) == e_lead) continue;
                auto q = c / a_lead;
                if (q < Rational{0}) q = -q;
                if (q > M) M = q;
            }
            auto B = rceil(M) + 1;
            r.box = Box{std::optional<std::int64_t>{-B}, std::optional<std::int64_t>{B}};
            r.derived = true;
            return r;
        }
    }
    // Pick the dominant monomial: highest exponent of v among monomials
    // containing v; it must be a pure power of v (no other variable).
    const polynomial::Monomial* target = nullptr;
    std::int64_t best_exp = 0;
    for (const auto& [mon, c] : *m) {
        (void)c;
        auto it = mon.find(v);
        if (it == mon.end()) continue;
        if (it->second > best_exp) { best_exp = it->second; target = &mon; }
    }
    if (!target) return r;
    if (target->size() != 1 || target->at(v) != best_exp || best_exp < 1) return r;
    const Rational& a_v = m->at(*target);
    // Rest: every other monomial must avoid v (else its bound depends on v).
    Range R = Range::point(Rational{0});
    for (const auto& [mon, c] : *m) {
        if (&mon == target) continue;
        if (mon.count(v)) return r;
        R = R + monomial_range(mon, c, boxes);
    }
    // a·v^e = −R  →  v^e = −R/a  (the a_v division, not a multiplication)
    Range t;
    auto neg = [&](const Range& x) -> Range {
        Range n;
        n.lo_inf = x.hi_inf; n.hi_inf = x.lo_inf;
        if (!n.lo_inf) n.lo = -x.hi;
        if (!n.hi_inf) n.hi = -x.lo;
        return n;
    };
    t = neg(R).scale(Rational{1} / a_v);
    if (t.empty()) { r.infeasible = true; return r; }
    const bool odd = best_exp % 2 == 1;
    if (!odd) {
        if (t.hi_inf) return r;                      // |v| unbounded: no box
        if (!t.hi_inf && t.hi < Rational{0}) { r.infeasible = true; return r; }
        auto B = floor_root(t.hi, best_exp);
        if (!B) return r;
        r.box = Box{std::optional<std::int64_t>{-*B}, std::optional<std::int64_t>{*B}};
        r.derived = true;
        return r;
    }
    std::optional<std::int64_t> lo_b, hi_b;
    if (!t.lo_inf) {
        auto b = ceil_root(t.lo, best_exp);
        if (!b) { r.infeasible = true; return r; }
        lo_b = *b;
    }
    if (!t.hi_inf) {
        auto b = floor_root(t.hi, best_exp);
        if (!b) { r.infeasible = true; return r; }
        hi_b = *b;
    }
    r.box = Box{lo_b, hi_b};
    r.derived = true;
    return r;
}

// Inequality atom: P cmp 0 where P = Σ m over a single variable v.
//   • sign facts on a pure monomial  c·v^e  (v > 0, 2y^3 ≥ 0, …)
//   • linear bounds on  c·v + d        (x + 5 ≤ 0 → x ≤ −5)
// Anything richer is left to the search's leaf evaluation (no bound derived).
[[nodiscard]] inline auto refine_from_inequality(const Atom& a, const std::string& v,
                                                 const std::map<std::string, Box>& boxes)
    -> Refine {
    Refine r;
    auto m = a.polynomial();
    if (!m || m->empty()) return r;
    for (const auto& [mon, c] : *m) {
        (void)c;
        for (const auto& [w, e] : mon)
            if (w != v) return r;                   // multi-variable: no rule
    }
    // P's range over the current box of v:
    Range P = map_range(*m, boxes);
    switch (a.cmp) {
        case Condition::Op::Lt:
            if (!P.lo_inf && P.lo >= Rational{0}) { r.infeasible = true; return r; }
            break;
        case Condition::Op::Le:
            if (!P.lo_inf && P.lo > Rational{0}) { r.infeasible = true; return r; }
            break;
        case Condition::Op::Gt:
            if (!P.hi_inf && P.hi <= Rational{0}) { r.infeasible = true; return r; }
            break;
        case Condition::Op::Ge:
            if (!P.hi_inf && P.hi < Rational{0}) { r.infeasible = true; return r; }
            break;
        default: break;   // Ne: no sign derivation
    }
    // Ne derives no bounds at all (the 'hole' at the excluded value is not
    // expressible as a box) — skip the monomial / linear rules below.
    if (a.cmp == Condition::Op::Ne) return r;
    // Bound derivations on monomial / linear forms.
    auto pure = [&] {
        // Single monomial c·v^e (no constant)?
        if (m->size() != 1) return false;
        auto it = m->begin();
        if (it->first.empty()) return false;
        if (it->first.size() != 1 || it->first.at(v) == 0) return false;
        return true;
    };
    auto linear = [&]() {
        // Exactly one v^1 monomial plus an optional constant.
        bool has_linear = false;
        for (const auto& [mon, c] : *m) {
            (void)c;
            if (mon.empty()) continue;
            if (mon.size() == 1 && mon.at(v) == 1) has_linear = true;
            else return false;
        }
        return has_linear;
    };
    if (pure()) {
        auto it = m->begin();
        const Rational& c = it->second;
        std::int64_t e = it->first.at(v);
        const bool strict = (a.cmp == Condition::Op::Lt || a.cmp == Condition::Op::Gt);
        const bool positive = (a.cmp == Condition::Op::Gt || a.cmp == Condition::Op::Ge);
        if (e % 2 == 1) {
            // c·v^e has the sign of c·v → bound on v's sign.
            const bool want_v_pos = (c > Rational{0}) == positive;
            if (want_v_pos)
                r.box = Box{std::optional<std::int64_t>{strict ? 1 : 0}, {}};
            else
                r.box = Box{{}, std::optional<std::int64_t>{strict ? -1 : 0}};
            r.derived = true;
            return r;
        }
        // Even power: c·v^e ≤ 0 → v = 0; c·v^e < 0 → infeasible.
        const bool want_nonpos = (a.cmp == Condition::Op::Lt || a.cmp == Condition::Op::Le);
        const bool same_sign = (c > Rational{0}) == !want_nonpos;
        if (want_nonpos) {
            if (same_sign) {
                if (strict) { r.infeasible = true; return r; }
                r.box = Box{0, 0};
                r.derived = true;
                return r;
            }
            return r;   // holds for every v: no information
        }
        if (!same_sign) { r.infeasible = true; return r; }
        return r;
    }
    if (linear()) {
        // Re-extract c·v + d.
        Rational c1{0}, d{0};
        for (const auto& [mon, c] : *m) {
            if (mon.empty()) d = c;
            else if (mon.size() == 1 && mon.at(v) == 1) c1 = c;
        }
        if (c1 == Rational{0}) return r;    // no v term after all: nothing to derive
        // P = c·v + d  cmp  0
        const bool strict = (a.cmp == Condition::Op::Lt || a.cmp == Condition::Op::Gt);
        const bool want_neg = (a.cmp == Condition::Op::Lt || a.cmp == Condition::Op::Le);
        const Rational t = -d / c1;        // c·v cmp 0  ⇔  v cmp t (flip if c<0)
        const bool v_lt_t = want_neg == (c1 > Rational{0});
        if (v_lt_t) {
            // v < t (strict) or v ≤ t
            auto f = rfloor(t);
            r.box = Box{{}, std::optional<std::int64_t>{strict ? f - 1 : f}};
            r.derived = true;
            return r;
        }
        auto c_ = rceil(t);
        r.box = Box{std::optional<std::int64_t>{strict ? c_ + 1 : c_}, {}};
        r.derived = true;
        return r;
    }
    return r;
}

}  // namespace systems
}  // namespace detail
} // namespace algebra
