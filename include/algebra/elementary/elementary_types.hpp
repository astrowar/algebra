#pragma once
// ── Elementary simplification types (Plano_Simplificacao_Elementar.md §4) ────
#include <algebra/domain/domain.hpp>
#include <algebra/equality/equality_types.hpp>
#include <algebra/expr/expr.hpp>

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace algebra {

enum class SimplifyDomainMode {
    PreserveDomain,   // Only transformations that preserve domain under context
    OnOriginalDomain  // Simplifies and returns restrictions preserving original domain
};

enum class SimplifyStop {
    FixedPoint,           // Reached stable form under enabled rules
    CycleDetected,        // Transformation cycle detected
    ResourceLimit,        // Step, node, or depth limit reached
    UnsupportedSemantics  // Real/floating leaves or unhandled construct
};

struct SimplifyOptions {
    SimplifyDomainMode domain_mode = SimplifyDomainMode::OnOriginalDomain;
    int max_steps = 100;
    int max_nodes = 500;
    int max_depth = 50;
    bool record_trace = false;
};

struct SimplificationResult {
    UExpr expression;
    std::vector<DomainGuard> restrictions;
    SimplifyStop stop = SimplifyStop::FixedPoint;
    ResourceUsage usage;
    std::vector<std::string> rule_log;
};

// (no `RewriteContext` here: the rewrite engine owns that name — an alias to
//  EqualityContext here made any TU including both headers ill-formed, ISSUES R15)

}  // namespace algebra
