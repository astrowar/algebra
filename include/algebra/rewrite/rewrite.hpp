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
#include <algebra/matching/matching.hpp>

#include <functional>
#include <set>
#include <string>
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
    // Ownership (TODO_PRIORITARIO.md P4): IMMUTABLE label as a borrowed pointer —
    // the SYMBOL STORE interns constructor text (process lifetime), literals
    // assigned directly are static. Never points into a temporary.
    const char* name = nullptr;   // human-readable rule name
    Expr pattern;                  // the pattern to match against
    Expr replacement;              // the tree to substitute (instantiated with bindings)
    std::set<std::string> pattern_vars;  // metavariable names (BORDA: o caller
                                         // declara por texto; ver var_ids abaixo)
    // Ids derivados no construtor — é o que o motor usa desde a migração P4
    // (match()/match_ac() tomam SymbolId). O campo textual existe só enquanto
    // a construção por nomes for a borda desta API.
    std::set<SymbolId> var_ids{};
    RewriteCondition condition;    // optional guard: must hold to fire

    RewriteRule() = default;
    RewriteRule(std::string n, UExpr p, UExpr r,
                std::set<std::string> pv = {},
                RewriteCondition c = nullptr)
        : name{intern_ptr(n)}, pattern{std::move(*p)}, replacement{std::move(*r)},
          pattern_vars{std::move(pv)}, condition{std::move(c)} {
        for (const auto& v : pattern_vars) var_ids.insert(intern_name(v));
    }
};

// ── RuleSet ──────────────────────────────────────────────────────────────────
// A named collection of rules. Rules are applied in order; the first matching
// rule at a node fires.
struct RuleSet {
    const char* name = nullptr;        // borrowed, immutable (store/literal)
    std::string description;           // free text: still textual debt (budget)
    std::vector<RewriteRule> rules;
};

// ── RewriteContext ───────────────────────────────────────────────────────────
// Execution context for rule application. The budget bounds total rule
// firings; `max_steps` bounds the number of bottom-up passes over the tree.
// Only bottom-up traversal is supported (top-down and one-pass are deferred
// to Phase H).
struct RewriteContext {
    const char* name = nullptr;        // borrowed, immutable (store/literal)
    int max_steps = 100;           // bottom-up passes over the tree
    int max_rule_firings = 1000;   // total rule firings across all passes
};

// ── instantiate ──────────────────────────────────────────────────────────────
// Replace every metavariable in `replacement` with its binding from
// `bindings`. Variables in the replacement that are NOT metavariables (not in
// the pattern's pattern_vars) are preserved as-is. Unbound metavariables are
// left as-is (a programming error; the result is still well-formed).
[[nodiscard]] auto instantiate(const Expr& replacement,
                               const MatchResult& bindings)
    -> UExpr;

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
[[nodiscard]] auto apply_rules(UExpr e,
                               const RuleSet& rule_set,
                               const RewriteContext& ctx)
    -> std::pair<UExpr, int>;

} // namespace algebra
