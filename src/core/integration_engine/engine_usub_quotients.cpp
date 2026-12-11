// ── Integration Engine v2 — u-sub over quotients (Phases 1+2) ──────────────────────────────────────────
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
// ── u-substitution over quotients (Phases 1+2: division, products, powers) ───
// integral C·g'(x)/d(g(x)) dx = C·G(g(x)), where d is one of the denominator
// shapes we can antidifferentiate directly:
//
//   g              -> log(g)      (d(u) = u; the whole denominator IS g)
//   A·g            -> log(g)      with num/A playing the role of the numerator
//                                  (e.g. 2x/((x²+1)·log(x²+1)): A = x²+1 and
//                                   2x/(x²+1) is exactly (log(x²+1))')
//   1 + g²         -> atan(g)
//   sqrt(1−g²)     -> asin(g)
//   sqrt(1+g²)     -> asinh(g)
//   g^r  (r≠1)     -> g^(1−r)/(1−r)·C   (power rule on the exponent, e.g.
//                                   8x³/(x⁴+1)^(3/2) → −4/sqrt(x⁴+1))
//
// The effective numerator must be a constant multiple of g' (the same quotient
// test u_subst uses on products); a non-constant ratio is an honest refusal.
auto u_quotient(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Div || !e.lhs || !e.rhs)
        return nullptr;
    const Expr& num = *e.lhs;
    const Expr& den = *e.rhs;

    auto is_one = [](const Expr& p) { return p.op == Expr::Op::Number && p.num() == num1(); };
    // A Pow(p, 2) node contributes its base as the inner function g.
    auto square_base = [](const Expr& p) -> const Expr* {
        if (p.op == Expr::Op::Pow && p.lhs && p.rhs && p.rhs->op == Expr::Op::Number
            && p.rhs->num() == NumValue{std::int64_t{2}})
            return p.lhs.get();
        return nullptr;
    };

    // The shape-to-function mapping: which registry row answers each denominator
    // shape. These lookup KEYS are the only function names this module holds —
    // the knowledge of what each function IS lives in funclib.
    auto cand_for = [](std::string_view fn) { return fl::lookup(fn); };

    // One candidate substitution: antiderivative family (ent), inner function g,
    // and — for the product-denominator mode — the OTHER factor A of the
    // denominator (the effective numerator is then num/A). Mode 5 (power) ignores
    // ent and integrates g^r by the power rule instead.
    struct QCand {
        const fl::Entry* ent;
        const Expr* g;
        const Expr* rest; // null unless the denominator is a product A·g
        bool power;       // denominator is g^r; integrate by the power rule
        NumValue r;       // the exponent (power mode only)
    };
    std::vector<QCand> cands;
    cands.push_back({cand_for(fl::name_of(fl::Kind::Log)), &den, nullptr, false, NumValue{}});
    if (den.op == Expr::Op::Add && den.lhs && den.rhs) {
        if (is_one(*den.lhs))
            if (auto b = square_base(*den.rhs))
                if (auto ent = cand_for(fl::name_of(fl::Kind::Atan)))
                    cands.push_back({ent, b, nullptr, false, {}});
        if (is_one(*den.rhs))
            if (auto b = square_base(*den.lhs))
                if (auto ent = cand_for(fl::name_of(fl::Kind::Atan)))
                    cands.push_back({ent, b, nullptr, false, {}});
    }
    if (den.op == Expr::Op::Apply && fl::kind_of(den.sym_id()) == fl::Kind::Sqrt
        && den.args().size() == 1 && den.args()[0]) {
        const Expr& h = *den.args()[0];
        if (h.op == Expr::Op::Sub && h.lhs && h.rhs && is_one(*h.lhs))
            if (auto b = square_base(*h.rhs))
                if (auto ent = cand_for(fl::name_of(fl::Kind::Asin)))
                    cands.push_back({ent, b, nullptr, false, {}}); // sqrt(1−g²)
        if (h.op == Expr::Op::Add && h.lhs && h.rhs && is_one(*h.lhs))
            if (auto b = square_base(*h.rhs))
                if (auto ent = cand_for(fl::name_of(fl::Kind::Asinh)))
                    cands.push_back({ent, b, nullptr, false, {}}); // sqrt(1+g²)
    }
    // Product denominator A·g: try each side as g, the other as A. The effective
    // numerator becomes num/A; if that is C·g', the answer is C·log(g).
    if (auto* log_ent = cand_for(fl::name_of(fl::Kind::Log)); den.op == Expr::Op::Mul && den.lhs && den.rhs) {
        cands.push_back({log_ent, den.rhs.get(), den.lhs.get(), false, {}});
        cands.push_back({log_ent, den.lhs.get(), den.rhs.get(), false, {}});
    }
    // Generic reciprocal root: den = sqrt(g) for ANY g — integral C·g'/√g is
    // 2C·√g (the power rule at r = 1/2). Tried LAST: the structured asin/asinh
    // shapes above are the more specific answers and keep precedence.
    if (den.op == Expr::Op::Apply && fl::kind_of(den.sym_id()) == fl::Kind::Sqrt
        && den.args().size() == 1 && den.args()[0]) {
        cands.push_back(
            {nullptr, den.args()[0].get(), nullptr, true, NumValue{std::int64_t{1}} / num2()});
    }
    // Power denominator g^r: the power rule applies to the exponent.
    if (den.op == Expr::Op::Pow && den.lhs && den.rhs) {
        if (auto r_opt = exponent_num(*den.rhs); r_opt && r_opt->ok()) {
            const NumValue one_minus_r = num1() - *r_opt;
            if (one_minus_r != num0()) // r = 1 declines here; LogWhole handles it
                cands.push_back({nullptr, den.lhs.get(), nullptr, true, *r_opt});
        }
    }

    for (const auto& c : cands) {
        auto gp = derivative(UExpr(c.g->clone()), ctx.var); // g'
        if (!gp)
            continue;
        if (gp->op == Expr::Op::Number && gp->num() == num0())
            continue; // g constant
        // Effective numerator: num itself, or num/A for the product denominator.
        UExpr eff =
            c.rest ? Expr::div(UExpr(num.clone()), UExpr(c.rest->clone())) : UExpr(num.clone());
        // Fold both sides into one fraction BEFORE comparing: the chain rule can
        // emit g' as an unfurled product of fractions (log(x²+1)' prints as
        // 1/(x²+1)·(2x)), which only matches the numerator once normalized —
        // and only `together` collapses nested quotients like (2x/(x²+1))/(…).
        // The effective numerator must be a constant multiple of g'.
        auto C_opt = constant_ratio(std::move(eff), std::move(gp), ctx.var);
        if (!C_opt)
            continue; // not a constant ratio
        const NumValue C = *C_opt;
        UExpr prim;
        if (c.power) {
            const NumValue e1 = num1() - c.r; // ∫ g^-r · g' = g^(1-r)/(1-r)
            if (e1 == num0())
                continue;
            prim = Expr::div(Expr::pow(c.g->clone(), Expr::number(e1)), Expr::number(e1));
        } else {
            if (!c.ent)
                continue; // defensive: family row must exist
            std::vector<UExpr> arg;
            arg.push_back(c.g->clone());
            prim = Expr::apply(c.ent->name, std::move(arg));
        }
        if (C == NumValue{std::int64_t{1}})
            return prim;
        return Expr::mul(Expr::number(C), std::move(prim));
    }
    return nullptr;
}

} // namespace detail
} // namespace algebra::engine
