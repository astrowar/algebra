// ── Aritmética de Range e Box — FUNÇÕES LIVRES sobre DADOS PUROS ───────────────────────
// "Dados != Função" (política 2026-12-11). Motivo medido, não estilístico: corpo de função em
// header público é emitido POR TU que o inclui; o core mira flash limitado (ESP32), onde
// lentidão se paga com ROM economizada e o contrário não tem preço. Precedentes no repo:
// num_value_ops.cpp, key_list.cpp, dense_poly.cpp.
#include <algebra/systems/systems_bounds.hpp>
#include <algebra/systems/systems_normalize.hpp>

namespace algebra::detail::systems {

// ── Range ────────────────────────────────────────────────────────────────────────────
auto range_all() -> Range { return Range{true, true, {}, {}}; }

auto range_point(Rational v) -> Range { return Range{false, false, v, v}; }

auto range_empty(const Range& r) -> bool {
    return !r.lo_inf && !r.hi_inf && r.lo > r.hi;
}

auto range_add(const Range& a, const Range& b) -> Range {
    Range r;
    r.lo_inf = a.lo_inf || b.lo_inf;
    r.hi_inf = a.hi_inf || b.hi_inf;
    if (!r.lo_inf) {
        auto s = polynomial::safe_add(a.lo, b.lo);
        if (!s) r.lo_inf = true; else r.lo = *s;
    }
    if (!r.hi_inf) {
        auto s = polynomial::safe_add(a.hi, b.hi);
        if (!s) r.hi_inf = true; else r.hi = *s;
    }
    return r;
}

// Product of ranges: every factor is expected nonnegative (power ranges are ≥ 0 by
// construction — the caller guarantees it).
auto range_mul(const Range& a, const Range& b) -> Range {
    Range r;
    r.lo_inf = a.lo_inf || b.lo_inf;
    r.hi_inf = a.hi_inf || b.hi_inf;
    if (!r.lo_inf) {
        auto p = polynomial::safe_mul(a.lo, b.lo);
        if (!p) r.lo_inf = true; else r.lo = *p;
    }
    if (!r.hi_inf) {
        auto p = polynomial::safe_mul(a.hi, b.hi);
        if (!p) r.hi_inf = true; else r.hi = *p;
    }
    return r;
}

auto range_scale(const Range& r, const Rational& c) -> Range {
    if (c == Rational{0}) return range_point(Rational{0});
    const auto mul = [&c](const Rational& a) -> std::optional<Rational> {
        return polynomial::safe_mul(a, c);
    };
    Range out;
    if (c > Rational{0}) {
        out.lo_inf = r.lo_inf; out.hi_inf = r.hi_inf;
        if (!out.lo_inf) { auto p = mul(r.lo); if (!p) out.lo_inf = true; else out.lo = *p; }
        if (!out.hi_inf) { auto p = mul(r.hi); if (!p) out.hi_inf = true; else out.hi = *p; }
    } else {
        out.lo_inf = r.hi_inf; out.hi_inf = r.lo_inf;      // sinal negativo inverte as pontas
        if (!out.lo_inf) { auto p = mul(r.hi); if (!p) out.lo_inf = true; else out.lo = *p; }
        if (!out.hi_inf) { auto p = mul(r.lo); if (!p) out.hi_inf = true; else out.hi = *p; }
    }
    return out;
}

// −R: reflete os extremos (usado para isolar v^e = −R/a).
auto range_neg(const Range& x) -> Range {
    Range n;
    n.lo_inf = x.hi_inf;
    n.hi_inf = x.lo_inf;
    if (!n.lo_inf) n.lo = -x.hi;
    if (!n.hi_inf) n.hi = -x.lo;
    return n;
}

// ── Box ──────────────────────────────────────────────────────────────────────────────
auto box_finite(const Box& b) -> bool { return b.lo.has_value() && b.hi.has_value(); }

auto box_is_empty(const Box& b) -> bool { return b.lo && b.hi && *b.lo > *b.hi; }

auto box_size(const Box& b) -> std::optional<std::int64_t> {
    if (!box_finite(b)) return std::nullopt;
    return *b.hi - *b.lo + 1;
}

// Interseção com uma refinação candidata (no-op quando a candidata é mais frouxa).
void box_refine(Box& b, std::optional<std::int64_t> nlo, std::optional<std::int64_t> nhi) {
    if (nlo && (!b.lo || *nlo > *b.lo)) b.lo = nlo;
    if (nhi && (!b.hi || *nhi < *b.hi)) b.hi = nhi;
}

auto box_contains(const Box& b, std::int64_t v) -> bool {
    if (b.lo && v < *b.lo) return false;
    if (b.hi && v > *b.hi) return false;
    return true;
}

auto box_eq(const Box& a, const Box& b) -> bool {
    return a.lo == b.lo && a.hi == b.hi;
}

// ── Atom (dado em systems_normalize.hpp) ──────────────────────────────────────────────
auto atom_is_equation(const Atom& a) -> bool { return a.cmp == Condition::Op::Eq; }

auto atom_side(const Atom& a) -> UExpr {
    return Expr::sub(a.lhs->clone(), a.rhs->clone());
}

auto atom_polynomial(const Atom& a) -> std::optional<polynomial::CoefficientMap> {
    polynomial::CoefficientMap m;
    auto side = atom_side(a);
    if (!polynomial::try_to_polynomial(*side, m)) return std::nullopt;
    return m;
}

}  // namespace algebra::detail::systems
