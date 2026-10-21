#pragma once
// ── Domain witnesses ───────────────────────────────────────────────────────────
// Sound, deliberately incomplete witness search for domain-mismatch (NotEqual)
// proofs: try explicit rational valuations (base grid + linear roots of the
// violated guard). A returned valuation is verified exactly, so it is a proof;
// absence is only Unknown.

#include <algebra/domain/domain.hpp>
#include <algebra/equality/resource_budget.hpp>

#include <algorithm>
#include <cstddef>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace algebra::detail::domain {

[[nodiscard]] auto find_domain_witness(
        const DomainInfo& off,          // side claimed undefined at the witness
        const DomainInfo& on,           // side that must be defined there
        const std::function<bool(const Valuation&)>& universe,
        equality::ResourceBudget& budget,
        std::size_t max_symbols = 3)
    -> std::optional<Valuation>;

}  // namespace algebra::detail::domain
