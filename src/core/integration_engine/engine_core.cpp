// ── Integration Engine v2 — core: strategy hub, verification, public entry ─────────
// Split de engine.cpp (PLANO_DIVISAO_ARQUIVOS.md lote 1): movimento puro. O hub
// (solve + tabela de tiers) e a verificação (§14) vivem em detail; integrate() é
// a entrada pública do módulo e permanece em algebra::engine.
#include <algebra/integration_engine/engine.hpp>
#include "core/integration_engine/engine_detail.hpp"

#include <algebra/derivative/derivative.hpp>
#include <algebra/equality/equality_check.hpp>
#include <algebra/funclib/funclib.hpp>
#include <algebra/simplify/simplify.hpp>

#include <string>
#include <utility>

namespace algebra::engine {
namespace detail {

// ── the first_of combinator: a fold over the callback table ──────────────────
// THE TECHNIQUE HUB — ordered simplest → most complex (hub discipline):
// every tier may decline, and each recursive call re-enters this SAME hub, so
// no deeper technique can outrank a shallower one inside sub-integrals either.
//   Tier 1  identities & linearity — algebraic, zero search
//   Tier 2  direct chain-reversal kernels — O(tree), registry-backed, exact
//   Tier 3  grouped u-sub + exact-differential quotients — enumeration fallback
//            (product_pairs) and reversed quotient rules (§2.02 #11/#12)
//   Tier 4  by-parts — LIATE-guided recursion (the only polynomial×transcendental rule)
//   Tier 5  shape rules — powers, reciprocals, affine composites
//   Tier 6  registry direct rows — per-function primitives
//   Tier 7  reduction formulas — families reducing to themselves at n−1
//   Tier 8  trigonometric machinery — identities, squares, power reductions
//   Tier 9  rational decomposition bridge — apart() feeding linearity (§2.02 #15)
//   Tier 10 identity retry — re-enter the hub on simplify(e), for integrands
//            whose shape only exists after a relation folds (cosh²−sinh²)
// The shared budget bounds every tier (including all nested recursion); an
// exhausted budget is ResourceLimit, never a non-elementary claim (§12).
auto solve(const Expr& e, Context& ctx) -> UExpr {
    static const Strategy table[] = {
        // Tier 1 — identities & linearity.
        &const_rule,
        &neg_rule,
        &linearity_sum,
        &linearity_scale,
        &scale_div,
        // Tier 2 — direct chain reversal. u_subst before by_parts: a product
        // that is exactly g'(x)·f(g(x)) is handled here; by_parts would only
        // fail on it (the transcendental factor alone is not integrable) and
        // waste firings.
        &u_subst,
        &u_quotient,
        // Tier 3 — grouped u-sub: the same direct test over EVERY structural
        // grouping (cos(x²)*2*x parses as (cos·2)·x, whose canonical pair is
        // no direct side). After the kernels, before by_parts: enumeration is
        // more expensive than any kernel but cheaper than by-parts recursion.
        &u_subst_groups,
        // Tier 3b — reversed quotient recognisers (§2.02 formulas #11/#12):
        // exact-differential conditions over structural candidates, gated by
        // confirmed() so no false positive can ship.
        &quotient_rule,
        &quotient_coeff_rule,
        &log_quotient_rule,
        // §2.02 #6 kernel: ∫P(x)e^(ax+b) by undetermined coefficients. Ahead of
        // by_parts on purpose — the recursive tabular route spends the entire
        // firing budget on these and never returns, so the cheap triangular
        // system has to be offered first.
        &poly_exp_rule,
        // Tier 4 — by_parts sits right after the u-sub family: putting it early
        // keeps the recursive by-parts firing count low instead of paying the
        // whole table per level.
        &by_parts,
        // Tier 5 — shape rules.
        &power_rule,
        // Tier 6 — registry-driven direct rules (one callback per known function
        // with a direct-antiderivative row; replaces the old exp/hyperbolic/
        // log/inverse-trig/tan/cot strategies).
        &self_rule,
        &inv_affine,
        &reciprocal_power,
        &affine_exp,
        &affine_trig,
        &affine_pow,
        &atan_rule,
        &asin_rule,
        // §2.02 #17 with general exact-rational coefficients (unit case above).
        &atan_general_rule,
        // §2.02 extra kernels: affine log and constant-scaled chain reversal
        // (both gated by confirmed()).
        &log_affine_rule,
        &scaled_chain_rule,
        // Tier 7 — reduction formulas (§10): families reducing to themselves.
        &recip_sq_reduction,
        // Tier 8 — trigonometric machinery (§2.3).
        &trig_sq,
        &trig_prod,
        &trig_pow_reduce,
        &trig_half_angle,
        &trig_sin_cos,
        // Tier 9 — partial-fraction bridge: last, because it hands work back to
        // the shallow tiers (linearity + reciprocal rows) rather than solving it.
        &rational_split_rule,
        // Tier 10 — identity retry: recognising integrands that only become
        // visible after the relation folds (cosh²−sinh² → const).
        &simplified_retry,
    };
    for (Strategy s : table) {
        if (ctx.budget <= 0) {
            ctx.ran_out = true;
            return nullptr;
        }
        --ctx.budget;
        if (auto r = s(e, ctx))
            return r; // callback
    }
    return nullptr;
}

// ── verification (§14): the project's derivative oracle ───────────────────────
// Differentiate the candidate, simplify both sides, and compare. Equal is a
// proof; Unknown (the equality engine could not decide) is accepted — the same
// criterion the integration test-suite uses (deriv_matches) — and only NotEqual
// (a proven mismatch) fails. A failed check leaves verified=false; it never
// fabricates a confirmation.
auto confirmed(const UExpr& F, const Expr& integrand, std::string_view var) -> bool {
    auto df = derivative(UExpr(F->clone()), var);
    if (!df)
        return false;
    auto sd = simplify(std::move(df));
    auto si = simplify(UExpr(integrand.clone()));
    if (!sd || !si)
        return false;
    if (structurally_equal(*sd, *si))
        return true;
    EqualityOptions opts;
    opts.domain_policy = DomainPolicy::CommonDomain;
    return equals(*sd, *si, opts).status != EqualityStatus::NotEqual;
}

} // namespace detail

// Mantém o corpo de integrate() idêntico ao original.
using detail::solve;
using detail::confirmed;

auto integrate(const Expr& integrand, std::string_view variable, int budget) -> Result {
    Result res;
    Context ctx;
    ctx.var = variable;
    ctx.budget = budget;
    auto F = solve(integrand, ctx);
    res.firings = budget - ctx.budget;
    if (!F) {
        res.status = ctx.ran_out ? Status::ResourceLimit : Status::Unevaluated;
        return res;
    }
    res.status = Status::Success;
    res.verified = confirmed(F, integrand, variable);
    res.antiderivative = std::move(F);
    return res;
}

} // namespace algebra::engine
