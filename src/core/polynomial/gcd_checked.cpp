// ── Definitions for <algebra/polynomial/polynomial_gcd.hpp> — checked top level: completion tracking (R32) ────────
// Split de polynomial_gcd.cpp (PLANO_DIVISAO_ARQUIVOS.md lote 1b): movimento
// puro; tipos e helpers compartilhados vivem em gcd_detail.hpp (interno).
#include <algebra/polynomial/polynomial_gcd.hpp>
#include <algebra/core/key_list.hpp>   // um corpo de sort para a biblioteca inteira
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

using namespace poly_kernel;  // corpos originais citam o kernel sem qualificacao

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

    // The variable count decides the path (one variable -> Q[x] integer kernel). Counted
    // over IDENTITIES, which is what the maps are keyed by; no name collection, so the
    // old text sort (detail::KeyList) is gone from this file too.
    std::size_t n_vars = 0;
    {
        std::vector<SymbolId> seen;
        const auto note = [&seen, &n_vars](SymbolId id) {
            if (std::find(seen.begin(), seen.end(), id) == seen.end()) {
                seen.push_back(id);
                ++n_vars;
            }
        };
        for (const auto& [mon, c] : a) {
            (void)c;
            for (const auto& [id, deg] : mon) {
                (void)deg;
                note(id);
            }
        }
        for (const auto& [mon, c] : b) {
            (void)c;
            for (const auto& [id, deg] : mon) {
                (void)deg;
                note(id);
            }
        }
    }

    // Zero or one variable: the "ring" is ℚ itself. The integer kernel takes
    // over here (polynomial-GCD guide §6/§8): densify -> clear denominators
    // independently -> certify coprimality modularly when a good prime allows
    // -> otherwise run the primitive PRS. Astronomical/negative exponents keep
    // the sparse-map field Euclid (field_gcd) as fallback for those shapes.
    if (n_vars <= 1) {
        // Main variable under grevlex = greatest BY NAME among those present.
        const SymbolId x = n_vars == 1 ? main_variable(a) : kNoSymbol;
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

    const SymbolId x = main_variable(a);   // main variable (largest name, grevlex)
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

}  // namespace algebra::detail::poly_ops
