#pragma once
// ── Equality engine — context helpers (§4, internal) ─────────────────────────
// make_universe_filter, guard implication/discharge, same-domain equivalence,
// common-domain conditions, has_apply. The tier internals split out beside
// this header (pulled in at the bottom, in dependency order):
//   equality_rational_tier.hpp  §4c try_rational_tier (Phase 4)
//   equality_poly_tier.hpp      §4b try_polynomial_tier (Phase 3)
// The §1–§3 types come from <algebra/equality_types.hpp>.
#include <algebra/domain.hpp>
#include <algebra/equality_types.hpp>
#include <algebra/expr.hpp>
#include <algebra/numeric.hpp>
#include <algebra/polynomial.hpp>
#include <algebra/rational.hpp>

#include <algorithm>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace algebra::detail::equality {
// ── 4. Context helpers ────────────────────────────────────────────────────────

// Total node depth (leaf = 1). The preflight recursion gate (RB-20): every
// recursive pass in the pipeline is O(depth), so refusing an over-deep tree
// up front bounds the work — it is a resource stop, not a mathematical claim.
[[nodiscard]] inline auto expr_depth(const Expr& e) -> int {
    int d = 1;
    if (e.lhs) d = std::max(d, 1 + expr_depth(*e.lhs));
    if (e.rhs) d = std::max(d, 1 + expr_depth(*e.rhs));
    for (const auto& c : e.args) d = std::max(d, 1 + expr_depth(*c));
    return d;
}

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
    if (g.arg->op == Expr::Op::Variable) {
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

// A guard is DISCHARGED when it is a context-free mathematical fact
// (guard_trivially_true: even powers ≥ 0, sqrt/abs ≥ 0, exp > 0) or implied
// by the context. Discharged guards never block Equal and are never carried
// as conditions.
[[nodiscard]] inline auto guard_discharged(const DomainGuard& g,
                                           const EqualityContext& ctx)
    -> bool {
    return domain::guard_trivially_true(g) || guard_implied_by_context(g, ctx);
}

// SameDomain obligation: proven domain equivalence — identical guard sets or
// every guard of both sides discharged (trivially true or context-implied).
[[nodiscard]] inline auto same_domain_equivalence(const domain::DomainInfo& da,
                                                  const domain::DomainInfo& db,
                                                  const EqualityContext& ctx)
    -> bool {
    const bool all_discharged =
        std::all_of(da.guards.begin(), da.guards.end(),
                    [&](const auto& g) { return guard_discharged(g, ctx); })
        && std::all_of(db.guards.begin(), db.guards.end(),
                       [&](const auto& g) { return guard_discharged(g, ctx); });
    return da.key() == db.key() || all_discharged;
}

// CommonDomain obligation, part 2: the guards that must be carried as
// explicit conditions (not discharged, deduplicated by key), plus the domain
// note when the original domains differ.
[[nodiscard]] inline auto common_domain_conditions(const domain::DomainInfo& da,
                                                   const domain::DomainInfo& db,
                                                   const EqualityContext& ctx)
    -> std::pair<std::vector<DomainGuard>, std::string> {
    std::vector<DomainGuard> conds;
    auto add = [&](const DomainGuard& g) {
        if (guard_discharged(g, ctx)) return;
        if (std::none_of(conds.begin(), conds.end(),
                         [&](const auto& c) { return c.key() == g.key(); }))
            conds.push_back(g);
    };
    for (const auto& g : da.guards) add(g);
    for (const auto& g : db.guards) add(g);
    const std::string note = (da.key() != db.key())
        ? "original domains differ; equality on common domain" : std::string{};
    return {std::move(conds), std::move(note)};
}

// True when the tree contains a function application.
[[nodiscard]] inline auto has_apply(const Expr& e) -> bool {
    using E = Expr;
    switch (e.op) {
        case E::Op::Apply:  return true;
        case E::Op::Neg:    return has_apply(*e.lhs);
        case E::Op::Add:
        case E::Op::Sub:
        case E::Op::Mul:
        case E::Op::Div:
        case E::Op::Pow:    return has_apply(*e.lhs) || has_apply(*e.rhs);
        default: {
            for (const auto& a : e.args)
                if (has_apply(*a)) return true;
            return false;
        }
    }
}
}  // namespace algebra::detail::equality

#include <algebra/equality_rational_tier.hpp>
#include <algebra/equality_poly_tier.hpp>
