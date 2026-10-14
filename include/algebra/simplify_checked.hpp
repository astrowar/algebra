#pragma once
// ── Simplify (checked) ─────────────────────────────────────────────────────────
// simplify_checked(expr) — domain-aware simplification variant.
// Returns the simplified value plus any domain guards that were preserved
// (i.e., conditions under which the rewrite is valid).
//
// Initial implementation: calls plain `simplify` (which is now conservative
// — it never erases a guard) and returns empty conditions. The aggressive
// variant (rewrite + record) will arrive with the Phase F rewrite engine.

#include <algebra/domain.hpp>
#include <algebra/expr.hpp>
#include <algebra/simplify.hpp>

#include <memory>
#include <vector>

namespace algebra {

struct SimplifyResult {
    std::unique_ptr<Expr> value;
    std::vector<DomainGuard> conditions;
    bool changed = false;
};

[[nodiscard]] inline auto simplify_checked(std::unique_ptr<Expr> e)
    -> SimplifyResult {
    auto original = e->clone();
    auto result = simplify(std::move(e));
    bool changed = !structurally_equal(*original, *result);
    delete original;
    return {std::move(result), {}, changed};
}

} // namespace algebra
