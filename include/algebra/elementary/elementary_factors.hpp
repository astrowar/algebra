#pragma once
// ── Temporary factor view and factor-level simplifications (Plano §6, §7.1) ──
#include <algebra/canonicalize/canonicalize.hpp>
#include <algebra/domain/domain.hpp>
#include <algebra/elementary/elementary_types.hpp>
#include <algebra/expr/expr.hpp>

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace algebra::detail::elementary {

// Flattens a nested Mul tree into a list of owned factor trees.
auto flatten_mul(UExpr e, std::vector<UExpr>& out) -> void;

// Rebuilds a list of factors into a left-associated Mul tree. Empty list → 1.
auto rebuild_mul(std::vector<UExpr> factors) -> UExpr;

// Checks whether an argument is provably non-zero in the given context.
auto is_provably_nonzero(const Expr& e, const EqualityContext& ctx) -> bool;

// Checks whether an argument is provably positive in the given context.
auto is_provably_positive(const Expr& e, const EqualityContext& ctx) -> bool;

// Checks whether an argument is provably non-negative in the given context.
auto is_provably_nonnegative(const Expr& e, const EqualityContext& ctx) -> bool;

// Tries to simplify a list of factors using direct factor shortcuts:
//   tan(u)^n * cos(u)^m → sin(u)^min(n,m) * ...
//   (a / b) * b^k → a * b^(k-1)
// Returns true if any factor was changed/consumed.
auto simplify_factors(std::vector<UExpr>& factors,
                      std::vector<DomainGuard>& out_restrictions,
                      const EqualityContext& ctx,
                      SimplifyDomainMode mode,
                      std::vector<std::string>* rule_log = nullptr) -> bool;

}  // namespace algebra::detail::elementary
