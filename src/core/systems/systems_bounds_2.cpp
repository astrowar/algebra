// ── Definitions for <algebra/systems_bounds.hpp> (compiled once, not per TU)──────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
// Include the parent first: <systems.hpp> pulls this child header in at
// the bottom of its own body, so a direct child include would mark it seen
// before its declarations exist.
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

// Monomials are keyed by IDENTITY while the box table is still keyed by NAME (that map
// is part of the module's reporting contract — rekeying it is its own step). The decode
// happens HERE, at the single boundary between the two worlds, once per variable.
auto monomial_range(const polynomial::Monomial& mon,
                    const Rational& c,
                    const std::map<std::string, Box>& boxes)
    -> Range {
    Range r = Range::point(Rational{1});
    for (const auto& [w, e] : mon)
        r = r * power_range(boxes.at(std::string(name_of(w))), e);
    return r.scale(c);
}

auto map_range(const polynomial::CoefficientMap& m,
               const std::map<std::string, Box>& boxes)
    -> Range {
    Range sum = Range::point(Rational{0});
    for (const auto& [mon, c] : m)
        sum = sum + monomial_range(mon, c, boxes);
    return sum;
}

auto refine_from_equation(const Atom& a, const std::string& v,
                          const std::map<std::string, Box>& boxes)
    -> Refine {
    Refine r;
    const SymbolId vid = find_symbol(v);   // a variavel alvo como identidade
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
                if (w != vid) { uni = false; break; }
            }
            if (!uni) break;
        }
        if (uni) {
            Rational a_lead{0};
            std::int64_t e_lead = 0;
            for (const auto& [mon, c] : *m) {
                if (mon.size() == 1 && mon.at(vid) > e_lead) { e_lead = mon.at(vid); a_lead = c; }
            }
            if (e_lead < 1 || a_lead == Rational{0}) return r;
            Rational M{0};
            for (const auto& [mon, c] : *m) {
                if (!mon.empty() && mon.size() == 1 && mon.at(vid) == e_lead) continue;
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
        auto it = mon.find(vid);
        if (it == mon.end()) continue;
        if (it->second > best_exp) { best_exp = it->second; target = &mon; }
    }
    if (!target) return r;
    if (target->size() != 1 || target->at(vid) != best_exp || best_exp < 1) return r;
    const Rational& a_v = m->at(*target);
    // Rest: every other monomial must avoid v (else its bound depends on v).
    Range R = Range::point(Rational{0});
    for (const auto& [mon, c] : *m) {
        if (&mon == target) continue;
        if (mon.count(vid)) return r;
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
}  // namespace algebra::detail::systems
