#pragma once
// ── Full simplify: composite pipeline (simplify → trig_expand → trig_reduce → simplify)
// full_simplify(2*tan(x)/(1+tan(x)^2)) → sin(2x), guard: cos(x) ≠ 0
//
// Applies the full simplification pipeline: context-free algebraic simplify,
// trigonometric expansion, trigonometric reduction, then a final simplify.
// The domain obligations are extracted from the original (pre-rewrite) tree
// via analyze_domain.

#include <algebra/domain.hpp>
#include <algebra/expr.hpp>
#include <algebra/simplify.hpp>
#include <algebra/trig.hpp>

#include <memory>
#include <vector>

namespace algebra {

struct FullSimplifyResult {
    std::unique_ptr<Expr> value;
    std::vector<DomainGuard> domain_obligations;
    bool changed = false;
};

[[nodiscard]] inline auto full_simplify(std::unique_ptr<Expr> e)
    -> FullSimplifyResult {
    // Capture domain obligations from the original before any rewriting.
    auto original = e->clone();
    auto domain = detail::domain::analyze_domain(*original, default_function_registry());

    // Pipeline: simplify → trig_expand → trig_reduce → simplify
    auto result = simplify(std::move(e));
    result = trig_expand(std::move(result));
    result = trig_reduce(std::move(result));
    result = simplify(std::move(result));

    bool changed = !structurally_equal(*original, *result);
    std::vector<DomainGuard> obligations;
    for (auto& g : domain.guards)
        obligations.push_back(g);
    return {std::move(result), std::move(obligations), changed};
}

}  // namespace algebra
