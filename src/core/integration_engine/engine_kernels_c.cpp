// ── Integration Engine v2 — extra kernel: constant-scaled chain reversal ──────────────────────────────────────────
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
// ∫ c·u'·g(u) dx = c·G(u): the chain reversal whose derivative factor arrives only
// up to a CONSTANT multiple, and expanded — the matrix rows hand over
// (121x/5 + 11)·cos(11x²+10x+6), where u' = 22x+10 is nowhere visible.
auto scaled_chain_rule(const Expr& e, Context& ctx) -> UExpr {
    UExpr scratch;                      // keeps a merged exponential alive
    std::vector<const Expr*> factors;
    flatten_mul(e, factors);
    // Extra exponentials fold into ONE exponential first: exp(a)*exp(b) = exp(a+b),
    // and the chain reversal needs to see exactly one outer function.
    if (auto merged = merge_exp_argument(factors)) {
        std::vector<const Expr*> kept;
        for (const Expr* f : factors) {
            const bool is_exp = fl::kind_of(f->sym_id()) == fl::Kind::Exp && f->args().size() == 1
                                && f->args()[0];
            if (!is_exp)
                kept.push_back(f);
        }
        kept.push_back(merged->get());   // owned by `merged`, alive for this scope
        factors = std::move(kept);
        scratch = std::move(*merged);
    }
    const Expr* gnode = nullptr;
    std::vector<const Expr*> rest;
    for (const Expr* f : factors) {
        if (!gnode && f->op == Expr::Op::Apply && f->args().size() == 1 && f->args()[0]
            && fl::lookup(f->name())) {
            gnode = f;
            continue;
        }
        rest.push_back(f);
    }
    if (!gnode)
        return nullptr;
    const auto* ent = fl::lookup(gnode->name());
    if (!ent || !ent->anti_composed)
        return nullptr;
    auto up = derivative(UExpr(gnode->args()[0]->clone()), ctx.var);
    if (!up)
        return nullptr;
    auto eff = fold_factors(std::move(rest));
    if (!eff)
        return nullptr;
    const auto c = constant_ratio(UExpr(eff->clone()), UExpr(up->clone()), ctx.var);
    if (!c || *c == num0())
        return nullptr;
    auto F = Expr::mul(Expr::number(*c), ent->anti_composed(*gnode->args()[0]));
    if (confirmed(F, e, ctx.var))
        return F;
    return nullptr;
}

} // namespace detail
} // namespace algebra::engine
