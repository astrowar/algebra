#pragma once
// ── Equality engine — trig identity rules (§4d, Phase 5, internal) ──────────
// Unconditional trig rewrites used by context_rules_pass
// (elementary_rules.hpp). Unlike the abs/log/sqrt context rules, these need
// no sign proof: each is an identity valid on the original tree's domain —
// the guards (cos(u) ≠ 0, b ≠ 0) are already carried by the original tree
// and are discharged by the tier's domain step, never by the rule:
//
//   1 + (sin(u)/cos(u))²  → 1/cos(u)²       [Pythagorean: sin² + cos² = 1]
//   a/(1/c)               → a·c             [reciprocal division]
//   2·sin(u)·cos(u)       → sin(2u)          [double angle]
//   (a/b)·b^k            → a·b^(k-1)        [cancellation, k an int ≥ 1]
//
// Each rewrite strictly shrinks the tree (removes a Div/Add/Pow node), so the
// bounded fixed point of elementary_normalize terminates. `log` (optional)
// collects one named entry per firing rule so a proof trace can replay the
// exact rewrite sequence (Phase 6C).
#include <algebra/expr/expr.hpp>
#include <algebra/matching/matching.hpp>

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace algebra::detail::trig {

// Flatten nested Mul nodes into a leaf-factor list.
auto collect_factors(const Expr& n, std::vector<const Expr*>& out) -> void;

// Rebuild a (left-nested) Mul from a factor list; empty list → 1.
auto build_mul(std::vector<UExpr> factors) -> UExpr;

// 1 + (sin(u)/cos(u))² → 1/cos(u)²   [Pythagorean; both operand orders]
auto pythagorean_add(UExpr& n,
                     std::vector<std::string>* log) -> bool;

// a/(1/c) → a·c   [reciprocal division]
auto reciprocal_div(UExpr& n,
                    std::vector<std::string>* log) -> bool;

// 2·sin(u)·cos(u) → sin(2u)   [double angle; factor order irrelevant]
auto double_angle(UExpr& n,
                  std::vector<std::string>* log) -> bool;

// (a/b)·b^k → a·b^(k-1)   [cancellation; k an int ≥ 1; one Div factor only]
auto cancel(UExpr& n, std::vector<std::string>* log) -> bool;

}  // namespace algebra::detail::trig
