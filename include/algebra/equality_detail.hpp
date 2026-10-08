#pragma once
// ── Equality engine — context helpers + polynomial tier (internal) ────────────
// §4   make_universe_filter, guard_implied_by_context
// §4b  try_polynomial_tier (Phase 3)
//
// Internal: include <algebra/equality.hpp>. Assumes the §1–§3 types
// (EqualityContext, EqualityOptions, EqualityResult, ...) are already declared
// — equality.hpp defines them before pulling in this header.

#include <algebra/domain.hpp>
#include <algebra/expr.hpp>
#include <algebra/numeric.hpp>
#include <algebra/polynomial.hpp>

#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace algebra {

// ── 4. Context helpers ────────────────────────────────────────────────────────

// A valuation satisfies the context universe iff it meets every closed-set
// symbol constraint and every rich assumption.
[[nodiscard]] inline auto make_universe_filter(const EqualityContext& ctx)
    -> std::function<bool(const Valuation&)> {
    return [&ctx](const Valuation& v) -> bool {
        for (const auto& [sym, cs] : ctx.symbols) {
            auto it = v.find(sym);
            if (it == v.end()) return false;
            const unsigned region =
                it->second < Rational{0} ? 1u : (it->second == Rational{0} ? 2u : 4u);
            for (auto c : cs)
                if ((region & EqualityContext::sign_regions(c)) == 0u) return false;
        }
        for (const auto& g : ctx.assumptions)
            if (!g.satisfied_at(v)) return false;
        return true;
    };
}

// Sound but intentionally incomplete: literal match against the context.
[[nodiscard]] inline auto guard_implied_by_context(const DomainGuard& g,
                                                   const EqualityContext& ctx)
    -> bool {
    // Rich assumption with the same canonical guard.
    for (const auto& a : ctx.assumptions)
        if (a.key() == g.key()) return true;
    // Closed-set constraint on the bare symbol.
    if (g.arg->op == Expr<Rational>::Op::Variable) {
        auto it = ctx.symbols.find(g.arg->name);
        if (it == ctx.symbols.end()) return false;
        for (auto c : it->second) {
            if (g.kind == GuardKind::Positive && c == Constraint::Positive) return true;
            if (g.kind == GuardKind::NonNegative &&
                (c == Constraint::Positive || c == Constraint::NonNegative)) return true;
            if (g.kind == GuardKind::NonZero &&
                (c == Constraint::Positive || c == Constraint::Negative ||
                 c == Constraint::NonZero)) return true;
        }
    }
    return false;
}

// ── 4b. Polynomial tier (Phase 3) ─────────────────────────────────────────────
// Reached when the canonical forms differ. Both sides are coerced to exact
// rational arithmetic and translated into coefficient maps (polynomial.hpp):
//
//   - equal maps    → Equal (Polynomial). Both sides are then total
//                     functions (polynomials have no domain guards), so
//                     domain equivalence is trivial under either policy.
//   - distinct maps → NotEqual (Polynomial) at an explicit valuation where
//                     both sides evaluate to exact, different values; the
//                     point is re-verified by exact evaluation (try_eval).
//
// Expressions outside the polynomial grammar (variable denominator, function
// call, negative/symbolic exponent) or beyond the exact-arithmetic range are
// Unknown — the rational tier (Phase 4) is the next layer.
template <Numeric N>
[[nodiscard]] auto try_polynomial_tier(EqualityResult<N>& r, const Expr<N>& a,
                                       const Expr<N>& b,
                                       const std::function<bool(const Valuation&)>& universe,
                                       const EqualityContext& context)
    -> EqualityResult<N> {
    const auto ea = coerce_to_rational(a);
    const auto eb = coerce_to_rational(b);

    CoefficientMap pa, pb;
    if (!try_to_polynomial(*ea, pa) || !try_to_polynomial(*eb, pb)) {
        r.diagnostic = "not a polynomial over the base domain "
                       "(rational/rewrite tiers would be needed)";
        return r;
    }

    if (pa == pb) {
        r.status = EqualityStatus::Equal;
        r.method = ProofMethod::Polynomial;
        return r;
    }

    // Distinct maps: certify the difference at an explicit point.
    std::map<std::string, unsigned> regions;
    for (const auto& [sym, cs] : context.symbols) {
        unsigned allowed = 7u;
        for (auto c : cs) allowed &= EqualityContext::sign_regions(c);
        regions[sym] = allowed;
    }
    if (const auto w = find_polynomial_witness(pa, pb, regions)) {
        Valuation v = *w;
        // Complete the valuation: every free variable of both sides and
        // every context symbol needs a value for exact evaluation.
        const auto admissible = [&context](const std::string& s) {
            unsigned reg = 7u;
            if (auto it = context.symbols.find(s); it != context.symbols.end())
                for (auto c : it->second) reg &= EqualityContext::sign_regions(c);
            if (reg & 2u) return Rational{0};
            if (reg & 4u) return Rational{1};
            return Rational{-1};
        };
        for (const auto& s : ea->free_variables())
            if (!v.contains(s)) v[s] = admissible(s);
        for (const auto& s : eb->free_variables())
            if (!v.contains(s)) v[s] = admissible(s);
        for (const auto& [s, cs] : context.symbols)
            if (!v.contains(s)) v[s] = admissible(s);

        if (!universe(v)) {
            r.diagnostic = "polynomial witness violates a context assumption";
            return r;
        }
        const auto va = try_eval(*ea, v);
        const auto vb = try_eval(*eb, v);
        if (!va || !vb || *va == *vb) {
            r.diagnostic = "polynomial witness not re-verifiable by exact "
                           "evaluation (expression beyond the evaluator's reach)";
            return r;
        }
        r.status = EqualityStatus::NotEqual;
        r.method = ProofMethod::Polynomial;
        r.counterexample = std::move(v);
        r.domain_note = "values differ at witness";
        return r;
    }
    r.diagnostic = "distinct polynomials, but no context-admissible witness "
                   "within the exact-arithmetic range";
    return r;
}

}  // namespace algebra
