// ── Definitions for <algebra/full_simplify.hpp> (compiled once, not per TU)───────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/manipulation/full_simplify.hpp>
#include "core/domain/domain_analyze.hpp"

// The header declares the result type and the entry point; the pipeline it documents
// lives here, so this file names the pieces it actually calls instead of inheriting
// them through the header.
#include <algebra/simplify/simplify.hpp>
#include <algebra/trig/trig_expand.hpp>
#include <algebra/trig/trig_reduce.hpp>

#include <memory>
#include <vector>

namespace algebra {

auto full_simplify(UExpr e)
    -> FullSimplifyResult {
    // Refusal, not a crash: the pass below recurses one frame per level, so a
    // tree deeper than kMaxTransformDepth is left alone (see Expr::too_deep).
    if (expr_too_deep(e)) return {std::move(e), {}, false};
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
