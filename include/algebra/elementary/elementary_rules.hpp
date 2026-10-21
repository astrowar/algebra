#pragma once
// ── Equality engine — context-aware normalization (§4d, Phase 5, internal) ──
// context_rules_pass (sign-justified abs/log/sqrt/tan rules) and
// elementary_normalize (bounded fixed point: simplify + context rules).
// Split out of elementary.hpp.
#include <algebra/canonicalize/canonicalize.hpp>
#include <algebra/domain/domain_coerce.hpp>
#include <algebra/elementary/elementary_trig.hpp>
#include <algebra/equality/equality_types.hpp>
#include <algebra/elementary/elementary_sign.hpp>
#include <algebra/expr/expr.hpp>
#include <algebra/equality/resource_budget.hpp>
#include <algebra/simplify/simplify.hpp>

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace algebra::detail::elementary {
// ── Context-aware normalization ──────────────────────────────────────────────

// One bottom-up pass of the context rules. Every rule is valid under the
// proved sign facts:
//
//   Pow(sqrt(u), 2) → u              if u ≥ 0 is proved
//   abs(u)          → u              if u ≥ 0 is proved;  → -u if u ≤ 0
//   log(u·v)        → log(u) + log(v)   if u > 0 and v > 0 are proved
//   sqrt(u·v)       → sqrt(u)·sqrt(v)   if u > 0 and v > 0 are proved
//   sqrt(a/b)       → sqrt(a)/sqrt(b)   if a ≥ 0 proved and b > 0 proved
//                    (covers sqrt(1/u) → 1/sqrt(u); sqrt(1) folds in the
//                    follow-up context-free simplify)
//   log(a/b)        → log(a) - log(b)   if a > 0 and b > 0 are proved
//   tan(u)          → sin(u)/cos(u)     definitional (unconditional; the
//                                       cos(u) ≠ 0 guard is carried by the
//                                       original tree's domain)
//   1 + (sin u/cos u)² → 1/cos u², a/(1/c) → a·c,
//   2·sin u·cos u → sin 2u, (a/b)·b^k → a·b^(k-1)
//                                       unconditional trig identities
//                                       (elementary_trig.hpp)
//
// The log/sqrt-of-product and log/sqrt-of-quotient rules apply to the
// binary Mul/Div forms only (deeper forms are handled by repeated passes
// after the outermost split). Each rewrite replaces the sqrt/log argument,
// so no rewritten node re-matches its own rule — passes terminate.
// `rule_log` (optional) collects a named entry for every rule that fires,
// so a proof trace can replay the exact rewrite sequence (Phase 6C).
auto context_rules_pass(UExpr node, const EqualityContext& ctx,
                        std::vector<std::string>* rule_log = nullptr)
    -> UExpr;

// Bounded fixed point: context-free simplify + context rules, repeated until
// the canonical sort key stops changing or the budgets are exhausted.
// `fixed_point` is false when a budget stopped the loop early — the result
// is then an INCOMPLETE reduction, not a normal form (the tier must not
// claim a complete one).
struct NormalizeResult {
    UExpr tree;
    bool fixed_point = false;
};

[[nodiscard]] auto elementary_normalize(
        UExpr e, const EqualityContext& ctx,
        equality::ResourceBudget& budget,
        std::vector<std::string>* rule_log = nullptr) -> NormalizeResult;
}  // namespace algebra::detail::elementary
