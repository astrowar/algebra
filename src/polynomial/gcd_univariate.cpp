// ── Definitions for <algebra/polynomial/polynomial_gcd.hpp> — univariate-in-x helpers + public conversions/content ────────
// Split de polynomial_gcd.cpp (PLANO_DIVISAO_ARQUIVOS.md lote 1b): movimento
// puro; tipos e helpers compartilhados vivem em gcd_detail.hpp (interno).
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

}  // namespace algebra::detail::poly_ops
