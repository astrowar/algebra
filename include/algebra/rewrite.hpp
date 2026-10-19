#pragma once
// ── Rewrite engine (Phase F) ─────────────────────────────────────────────────
// A general, bounded term-rewriting system on Expr trees.
//
// A RewriteRule maps a pattern (with metavariables) to a replacement,
// optionally guarded by a condition on the bindings. Rules are applied
// bottom-up: children are rewritten before the parent. At each node, rules
// are tried in order and the first one whose pattern matches (and whose
// condition holds) fires. The matched subtree is replaced by the instantiated
// replacement, and the replacement itself is re-checked against the rules
// (cascading) within the same node visit. A full pass with no changes stops
// the loop.
//
// Budgets guarantee termination: max_steps bounds the number of bottom-up
// passes; max_rule_firings bounds total rule firings. When a budget is
// exhausted, the current result is returned as a partial reduction — callers
// must not claim completeness. The budget also guarantees termination even in
// the presence of rules that would cycle (e.g. a → b, b → a).
//
// The engine is intentionally domain-agnostic: it performs structural
// rewrites only. Domain-dependent rules (e.g. "x/x → 1 when x != 0") are
// expressed through the condition, which the caller implements using whatever
// domain information is available.
//
#include <algebra/expr.hpp>
#include <algebra/matching.hpp>

#include <functional>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace algebra {

// ── Condition on bindings ────────────────────────────────────────────────────
// A condition is a predicate over a successful structural match. It receives
// the matched expression and the bindings (pattern_var -> sub-expression) and
// returns true when the rule may fire. Conditions are checked after the
// structural match succeeds, so they can inspect both the matched tree and the
// bindings (e.g. "the bound sub-expression must not contain a division").
using RewriteCondition = std::function<bool(const Expr& expr,
                                             const MatchResult& bindings)>;

// ── RewriteRule ──────────────────────────────────────────────────────────────
// A single rewrite rule: pattern -> replacement, with metavariables and an
// optional guard condition. Metavariables are variable names that act as
// wildcards during matching; they must bind to structurally equal trees in
// every occurrence. Object variables (not in pattern_vars) must match
// literally and are preserved in the replacement.
struct RewriteRule {
    std::string name;              // human-readable rule name
    Expr pattern;                  // the pattern to match against
    Expr replacement;              // the tree to substitute (instantiated with bindings)
    std::set<std::string> pattern_vars;  // metavariable names
    RewriteCondition condition;    // optional guard: must hold to fire

    RewriteRule() = default;
    RewriteRule(std::string n, std::unique_ptr<Expr> p, std::unique_ptr<Expr> r,
                std::set<std::string> pv = {},
                RewriteCondition c = nullptr)
        : name{std::move(n)}, pattern{std::move(*p)}, replacement{std::move(*r)},
          pattern_vars{std::move(pv)}, condition{std::move(c)} {}
};

// ── RuleSet ──────────────────────────────────────────────────────────────────
// A named collection of rules. Rules are applied in order; the first matching
// rule at a node fires.
struct RuleSet {
    std::string name;
    std::string description;
    std::vector<RewriteRule> rules;
};

// ── RewriteContext ───────────────────────────────────────────────────────────
// Execution context for rule application. The budget bounds total rule
// firings; `max_steps` bounds the number of bottom-up passes over the tree.
// Only bottom-up traversal is supported (top-down and one-pass are deferred
// to Phase H).
struct RewriteContext {
    std::string name;
    int max_steps = 100;           // bottom-up passes over the tree
    int max_rule_firings = 1000;   // total rule firings across all passes
};

// ── instantiate ──────────────────────────────────────────────────────────────
// Replace every metavariable in `replacement` with its binding from
// `bindings`. Variables in the replacement that are NOT metavariables (not in
// the pattern's pattern_vars) are preserved as-is. Unbound metavariables are
// left as-is (a programming error; the result is still well-formed).
[[nodiscard]] inline auto instantiate(const Expr& replacement,
                                      const MatchResult& bindings)
    -> std::unique_ptr<Expr> {
    using E = Expr;
    std::function<std::unique_ptr<E>(const E&)> rec = [&](const E& n) {
        if (n.op == E::Op::Variable) {
            auto it = bindings.bindings.find(n.name);
            if (it != bindings.bindings.end())
                return it->second->clone();
            return n.clone();
        }
        auto e = std::make_unique<E>();
        e->op = n.op;
        e->num = n.num;
        e->name = n.name;
        if (n.lhs) e->lhs = rec(*n.lhs);
        if (n.rhs) e->rhs = rec(*n.rhs);
        for (const auto& a : n.args) e->args.push_back(rec(*a));
        return e;
    };
    return rec(replacement);
}

// ── apply_rules ──────────────────────────────────────────────────────────────
// Apply `rule_set` bottom-up to `e`. Each pass walks the tree bottom-up; at
// every node, rules are tried in order and the first one whose pattern
// matches (and whose condition holds) fires. The matched subtree is replaced
// by the instantiated replacement, and the replacement is re-checked against
// the rules in the same pass (so a replacement that itself matches a rule can
// fire again). A pass that made no changes stops the loop.
//
// Returns (result, total_rule_firings).
//
// Budget semantics: max_steps bounds passes; max_rule_firings bounds total
// firings. When either budget is exhausted, the current result is returned
// as-is — it is a partial reduction, not a normal form. Callers must not
// claim completeness.
[[nodiscard]] inline auto apply_rules(std::unique_ptr<Expr> e,
                                       const RuleSet& rule_set,
                                       const RewriteContext& ctx)
    -> std::pair<std::unique_ptr<Expr>, int> {
    using E = Expr;
    int total_firings = 0;

    // Try all rules at a single node. Returns true if any rule fired.
    auto try_rule_at = [&](std::unique_ptr<E>& node) -> bool {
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
    std::function<bool(std::unique_ptr<E>&)> rec = [&](std::unique_ptr<E>& node) -> bool {
        bool child_changed = false;
        if (node->lhs) child_changed |= rec(node->lhs);
        if (node->rhs) child_changed |= rec(node->rhs);
        for (auto& a : node->args) child_changed |= rec(a);
        return child_changed || try_rule_at(node);
    };

    // Iterate passes until stable or the step budget is exhausted.
    for (int step = 0; step < ctx.max_steps; ++step) {
        bool changed = rec(e);
        if (!changed) break;
    }

    return {std::move(e), total_firings};
}

} // namespace algebra
