// ── Definitions for <algebra/equality_detail.hpp> (compiled once, not per TU)─────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include "core/equality/equality_detail.hpp"
#include "core/domain/domain_detail.hpp"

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

// A cópia local desta função morreu: `algebra::expr_depth` é a consulta pública sobre o dado
// ("Dados != Função"), com o mesmo caminho raiz→folha e o teto kMaxReportedDepth. Duas cópias
// do mesmo cálculo é exatamente o que a campanha de ROM veio tirar.
using algebra::expr_depth;

auto make_universe_filter(const EqualityContext& ctx)
    -> std::function<bool(const Valuation&)> {
    return [&ctx](const Valuation& v) -> bool {
        for (std::size_t i = 0; i < ctx.symbols.size(); ++i) {
            auto it = v.find(intern_name(ctx.symbols.name_at(i)));   // borda: nome -> id
            if (it == v.end()) return false;
            const unsigned region =
                it->second < Rational{0} ? 1u : (it->second == Rational{0} ? 2u : 4u);
            unsigned cs[kMaxConstraintProbe] = {};
            const std::size_t n = ctx.symbols.constraints_at(i, cs, kMaxConstraintProbe);
            for (std::size_t k = 0; k < n && k < kMaxConstraintProbe; ++k)
                if ((region & EqualityContext::sign_regions(static_cast<Constraint>(cs[k]))) == 0u)
                    return false;
        }
        for (const auto& g : ctx.assumptions)
            if (!g.satisfied_at(v)) return false;
        return true;
    };
}

auto guard_implied_by_context(const DomainGuard& g,
                              const EqualityContext& ctx)
    -> bool {
    // Rich assumption with the same canonical guard.
    for (const auto& a : ctx.assumptions)
        if (same_guard(a, g)) return true;
    // Closed-set constraint on the bare symbol.
    if (g.arg->op == Expr::Op::Variable) {
        unsigned cs[kMaxConstraintProbe] = {};
        const std::size_t n = ctx.symbols.find(g.arg->name(), cs, kMaxConstraintProbe);
        if (n == detail::ConstraintMap::kNotFound) return false;
        for (std::size_t i = 0; i < n && i < kMaxConstraintProbe; ++i) {
            const auto c = static_cast<Constraint>(cs[i]);
            if (g.kind == GuardKind::Positive && c == Constraint::Positive) return true;
            if (g.kind == GuardKind::NonNegative &&
                (c == Constraint::Positive || c == Constraint::NonNegative)) return true;
            if (g.kind == GuardKind::NonZero &&
                (c == Constraint::Positive || c == Constraint::Negative ||
                 c == Constraint::NonZero)) return true;
        }
    }
    // A *stronger* sign fact on the SAME expression implies the guard:
    // Positive(f) ⇒ NonZero(f) / NonNegative(f); NonNegative(f) ⇒ NonZero(f).
    // Discharged only when the context actually asserts it — never from the fact
    // that the two sides' normalizations happened to match.
    auto rank = [](GuardKind k) { return k == GuardKind::NonZero ? 0
                                        : k == GuardKind::NonNegative ? 1 : 2; };
    if (g.arg) {
        const auto gk = detail::canonicalize::sort_key(*g.arg);
        for (const auto& a : ctx.assumptions)
            if (a.arg && detail::canonicalize::sort_key(*a.arg) == gk
                && rank(a.kind) >= rank(g.kind))
                return true;
    }
    return false;
}

auto guard_discharged(const DomainGuard& g,
                      const EqualityContext& ctx)
    -> bool {
    return domain::guard_trivially_true(g) || guard_implied_by_context(g, ctx);
}

auto same_domain_equivalence(const domain::DomainInfo& da,
                             const domain::DomainInfo& db,
                             const EqualityContext& ctx)
    -> bool {
    const bool all_discharged =
        std::all_of(da.guards.begin(), da.guards.end(),
                    [&](const auto& g) { return guard_discharged(g, ctx); })
        && std::all_of(db.guards.begin(), db.guards.end(),
                       [&](const auto& g) { return guard_discharged(g, ctx); });
    return domain::same_domain(da, db) || all_discharged;
}

auto common_domain_conditions(const domain::DomainInfo& da,
                              const domain::DomainInfo& db,
                              const EqualityContext& ctx)
    -> std::pair<std::vector<DomainGuard>, std::string> {
    std::vector<DomainGuard> conds;
    auto add = [&](const DomainGuard& g) {
        if (guard_discharged(g, ctx)) return;
        if (std::none_of(conds.begin(), conds.end(),
                         [&](const auto& c) { return same_guard(c, g); }))
            conds.push_back(g);
    };
    for (const auto& g : da.guards) add(g);
    for (const auto& g : db.guards) add(g);
    const std::string note = (!domain::same_domain(da, db))
        ? "original domains differ; equality on common domain" : std::string{};
    return {std::move(conds), note};   // `note` is const: copied
}

auto has_apply(const Expr& e) -> bool {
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
            for (const auto& a : e.args())
                if (has_apply(*a)) return true;
            return false;
        }
    }
}
}  // namespace algebra::detail::equality
