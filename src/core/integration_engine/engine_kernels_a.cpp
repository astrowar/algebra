// ── Integration Engine v2 — #17 general coefficients + apart bridge + tier-10 retry + #12 log quotient ──────────────────────────────────────────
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
auto log_quotient_rule(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Div || !e.lhs || !e.rhs)
        return nullptr;
    // Every structural pair (A,B) of the denominator is a candidate factorisation
    // f·φ; both orientations feed the condition A'B − A'B ... see formula #12:
    // d/dx ln(A/B) = (A'B − AB')/(AB), so the numerator must BE that difference.
    for (const auto& p : product_pairs(*e.rhs)) {
        for (int flip = 0; flip < 2; ++flip) {
            const Expr* A = flip ? p.h.get() : p.g.get();
            const Expr* B = flip ? p.g.get() : p.h.get();
            auto Ap = derivative(UExpr(A->clone()), ctx.var);
            auto Bp = derivative(UExpr(B->clone()), ctx.var);
            if (!Ap || !Bp)
                continue;
            auto t1 = Expr::mul(std::move(Ap), UExpr(B->clone()));
            auto t2 = Expr::mul(UExpr(A->clone()), std::move(Bp));
            auto cond = Expr::sub(std::move(t1), std::move(t2));
            if (!same_expr(*cond, *e.lhs))
                continue;
            std::vector<UExpr> arg;
            arg.push_back(Expr::div(UExpr(A->clone()), UExpr(B->clone())));
            auto F = Expr::apply(fl::name_of(fl::Kind::Log), std::move(arg));
            if (confirmed(F, e, ctx.var))
                return F;
        }
    }
    return nullptr;
}

auto atan_general_rule(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Div || !e.lhs || !e.rhs)
        return nullptr;
    const Expr& den = *e.rhs;
    if (den.op != Expr::Op::Add || !den.lhs || !den.rhs)
        return nullptr;
    // den = p² + k·f² — one side constant, the other a scaled square (either order).
    const Expr* konst = nullptr;
    const Expr* sq = nullptr;
    if (den.lhs->op == Expr::Op::Number) {
        konst = den.lhs.get();
        sq = den.rhs.get();
    } else if (den.rhs->op == Expr::Op::Number) {
        konst = den.rhs.get();
        sq = den.lhs.get();
    } else {
        return nullptr;
    }
    NumValue k{std::int64_t{1}};
    const Expr* fnode = sq;
    if (sq->op == Expr::Op::Mul && sq->lhs && sq->rhs && sq->lhs->op == Expr::Op::Number
        && sq->lhs->num().ok()) {
        k = sq->lhs->num();
        fnode = sq->rhs.get();
    } else if (sq->op == Expr::Op::Mul && sq->lhs && sq->rhs && sq->rhs->op == Expr::Op::Number
               && sq->rhs->num().ok()) {
        k = sq->rhs->num();
        fnode = sq->lhs.get();
    }
    if (fnode->op != Expr::Op::Pow || !fnode->lhs || !fnode->rhs)
        return nullptr;
    if (!(fnode->rhs->op == Expr::Op::Number && fnode->rhs->num() == num2()))
        return nullptr;
    if (!konst->num().ok() || !konst->num().is_exact())
        return nullptr;
    const Expr& f = *fnode->lhs;
    auto fp = derivative(UExpr(f.clone()), ctx.var);
    if (!fp)
        return nullptr;
    auto r_opt = constant_ratio(UExpr(e.lhs->clone()), std::move(fp), ctx.var);
    if (!r_opt)
        return nullptr;
    auto p = exact_rational_sqrt(konst->num().to_rational());
    auto q = exact_rational_sqrt(k.to_rational());
    if (!p || !q)
        return nullptr; // irrational p or q: decline honestly
    // F = r/(p·q) · atan((q/p)·f)
    const NumValue pq{static_cast<Rational>(*p * *q)};
    const NumValue qp{static_cast<Rational>(*q / *p)};
    auto arg = Expr::mul(Expr::number(qp), UExpr(f.clone()));
    std::vector<UExpr> a;
    a.push_back(std::move(arg));
    return Expr::mul(Expr::number(*r_opt / pq), Expr::apply(fl::name_of(fl::Kind::Atan), std::move(a)));
}

// ── §2.02 formula #15 (and the #13 splitting family): the partial-fraction bridge ──
// ∫ f/((f+a)(f+b)) reduces through apart(): the library already decomposes a
// univariate rational function into simple terms; integrating each term is then
// linearity + the reciprocal/log rows this hub already holds. This rule ONLY
// bridges — it fires when apart changes the shape into a Sum, and recursion on
// each simple term declines immediately (apart leaves those unchanged), so the
// round trip terminates; the budget bounds anything unforeseen.
auto rational_split_rule(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Div || !e.lhs || !e.rhs)
        return nullptr;
    auto ap = apart(UExpr(e.clone()));
    if (!ap || ap->op != Expr::Op::Add)
        return nullptr; // nothing split: single fraction stays
    if (structurally_equal(*ap, e))
        return nullptr;     // apart refused: unchanged
    return solve(*ap, ctx); // linearity closes each simple term
}

// ── tier 10: identity retry — recognise AFTER the relation folds ────────────
// Some integrands are integrable only once a relation fires: cosh²(u)−sinh²(u)
// IS the constant 1, but no rule reads the unfolded difference. This last-resort
// tactic re-enters the hub on simplify(e) — and ONLY when that changes the tree,
// so an unchanged shape cannot loop (the budget bounds anything unforeseen).
// It sits at the END of the hub: every specialised technique keeps its turn
// first; this one merely gives the relations a second audience.
auto simplified_retry(const Expr& e, Context& ctx) -> UExpr {
    auto s = simplify(UExpr(e.clone()));
    if (!s || structurally_equal(*s, e))
        return nullptr;
    return solve(*s, ctx);
}

} // namespace detail
} // namespace algebra::engine
