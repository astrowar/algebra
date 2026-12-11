// ── Integration Engine v2 — by-parts (LIATE) + chain-reversal u-sub family ──────────────────────────────────────────
// Split de engine.cpp (PLANO_DIVISAO_ARQUIVOS.md lote 1): movimento puro — corpos
// originais; namespace anônimo -> algebra::engine::detail (engine_detail.hpp).
#include <algebra/integration_engine/engine.hpp>
#include "core/integration_engine/engine_detail.hpp"

#include <algebra/derivative/derivative.hpp>
#include <algebra/equality/equality_check.hpp>
#include <algebra/funclib/funclib.hpp>
#include <algebra/matching/matching.hpp>
#include <algebra/simplify/simplify.hpp>
#include <algebra/manipulation/together.hpp>
#include <algebra/manipulation/cancel.hpp>
#include <algebra/manipulation/apart.hpp>
#include <algebra/manipulation/expand.hpp>
#include <algebra/manipulation/product_pairs.hpp>
#include <algebra/polynomial/polynomial.hpp>
#include <algebra/polynomial/polynomial_from.hpp>

#include <cstdint>
#include <cmath>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace algebra::engine {
namespace detail {
// ∫ u·v' dx = u·v − ∫ u'·v dx, with u the polynomial factor (it differentiates
// to something simpler) and v' the transcendental factor (a known rule integrates
// it). Fires only on the clean polynomial × transcendental product; both-polynomial
// and both-transcendental products decline. The sub-integrals v and ∫u'·v recurse
// through solve(), bounded by the budget; a failure anywhere declines honestly.
auto by_parts(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Mul || !e.lhs || !e.rhs)
        return nullptr;
    const bool lp = is_polynomial(*e.lhs, ctx.var);
    const bool rp = is_polynomial(*e.rhs, ctx.var);
    if (lp == rp)
        return nullptr; // both or neither: decline
    const Expr* poly = lp ? e.lhs.get() : e.rhs.get();
    const Expr* tran = lp ? e.rhs.get() : e.lhs.get();
    // LIATE (doc §3.2) decides WHICH factor is u. Log and inverse-trig outrank
    // the algebraic factor: their derivative rationalises (log' = 1/x,
    // atan' = 1/(1+x²)), so the residual simplifies AND — decisively — the
    // polynomial keeps growing as v instead of vanishing as u'. Keeping the
    // polynomial as u when u' degenerates to a constant maps I onto an expression
    // containing I itself (∫x·log recursed forever until the budget caught it).
    // sin/cos/exp keep poly-as-u: their derivatives do not simplify, and
    // LIATE ranks them BELOW the algebraic factor anyway.
    auto k = fl::kind_of(tran->op == Expr::Op::Apply ? tran->name() : std::string_view{});
    const bool swap =
        (k == fl::Kind::Log || k == fl::Kind::Atan || k == fl::Kind::Asin || k == fl::Kind::Acos);
    const Expr* u = swap ? tran : poly;
    const Expr* vp = swap ? poly : tran;

    auto v = solve(*vp, ctx); // v = ∫ v'
    if (!v)
        return nullptr;
    auto up = derivative(UExpr(u->clone()), ctx.var); // u'
    if (!up)
        return nullptr;

    auto prod = Expr::mul(std::move(up), v->clone()); // u' · v
    // Normalise the residual BEFORE re-integrating: after a LIATE swap the
    // product is (x²/2)·(1/x) — unsimplified, no strategy matches it; folded,
    // it is x/2 and the power rule closes the recursion. Same discipline the
    // textbook reduction assumes ("then integrate the simpler integral").
    // `together` first: it is the pass that folds (x²/2)·(1/x) into x/2;
    // simplify/full_simplify leave that shape alone. Together passes through
    // non-rational expressions unchanged, so transcendental residuals are safe.
    auto prod_n = simplify(together(std::move(prod)));
    if (!prod_n)
        return nullptr;
    auto residual = solve(*prod_n, ctx); // ∫ u'·v
    if (!residual)
        return nullptr;

    auto u_v = Expr::mul(UExpr(u->clone()), std::move(v)); // u · v
    return Expr::sub(std::move(u_v), std::move(residual));
}

// ── u-substitution (sketch): a SEARCH over candidate inner functions ─────────
// Recognizes  integral C·g'(x)·f(g(x)) dx = C·F(g(x))  (F' = f) — the
// chain-rule reversal, with a constant factor C. Candidates come from the
// composite / power nodes of a product integrand; each is tested by checking
// the other factor is C·g' for some constant C (the quotient gfac/g' must
// simplify to a Number), and F(g) is built directly for the families we can
// antidifferentiate. Try/fail/next over the candidates, bounded by the budget —
// "ate esgotar as opcoes de u".

