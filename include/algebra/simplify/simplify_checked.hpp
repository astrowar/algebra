#pragma once
// ── Simplify (checked) ─────────────────────────────────────────────────────────
// simplify_checked(expr) — domain-aware simplification variant.
// Returns the simplified value plus any domain guards that were preserved
// (i.e., conditions under which the rewrite is valid).
//
// Initial implementation: calls plain `simplify` (which is now conservative
// — it never erases a guard) and returns empty conditions. The aggressive
// variant (rewrite + record) will arrive with the Phase F rewrite engine.

#include <algebra/domain/domain.hpp>
#include <algebra/expr/expr.hpp>
#include <algebra/simplify/simplify.hpp>

#include <memory>
#include <vector>

namespace algebra {

struct SimplifyResult {
    UExpr value;
    std::vector<DomainGuard> conditions;
    bool changed = false;
};

[[nodiscard]] auto simplify_checked(UExpr e)
    -> SimplifyResult;

} // namespace algebra
