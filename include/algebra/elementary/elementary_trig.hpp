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
//   sin(u)·cos(u)         → sin(2u)/2        [double angle, half coefficient]
//   (a/b)·b^k            → a·b^(k-1)        [cancellation, k an int ≥ 1]
//   F·tan(u)·F'·cos(u)  → F·sin(u)·F'    [definition of tan; commutative;
//    the match also sees through Neg wraps: -(tan(u)·a)·cos(u) → -(sin(u)·a)]
//   2·tan(u)/(1+tan(u)²) → sin(2u)          [tan double angle]
//   a/(1+tan(u)²)        → a·cos(u)²        [Pythagorean: 1+tan² = 1/cos²]
//   1−sin²(u) → cos(u)²;  1−cos²(u) → sin(u)²;
//   cos²(u)−sin²(u) → cos(2u);  sin²(u)−cos²(u) → −cos(2u);
//   2cos²(u)−1 → cos(2u);  1−2sin²(u) → cos(2u)   [Pythagorean differences]
//   sin(x±y)+sin(x∓y) → 2·sin(x)·cos(y);  cos pair → 2·cos(x)·cos(y)
//                                                             [sum-to-product]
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

// sin(u)·cos(u) → sin(2u)/2   [half double angle; exactly two factors]
auto half_double_angle(UExpr& n, std::vector<std::string>* log) -> bool;

// F·tan(u)·F'·cos(u) → F·sin(u)·F'   [definition of tan; arbitrary
// interleaved factors — the pair match is commutativity-aware and sees
// through Neg wraps]
auto tan_cos_cancel(UExpr& n, std::vector<std::string>* log) -> bool;

// 2·tan(u)/(1+tan(u)²) → sin(2u)   [tan double angle; both Add orders]
auto tan_double_angle(UExpr& n, std::vector<std::string>* log) -> bool;

// a/(1+tan(u)²) → a·cos(u)²   [Pythagorean: 1+tan(u)² = 1/cos(u)²]
auto tan_sec_div(UExpr& n, std::vector<std::string>* log) -> bool;

// Two-term Pythagorean differences (either term order):
//   1−sin²(u) → cos(u)²;  1−cos²(u) → sin(u)²;  cos²(u)−sin²(u) → cos(2u);
//   sin²(u)−cos²(u) → −cos(2u);  2cos²(u)−1 → cos(2u);  1−2sin²(u) → cos(2u)
auto pythagorean_diff(UExpr& n, std::vector<std::string>* log) -> bool;

// sin(x+y)±sin(x∓y) → 2·sin(x)·cos(y);  cos(x+y)±cos(x∓y) → 2·cos(x)·cos(y)
auto sum_to_product(UExpr& n, std::vector<std::string>* log) -> bool;

}  // namespace algebra::detail::trig
