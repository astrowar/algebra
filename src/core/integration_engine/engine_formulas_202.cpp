// ── Integration Engine v2 — §2.02 #11 exact-differential quotient recognisers ──────────────────────────────────────────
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
// ── §2.02 general formulas: exact-differential quotient recognisers ─────────
// Formula #11: ∫ (f'φ − φ'f)/φ² dx = f/φ        — the reversed QUOTIENT rule
// Formula #12: ∫ (f'φ − φ'f)/(fφ) dx = ln(f/φ)  — the reversed LOG-quotient
// Both are recognised by an exact differential condition, searched over the
// expression's own structure; whatever candidate is found still goes through
// confirmed(), so a false positive can never ship a wrong primitive.

// Same-expression probe for CANDIDATE SELECTION — deliberately STRICTER than
// the suite's deriv_ok oracle: only DECISIVE verdicts pass, never bare Unknown.
// Rationale measured on (x·cos x ± sin x)/x²: the equality engine answers
// Unknown on inequalities this plain (it cannot refute them), so "!= NotEqual"
// admits WRONG candidates whose built primitive then rides Unknown past
// confirmed() as well. Missing a genuine match is an honest refusal; shipping
// a fabricated primitive is not. Three decisive gates, cheapest first:
//   1. structural equality;
//   2. algebraic zero difference — simplify(expand(a-b)) folds to the number 0
//      (recovers genuinely-equal conditions needing distribution,
//      e^x·x − e^x ≟ (x−1)·e^x, while the wrong variant stays -2·sin(x));
//   3. the engine's decisive Equal.
auto same_expr(const Expr& a, const Expr& b) -> bool {
    if (structurally_equal(a, b))
        return true;
    auto diff = Expr::sub(UExpr(a.clone()), UExpr(b.clone()));
    auto folded = simplify(expand(std::move(diff)));
    if (folded && folded->op == Expr::Op::Number && folded->num().ok()
        && folded->num() == NumValue{std::int64_t{0}})
        return true;
    EqualityOptions opts;
    opts.domain_policy = DomainPolicy::CommonDomain;
    auto ea = UExpr(a.clone());
    auto eb = UExpr(b.clone());
    return equals(*ea, *eb, opts).status == EqualityStatus::Equal;
}

// Borrowed pointers of every Variable/Apply node under root (capped).
auto collect_f_candidates(const Expr& root, std::vector<const Expr*>& out) -> void {
    std::vector<const Expr*> stack{&root};
    while (!stack.empty()) {
        const Expr* p = stack.back();
        stack.pop_back();
        if ((p->op == Expr::Op::Apply || p->op == Expr::Op::Variable) && out.size() < 64)
            out.push_back(p);
        if (p->lhs)
            stack.push_back(p->lhs.get());
        if (p->rhs)
            stack.push_back(p->rhs.get());
        for (const auto& a : p->args())
            if (a)
                stack.push_back(a.get());
    }
}

// Candidate set = collected nodes plus their negations (the sign flip matters:
// (sin x − x·cos x)/x² has f = −sin(x)). Negations are stored first, then the
// pointer list is assembled, so no .get() ever dangles across a reallocation.
auto f_candidate_set(const Expr& num, std::vector<UExpr>& storage) -> std::vector<const Expr*> {
    std::vector<const Expr*> borrowed;
    collect_f_candidates(num, borrowed);
    storage.reserve(storage.size() + borrowed.size());
    for (const Expr* b : borrowed)
        storage.push_back(Expr::neg(UExpr(b->clone())));
    std::vector<const Expr*> out = borrowed;
    for (const auto& s : storage)
        out.push_back(s.get());
    return out;
}

auto quotient_rule(const Expr& e, Context& ctx) -> UExpr {
    if (e.op != Expr::Op::Div || !e.lhs || !e.rhs)
        return nullptr;
    // The denominator must present itself as φ² — φ is read straight off the base.
    if (e.rhs->op != Expr::Op::Pow || !e.rhs->lhs || !e.rhs->rhs)
        return nullptr;
    auto two = exponent_num(*e.rhs->rhs);
    if (!two || *two != num2())
        return nullptr;
    const Expr* phi = e.rhs->lhs.get();
    auto phip = derivative(UExpr(phi->clone()), ctx.var);
    if (!phip)
        return nullptr;

    std::vector<UExpr> storage;
    for (const Expr* fc : f_candidate_set(*e.lhs, storage)) {
        auto fp = derivative(UExpr(fc->clone()), ctx.var);
        if (!fp)
            continue;
        // Exact differential condition: f'·φ − φ'·f ≟ numerator.
        auto t1 = Expr::mul(std::move(fp), UExpr(phi->clone()));
        auto t2 = Expr::mul(UExpr(fc->clone()), UExpr(phip->clone()));
        auto cond = Expr::sub(std::move(t1), std::move(t2));
        if (!same_expr(*cond, *e.lhs))
            continue;
        auto F = Expr::div(UExpr(fc->clone()), UExpr(phi->clone()));
        if (confirmed(F, e, ctx.var))
            return F;
    }
    return nullptr;
}

// ── §2.02 formula #11 by undetermined coefficients ───────────────────────────
// quotient_rule above only tries f taken VERBATIM out of the numerator tree, so
// it sees nothing when the antiderivative is (x²+1)/(x+1): x²+1 appears nowhere
// in (−x² + 2x(x+1) − 1). The condition itself is linear in the unknown f, so
// write f = Σ cᵢxⁱ and solve
//     f'·φ − φ'·f ≟ P          (P = numerator, denominator = φ²)
// as a rational linear system — no candidate guessing, no search. Every solution
// still passes confirmed(), so a mis-fit cannot ship.

using CoefficientMap = detail::polynomial::CoefficientMap;
using Monomial = detail::polynomial::Monomial;

} // namespace detail
} // namespace algebra::engine
