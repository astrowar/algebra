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

auto refine_from_inequality(const Atom& a, const std::string& v,
                            const std::map<std::string, Box>& boxes)
    -> Refine {
    Refine r;
    const SymbolId vid = find_symbol(v);   // alvo como identidade (o monomio e key por id)
    auto m = atom_polynomial(a);
    if (!m || m->empty()) return r;
    for (const auto& [mon, c] : *m) {
        (void)c;
        for (const auto& [w, e] : mon)
            if (w != vid) return r;                 // multi-variable: no rule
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
        if (it->first.size() != 1 || it->first.at(vid) == 0) return false;
        return true;
    };
    auto linear = [&]() {
        // Exactly one v^1 monomial plus an optional constant.
        bool has_linear = false;
        for (const auto& [mon, c] : *m) {
            (void)c;
            if (mon.empty()) continue;
            if (mon.size() == 1 && mon.at(vid) == 1) has_linear = true;
            else return false;
        }
        return has_linear;
    };
    if (pure()) {
        auto it = m->begin();
        const Rational& c = it->second;
        std::int64_t e = it->first.at(vid);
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
            else if (mon.size() == 1 && mon.at(vid) == 1) c1 = c;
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
}  // namespace algebra::detail::systems
