#pragma once
// ── Domain — analysis entry point ─────────────────────────────────────────────
// analyze_domain: walks a tree and collects its original-domain guards
// (see the header comment in <algebra/domain.hpp>). Split out of domain.hpp;
// requires the core types from <algebra/domain.hpp>.
#include <algebra/domain/domain_detail.hpp>
#include <algebra/expr/expr.hpp>
#include <algebra/numeric/numeric.hpp>

#include <map>
#include <memory>
#include <string>
#include <vector>

namespace algebra::detail::domain {
// ── Domain analysis ───────────────────────────────────────────────────────────

[[nodiscard]] auto analyze_domain(const Expr& e,
                                  const FunctionRegistry& registry) -> DomainInfo;

}  // namespace algebra::detail::domain
