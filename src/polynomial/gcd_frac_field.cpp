// ── Definitions for <algebra/polynomial/polynomial_gcd.hpp> — fraction field over R = Q[remaining variables] ────────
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

}  // namespace algebra::detail::poly_ops
