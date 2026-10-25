// ── Definitions for <algebra/rewrite.hpp> (compiled once, not per TU)─────────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/rewrite/rewrite.hpp>

#include <functional>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace algebra {

auto instantiate(const Expr& replacement,
                 const MatchResult& bindings)
    -> UExpr {
    using E = Expr;
    std::function<UExpr(const E&)> rec = [&](const E& n) {
        if (n.op == E::Op::Variable) {
            auto it = bindings.bindings.find(n.name());
            if (it != bindings.bindings.end())
                return it->second->clone();
            return n.clone();
        }
        auto e = std::make_unique<E>();
        e->op = n.op;
        e->num() = n.num();
        e->name() = n.name();
        if (n.lhs) e->lhs = rec(*n.lhs);
        if (n.rhs) e->rhs = rec(*n.rhs);
        for (const auto& a : n.args()) e->args().push_back(rec(*a));
        return e;
    };
    return rec(replacement);
}

auto apply_rules(UExpr e,
                 const RuleSet& rule_set,
                 const RewriteContext& ctx)
    -> std::pair<UExpr, int> {
    int total_firings = 0;

    // Try all rules at a single node. Returns true if any rule fired.
    auto try_rule_at = [&](UExpr& node) -> bool {
        for (const auto& rule : rule_set.rules) {
            if (total_firings >= ctx.max_rule_firings) return false;
            auto m = match(*node, rule.pattern, rule.pattern_vars);
            if (!m.matched) continue;
            if (rule.condition && !rule.condition(*node, m)) continue;

            // Fire the rule.
            total_firings++;
            auto replacement = instantiate(rule.replacement, m);

            // Re-check the replacement against the rules (cascading).
            // A replacement that itself matches a rule can fire again within
            // the same node visit. Bounded by the remaining rule budget.
            bool repl_changed = true;
            while (repl_changed && total_firings < ctx.max_rule_firings) {
                repl_changed = false;
                for (const auto& r2 : rule_set.rules) {
                    if (total_firings >= ctx.max_rule_firings) break;
                    auto m2 = match(*replacement, r2.pattern, r2.pattern_vars);
                    if (!m2.matched) continue;
                    if (r2.condition && !r2.condition(*replacement, m2)) continue;
                    total_firings++;
                    repl_changed = true;
                    replacement = instantiate(r2.replacement, m2);
                    break; // first rule that fires on the replacement
                }
            }

            *node = std::move(*replacement);
            return true;
        }
        return false;
    };

    // Bottom-up traversal: children first, then try rules at this node.
    std::function<bool(UExpr&)> rec = [&](UExpr& node) -> bool {
        bool child_changed = false;
        if (node->lhs) child_changed |= rec(node->lhs);
        if (node->rhs) child_changed |= rec(node->rhs);
        for (auto& a : node->args()) child_changed |= rec(a);
        return child_changed || try_rule_at(node);
    };

    // Iterate passes until stable or the step budget is exhausted.
    for (int step = 0; step < ctx.max_steps; ++step) {
        bool changed = rec(e);
        if (!changed) break;
    }

    return {std::move(e), total_firings};
}
}  // namespace algebra
