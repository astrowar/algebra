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

// ── ReplaceRepeated options ────────────────────────────────────────────────
// Bounded FixedPoint looping on top of replace_all. A single shared budget
// (max_total_firings) covers matching/guards/builders/size across *all* passes;
// max_passes is a hard termination bound (a safety net, not the primary
// budget). A pass truncated by the budget is discarded and the last committed
// state is returned, with stop = ResourceLimit (the discarded work is charged
// to the shared budget).
struct RepeatedOptions {
    int max_passes = 100;            // hard cap on replace_all passes
    int max_total_firings = 10000;   // shared firing budget across all passes
};

// ── Root application ────────────────────────────────────────────────────────
[[nodiscard]] auto replace(UExpr e, const Rule& rule) -> RewriteResult;
[[nodiscard]] auto replace(UExpr e, const std::vector<Rule>& rules) -> RewriteResult;

// ── Top-down tree application ───────────────────────────────────────────────
[[nodiscard]] auto replace_all(UExpr e, const Rule& rule) -> RewriteResult;
[[nodiscard]] auto replace_all(UExpr e, const std::vector<Rule>& rules,
                              const ReplaceOptions& opts = {}) -> RewriteResult;

// ── ReplaceRepeated ─────────────────────────────────────────────────────────
// Runs replace_all in successive top-down passes until one of:
//   FixedPoint     — the new state is structurally equal to the previous one
//                    (a pass that changed nothing, or that changed to an equal
//                    tree, registers without consuming further passes);
//   CycleDetected  — the new state equals a state seen earlier in the run
//                    (hashes are only an index; equality is confirmed
//                    structurally);
//   ResourceLimit  — the shared budget or the pass bound is exhausted. The
//                    in-progress pass is discarded and the last committed
//                    state is returned.
// One shared request budget bounds matching, guards and generated size;
// cycles and limits are never reported as a fixed point.
[[nodiscard]] auto replace_repeated(UExpr e, Rule rule,
                                   const RepeatedOptions& opts = {}) -> RewriteResult;
[[nodiscard]] auto replace_repeated(UExpr e, const std::vector<Rule>& rules,
                                   const RepeatedOptions& opts = {}) -> RewriteResult;

} // namespace algebra
