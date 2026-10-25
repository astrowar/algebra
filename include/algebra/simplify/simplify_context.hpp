#pragma once
// ── simplify with assumptions (WL parity: Simplify[expr, assumptions]) ──────
// Context-free simplify() has no knowledge of variable domains. This
// overload parses the assumption string with the Phase 7 condition grammar
// ("x > 0 && y > 0"), extracts a sign-constraint set into an
// EqualityContext, runs the context rules (elementary_rules.hpp — every
// rule fires only under a proved sign fact) once, and finishes with the
// context-free simplify.
//
// Soundness: failure to prove a sign fact leaves the sub-tree untouched,
// exactly as in the equality engine — the result is always valid on the
// assumption's domain, and no context-free rule ever sees the assumptions.
// Contradictory assumptions throw (PL-04, via EqualityContext::validate).
//
// Extraction (sound, deliberately incomplete):
//   - NNF first; And-branches are processed conjunctively;
//   - atoms comparing a (possibly negated) variable against an exact
//     constant map to the sign region they force:
//     x > 0 → Positive, x >= 0 → NonNegative, x == 0 → Zero,
//     x != 0 → NonZero, x < 0 → Negative, x <= 0 → NonPositive,
//     x > c (c > 0) → Positive, x < c (c < 0) → NonZero, etc.;
//   - Or / Not / richer predicates prove nothing (no unsound extraction);
//   - a constraint that forces no region (e.g. x < 5) is skipped.
#include <algebra/condition/condition.hpp>
#include <algebra/equality/equality_types.hpp>
#include <algebra/elementary/elementary_rules.hpp>
#include <algebra/parser/parser.hpp>
#include <algebra/simplify/simplify.hpp>

#include <functional>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>

namespace algebra::detail::simplify::assumptions {

// Sign region a `cmp(variable, constant)` atom forces on the variable, in
// the EqualityContext encoding: bit0 = can be negative, bit1 = can be
// zero, bit2 = can be positive. 0 = contradiction, 7 = no restriction.
[[nodiscard]] auto atom_region(Condition::Op cmp, bool var_first,
                               const NumValue& c) -> unsigned;

[[nodiscard]] auto region_constraint(unsigned r) -> Constraint;

// NNF condition → EqualityContext sign constraints (see header comment).
[[nodiscard]] auto extract_context(const Condition& cond) -> EqualityContext;

}  // namespace algebra::detail::simplify::assumptions

namespace algebra {

// Simplify under assumptions — WL parity: Simplify[expr, x > 0].
// Pipeline: context-free simplify → context rules (proved sign facts only)
// → context-free simplify. One context pass: the rules replace the
// sqrt/log argument, so no rewritten node re-matches (termination is
// trivial and the result is independent of pass order). A malformed
// assumption context returns nullptr and sets *err (never throws).
[[nodiscard]] auto simplify(UExpr e,
                            std::string_view assumptions,
                            std::string* err = nullptr)
    -> UExpr;

}  // namespace algebra
