#pragma once
// ── Equality engine — query pipeline (§5 entry point) ────────────────────────
// check_equality: the layered proof pipeline (context validation → structural
// → domain witness → canonical → polynomial → rational → elementary) and the
// equals() convenience wrapper. Split out of equality.hpp.
#include <algebra/canonicalize/canonicalize.hpp>
#include <algebra/domain/domain.hpp>
#include <algebra/domain/domain_witness.hpp>
#include <algebra/equality/equality_types.hpp>
#include <algebra/equality/equality_detail.hpp>
#include <algebra/elementary/elementary.hpp>
#include <algebra/matching/matching.hpp>
#include <algebra/proof/proof_recorder.hpp>
#include <algebra/equality/resource_budget.hpp>

#include <algorithm>

namespace algebra {
// ── 5. Entry point ────────────────────────────────────────────────────────────

[[nodiscard]] auto check_equality(const Expr& a, const Expr& b,
                                  const EqualityContext& context,
                                  EqualityOptions options = {})
    -> EqualityResult;

// Convenience wrapper: conservative default context (Exact, Reals, no
// assumptions, builtin function registry, full-tier effort).
[[nodiscard]] auto equals(const Expr& a, const Expr& b,
                          EqualityOptions options = {})
    -> EqualityResult;

}  // namespace algebra