// The core test for ONE candidate pair: `fnode` must be a recognisable composite
// f(g) (a registry row with anti_composed, or a Pow with an exact numeric
// exponent); `gfac` must be a constant multiple C·g'. Returns C·F(g(x)) on
// success, nullptr when this candidate does not fit. Extracted so the direct
// two-side scan and the grouped fallback below share one implementation.
auto chain_reversal(const Expr& fnode, const Expr& gfac, Context& ctx) -> UExpr {
    const Expr* g = nullptr;
    const fl::Entry* ent = nullptr; // registry row when f(g) is a function
    NumValue n;                     // exponent when f(g) is a power
    bool is_pow = false;
    if (fnode.op == Expr::Op::Apply) {
        const auto& a = fnode.args();
        if (a.size() != 1 || !a[0])
            return nullptr;
        ent = fl::lookup(fnode.name());
        if (!ent || !ent->anti_composed)
            return nullptr; // unknown or no chain-reversal rule
        g = a[0].get();
    } else if (fnode.op == Expr::Op::Pow && fnode.lhs && fnode.rhs) {
        // exponent_num folds the parser's unfolded forms (Neg, Number/Number
        // Div), so x^(-1) and x^(3/2) are readable too — the -1 case feeds
        // the log family below.
        auto nv = exponent_num(*fnode.rhs);
        if (!nv || !nv->ok() || !nv->is_exact())
            return nullptr;
        is_pow = true;
        g = fnode.lhs.get();
        n = *nv;
    } else {
        return nullptr;
    }
    auto gp = derivative(UExpr(g->clone()), ctx.var); // g'
    if (!gp)
        return nullptr;
    // The other factor must be a constant multiple of g': gfac = C·g'.
    auto C_opt = constant_ratio(UExpr(gfac.clone()), std::move(gp), ctx.var);
    if (!C_opt)
        return nullptr; // not a constant ratio
    const NumValue C = *C_opt;
    UExpr F;
    if (is_pow) {
        const NumValue e1 = n + num1();
        if (e1 == num0()) {
            // n = -1 → log(g): the registry's log row supplies the rule.
            const auto* log_ent = fl::lookup(fl::name_of(fl::Kind::Log));
            if (!log_ent || !log_ent->anti_composed)
                return nullptr;
            F = log_ent->anti_composed(*g);
        } else {
            F = Expr::div(Expr::pow(g->clone(), Expr::number(e1)), Expr::number(e1));
        }
    } else {
        F = ent->anti_composed(*g);
    }
    if (!F)
        return nullptr;
    if (C == NumValue{std::int64_t{1}})
        return F;
    return Expr::mul(Expr::number(C), std::move(F));
}

auto u_subst(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Mul || !e.lhs || !e.rhs)
        return nullptr;
    // Search: try each factor as the composite f(g); the other must be C·g'.
    for (int side = 0; side < 2; ++side) {
        const Expr& fnode = side == 0 ? *e.rhs : *e.lhs; // candidate f(g)
        const Expr& gfac = side == 0 ? *e.lhs : *e.rhs;  // must be C·g'
        if (auto r = chain_reversal(fnode, gfac, ctx))
            return r;
    }
    return nullptr;
}

// ── grouped u-substitution: structural groupings via product_pairs ───────────
// The hub's tier-3 fallback behind the direct kernels: when the canonical pair
// (f(g), C·g') is NOT a direct side of the binary Mul — the parser associated
// differently (cos(x²)*2*x parses as (cos(x²)·2)·x, burying cos under a Mul)
// — product_pairs enumerates every grouping the tree suggests and each grouping
// re-runs the SAME direct test. Deliberately after u_subst/u_quotient and before
// by_parts: cheap exact kernels first, enumeration only where they decline; the
// shared budget bounds the whole search and confirmed() still vets the result.
auto u_subst_groups(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Mul || !e.lhs || !e.rhs)
        return nullptr;
    for (const auto& p : product_pairs(e)) {
        // Both orientations: either side may be the composite f(g).
        if (auto r = chain_reversal(*p.g, *p.h, ctx))
            return r;
        if (auto r = chain_reversal(*p.h, *p.g, ctx))
            return r;
    }
    return nullptr;
}

} // namespace detail
} // namespace algebra::engine
