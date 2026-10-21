#pragma once
// ── Domain — internal helpers ─────────────────────────────────────────────────
// Trivially-true guard detection (algebra::guard_trivially_true) plus the
// detail helpers: guard merging/simplification and single-symbol linear-form
// extraction. Split out of domain.hpp; requires the core types from
// <algebra/domain.hpp> (DomainGuard, DomainInfo, try_eval).
#include <algebra/domain/domain_eval.hpp>
#include <algebra/expr/expr.hpp>
#include <algebra/numeric/numeric.hpp>

#include <algorithm>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace algebra {
namespace detail {
namespace domain {
// A guard that holds at every point of the base domain, independent of any
// context facts (Phase 5). Such guards discharge domain obligations without
// context: they are mathematical identities over the reals, restricted to
// what the guard set can express.
[[nodiscard]] auto guard_trivially_true(const DomainGuard& g) -> bool;

auto merge_domain(DomainInfo& a, DomainInfo b) -> void;

// Drop constant-true guards; a constant-false guard means the expression is
// undefined everywhere (e.g. 1/0).
auto simplify_guards(DomainInfo& info) -> void;

// e as a·sym + b (single-symbol linear form); nullopt if not linear.
struct LinearForm { Rational a; Rational b; std::string sym; };

[[nodiscard]] auto linear_form(const Expr& e) -> std::optional<LinearForm>;
}  // namespace domain
}  // namespace detail
} // namespace algebra
