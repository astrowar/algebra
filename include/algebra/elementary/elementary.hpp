#pragma once
// ── Equality engine — elementary tier (Phase 5, internal) ────────────────────
// §4d  Sign provers, context-aware normalization, try_elementary_tier.
//
// Reached when rational extraction fails on a function application and the
// Rewrite tier is enabled (wired in equality_rational_tier.hpp). Everything
// runs on the exact rational trees coerced from the original N; the reported
// data (status, method, domain conditions, rational witness) is N-independent,
// so no conversion back to Expr is needed.
//
//   value identity  elementary_normalize (simplify + context rules to a
//                   bounded fixed point) makes both sides structurally equal
//                   or their difference normalize to 0; context rules cover
//                   sign-justified abs/log/sqrt plus the unconditional trig
//                   identity family (elementary_trig.hpp);
//   value mismatch  a verified grid witness only (find_grid_value_witness:
//                   both sides defined, universe holds, exact values differ);
//   domain          same obligations as the rational tier (guard discharge,
//                   SameDomain equivalence, CommonDomain nonemptiness).
//
// Soundness: every context rule is valid under a proved sign fact; failure to
// prove is Unknown, never a false proof. log(u·v) → log u + log v and
// sqrt(u·v) → sqrt u · sqrt v are NOT in the context-free simplify — without
// proved positivity they are not domain-preserving (SF-12/13).
//
// Split per concern (each header ≤ 200 lines):
//   elementary_sign.hpp   sign provers (bitmask {-, 0, +})
//   elementary_rules.hpp  context_rules_pass + elementary_normalize
//   elementary_tier.hpp   try_elementary_tier
#include <algebra/elementary/elementary_sign.hpp>
#include <algebra/elementary/elementary_rules.hpp>
#include <algebra/elementary/elementary_tier.hpp>
