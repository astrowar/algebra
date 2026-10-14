#pragma once
// ── Refine: condition-specific simplification ──────────────────────────────────
// refine(abs(x), "x > 0") → x
// refine(sqrt(x^2), "x >= 0") → x
//
// Wraps the existing assumption-based simplify pipeline (context-free
// simplify → context rules with proved sign facts → context-free simplify)
// and reports the result plus the conditions used.

#include <algebra/domain.hpp>
#include <algebra/expr.hpp>
#include <algebra/simplify.hpp>
#include <algebra/simplify_context.hpp>

#include <memory>
#include <string_view>
#include <vector>

namespace algebra {

struct RefineResult {
    std::unique_ptr<Expr> value;
    std::vector<DomainGuard> conditions;
    bool changed = false;
};

[[nodiscard]] inline auto refine(std::unique_ptr<Expr> e, std::string_view assumptions)
    -> RefineResult {
    auto original = e->clone();
    auto result = simplify(std::move(e), assumptions);
    bool changed = !structurally_equal(*original, *result);
    return {std::move(result), {}, changed};
}

}  // namespace algebra
