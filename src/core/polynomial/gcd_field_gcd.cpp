// ── Definitions for <algebra/polynomial/polynomial_gcd.hpp> — field Euclid gcd (R32) ────────
// Split de polynomial_gcd.cpp (PLANO_DIVISAO_ARQUIVOS.md lote 1b): movimento
// puro; tipos e helpers compartilhados vivem em gcd_detail.hpp (interno).
#include <algebra/polynomial/polynomial_gcd.hpp>
#include "core/polynomial/polynomial_detail.hpp"
#include <algebra/polynomial/polynomial_ops.hpp>
#include <algebra/core/limits.hpp>
#include <algebra/numeric/int128.hpp>
#include <algorithm>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
#include "core/polynomial/gcd_detail.hpp"

namespace algebra::detail::poly_ops {

// Field Euclidean gcd over Frac(R)[x], then clear denominators and reduce to
// the primitive part over R (Gauss: the ring gcd of the primitive inputs).
// Returns a refusal (with the reason) rather than a value when a step overflows
// or crosses the named budget.
auto field_gcd(CoefficientMap a, CoefficientMap b, SymbolId x) -> GcdOut {
    auto to_funi = [&x](const CoefficientMap& m) -> FUni {
        FUni u;
        CoefficientMap one{{{}, Rational{1}}};
        for (const auto& [mon, c] : m) {
            std::int64_t ex = 0;
            Monomial rest;
            for (const auto& [n, d] : mon)
                if (n == x) ex = d;                       // identity compare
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
                if (e > std::numeric_limits<std::int64_t>::max() - mm[x])
                    return make_refusal(Refusal::Overflow);
                mm[x] += e;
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

}  // namespace algebra::detail::poly_ops
