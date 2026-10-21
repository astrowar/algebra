#pragma once
// ── AC matching (200-case plan P2: A1–A2) + integration-table matcher ───────
// Full-expression commutative+associative matching for Add and Mul at ANY
// nesting depth — not just the root:
//   x+y ~ y+x          (commutativity)
//   (x+y)+z ~ x+(y+z)  (associativity)
//   x+x ~ a+a          (a binds x only when the target has x twice)
//   (3+2*x)^5 ~ (a*x+b)^n  (AC inside a Pow base; n is a capture)
// Sub, Div, Pow, Neg and Apply stay strictly positional (numerator≄
// denominator, base≄exponent, arg order kept), and different roots NEVER
// match: no implicit 0/1 operands, no distribution, no exponent arithmetic
//   x*x*y ~ a*a+b → NO,   x+x*y ~ a*b → NO,   x-y ~ y-x → NO.
//
// One bag level = one Add/Mul subtree: its operands form a multiset and
// each pattern operand consumes a disjoint NONEMPTY group (no invented
// empty captures; the whole bag must be covered). A compound literal
// operand (w+z) may consume a group of target elements; a metavariable
// nested inside an operand (the u in sin(u)/cos(u)) binds through the
// shared table and re-occurrences must be AC-equivalent (x+1 ≡ 1+x).
//
// AC is a separate entry point on purpose (200-case plan: never exposed
// through the structural match()).
//
// Options:
//   normalize = Expand — expand the TARGET before matching (limited: product
//   distribution; no sum-power expansion). This is what lets pattern a*b be
//   found inside x*(1+y): the expanded form x + x*y carries x*y as an
//   explicit subtree. If the expanded tree exceeds max_nodes the match
//   aborts — it never reports a truncated hit.
//
// find_matches_ac searches ALL subtrees of the (optionally expanded) target
// and returns every hit with its own bindings — the "highlight the matched
// sub-expression" half of the integration-table matcher.
//
// Witness contract: EVERY positive match re-instantiates the pattern to an
// AC-equivalent copy of the matched tree — recursive equivalence
// (order-insensitive Add/Mul at any depth, strictly positional otherwise).
// No hit is exempt because its root operator differs. `ac_equivalent` +
// `instantiate_bindings` are the public witnesses for that check.
#include <algebra/expr/expr.hpp>
#include <algebra/matching/matching.hpp>

#include <set>
#include <string>
#include <vector>

namespace algebra {

enum class MatchNormalize {
    None,   // match the target as parsed
    Expand, // limited expansion of the target before matching
};

struct AcMatchOptions {
    MatchNormalize normalize = MatchNormalize::None;
    // Node cap for the expanded target; exceeding it aborts the match.
    size_t max_nodes = 4096;
};

// One successful (sub)tree match: the matched target subtree and the
// metavariable bindings that make it so.
struct AcMatchHit {
    UExpr    subtree;
    Bindings bindings;
};

// AC match at the root. Non-AC roots delegate to the structural matcher.
[[nodiscard]] auto match_ac(
    const Expr& expr,
    const Expr& pattern,
    const std::set<std::string>& pattern_vars,
    const AcMatchOptions& opts = {}) -> MatchResult;

// Search every subtree of the target; one hit per matched position, in
// pre-order (root first). Empty result: no position matched (or the
// expansion budget was exceeded).
[[nodiscard]] auto find_matches_ac(
    const Expr& expr,
    const Expr& pattern,
    const std::set<std::string>& pattern_vars,
    const AcMatchOptions& opts = {}) -> std::vector<AcMatchHit>;

// AC equivalence: same AC root → flattened operand multisets equal
// (order-insensitive); anything else → strict structural equality.
[[nodiscard]] auto ac_equivalent(const Expr& a, const Expr& b) -> bool;

// Re-instantiate a pattern: Variable nodes whose name has a binding are
// replaced by the bound tree (cloned); everything else is cloned as-is.
[[nodiscard]] auto instantiate_bindings(
    const Expr& pattern,
    const Bindings& binds) -> UExpr;

}  // namespace algebra
