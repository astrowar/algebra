// ── Definitions for <algebra/elementary_rules.hpp> (compiled once, not per TU)────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/elementary/elementary_rules.hpp>
#include <algebra/simplify/simplify.hpp>

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace algebra::detail::elementary {

auto elementary_normalize(
        UExpr e, const EqualityContext& ctx,
        equality::ResourceBudget& budget,
        std::vector<std::string>* rule_log ) -> NormalizeResult {
    using E = Expr;
    std::function<int(const E&)> node_count =
        [&](const E& n) -> int {
        int c = 1;
        if (n.lhs) c += node_count(*n.lhs);
        if (n.rhs) c += node_count(*n.rhs);
        for (const auto& a : n.args()) c += node_count(*a);
        return c;
    };
    auto current = std::move(e);
    for (int step = 0; step < budget.max_rewrite_steps; ++step) {
        if (!budget.admit_rewrite_step()) break;
        const std::string before = canonicalize::sort_key(*current);
        current = algebra::simplify(std::move(current));
        current = context_rules_pass(std::move(current), ctx, rule_log);
        if (!budget.admit_ast_nodes(node_count(*current))) break;
        if (canonicalize::sort_key(*current) == before)
            return NormalizeResult{std::move(current), true};
    }
    // Steps exhausted (or a zero-step budget) without a stable key.
    budget.note_stop(equality::BudgetStop::RewriteSteps);
    return NormalizeResult{std::move(current), false};
}
}  // namespace algebra::detail::elementary
