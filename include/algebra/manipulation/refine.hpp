#pragma once
// ── Refine: condition-specific simplification ──────────────────────────────────
// refine(abs(x), "x > 0") → x
// refine(sqrt(x^2), "x >= 0") → x
//
// Wraps the existing assumption-based simplify pipeline (context-free
// simplify → context rules with proved sign facts → context-free simplify)
// and reports the result plus the conditions used.

#include <algebra/domain/domain.hpp>
#include <algebra/expr/expr.hpp>
#include <algebra/simplify/simplify.hpp>
#include <algebra/simplify/simplify_context.hpp>

#include <memory>
#include <string_view>
#include <vector>

namespace algebra {

struct RefineResult {
    UExpr value;
    std::vector<DomainGuard> conditions;
    bool changed = false;
};

[[nodiscard]] auto refine(UExpr e, std::string_view assumptions)
    -> RefineResult;

}  // namespace algebra
