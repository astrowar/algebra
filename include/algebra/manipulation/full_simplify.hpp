#pragma once
// ── Full simplify: composite pipeline (simplify → trig_expand → trig_reduce → simplify)
// full_simplify(2*tan(x)/(1+tan(x)^2)) → sin(2x), guard: cos(x) ≠ 0
//
// Applies the full simplification pipeline: context-free algebraic simplify,
// trigonometric expansion, trigonometric reduction, then a final simplify.
// The domain obligations are extracted from the original (pre-rewrite) tree
// via analyze_domain.

#include <algebra/domain/domain.hpp>
#include <algebra/expr/expr.hpp>
#include <algebra/simplify/simplify.hpp>
#include <algebra/trig/trig.hpp>

#include <memory>
#include <vector>

namespace algebra {

struct FullSimplifyResult {
    UExpr value;
    std::vector<DomainGuard> domain_obligations;
    bool changed = false;
};

[[nodiscard]] auto full_simplify(UExpr e)
    -> FullSimplifyResult;

}  // namespace algebra
