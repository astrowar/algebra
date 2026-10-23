#pragma once
// ── Replace / ReplaceAll (spec §4, implementation steps 1–3) ─────────────────
// Root application and top-down tree application of a validated Rule list.
//
// replace:      tries the rules, in list order, against the whole
//               expression only; the first one that matches fires. When no
//               rule matches, an intact copy of the input is returned.
//
// replace_all:  single top-down pass. At every node the rules are tried in
//               list order and the first one that matches replaces the node
//               — the original children are not visited and the replacement
//               is not re-tested in this pass. When no rule matches, the
//               original children are visited in structural order and the
//               node is rebuilt; the rebuilt parent is not re-tested in the
//               same pass. One pass only: FixedPoint looping and cycle
//               detection are the job of ReplaceRepeated (a later step).
//
// Ownership: the result owns its own tree; the input is never mutated.
//
#include <algebra/rewrite/rule.hpp>

#include <vector>

namespace algebra {

// ── Status ──────────────────────────────────────────────────────────────────
enum class RewriteStop {
    SinglePass,     // the single pass completed (replace / replace_all)
    FixedPoint,     // consecutive states structurally equal (ReplaceRepeated)
    CycleDetected,  // a previously seen state recurred (ReplaceRepeated)
    ResourceLimit,  // a budget was exhausted
    Unsupported     // a guard/condition could not be evaluated
};

// Work done by one rewrite pass. NOTE the name: `ResourceUsage` (the equality
// engine's accounting struct, <algebra/equality/equality_types.hpp>) is a
// different type with different fields — including both headers in one TU used
// to be a redefinition, and a program that mixed them across TUs was an ODR
// violation with no diagnostic. Keep the two names apart.
struct RewriteUsage {
    long long rules_tried = 0;
    long long rules_fired = 0;
};

struct RewriteResult {
    UExpr         expression;  // owned result (intact copy when !changed)
    bool          changed     = false;
    RewriteStop   stop        = RewriteStop::SinglePass;
    RewriteUsage  usage{};
};

struct ReplaceOptions {
    // Bounds rule firings within this single pass. The full budget
    // semantics (atomic per-pass commit, node ceilings) belong to the
    // ReplaceRepeated step.
    int max_rule_firings = 1000;
};

// ── Root application ────────────────────────────────────────────────────────
[[nodiscard]] auto replace(UExpr e, const Rule& rule) -> RewriteResult;
[[nodiscard]] auto replace(UExpr e, const std::vector<Rule>& rules) -> RewriteResult;

// ── Top-down tree application ───────────────────────────────────────────────
[[nodiscard]] auto replace_all(UExpr e, const Rule& rule) -> RewriteResult;
[[nodiscard]] auto replace_all(UExpr e, const std::vector<Rule>& rules,
                              const ReplaceOptions& opts = {}) -> RewriteResult;

} // namespace algebra
