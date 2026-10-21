#pragma once
// ── Rational functions — value witnesses (Phase 4) ────────────────────────────
// common_domain_nonempty, find_grid_value_witness, find_rational_value_witness:
// bounded exact witness searches for the rational tier. Split out of
// rational.hpp.
#include <algebra/domain/domain.hpp>
#include <algebra/polynomial/polynomial.hpp>
#include <algebra/rational/rational_form.hpp>
#include <algebra/equality/resource_budget.hpp>

#include <cstddef>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace algebra::detail::rational {
// Give every symbol in `syms` a value in `v` when missing, respecting the
// context sign region (0 if allowed, else 1, else −1).
[[nodiscard]] auto complete_valuation(
        Valuation v, const std::set<std::string>& syms,
        const std::map<std::string, unsigned>& symbol_regions) -> Valuation;

// Bounded proof that the common domain is nonempty: a valuation satisfying
// the universe and every original-domain guard of both sides (§3.2).
// Incomplete: no point found means Unknown, never "empty".
[[nodiscard]] auto common_domain_nonempty(
        const domain::DomainInfo& da, const domain::DomainInfo& db,
        const std::function<bool(const Valuation&)>& universe,
        const std::map<std::string, unsigned>& symbol_regions,
        equality::ResourceBudget& budget,
        std::size_t max_symbols = 3)
    -> bool;

// Bounded grid search (values 0, ±1, ±2, filtered by the context sign
// regions) for a valuation where both original expressions are defined, the
// universe holds, and the exact values differ. Shared by the rational tier
// (stage-2 retry) and the elementary tier. nullopt: no witness found —
// incompleteness, never a false disproof.
[[nodiscard]] auto find_grid_value_witness(
        const Expr& ea, const Expr& eb,
        const domain::DomainInfo& da, const domain::DomainInfo& db,
        const std::function<bool(const Valuation&)>& universe,
        const std::map<std::string, unsigned>& symbol_regions,
        const std::set<std::string>& grid_symbols,
        equality::ResourceBudget& budget)
    -> std::optional<Valuation>;

// A verified value counterexample: a valuation where both original
// expressions are defined, the universe holds, and the exact values differ
// (nullopt: no witness found — incompleteness, never a false disproof).
// `delta` is the nonzero cross product P1·Q2 − P2·Q1 of the two forms.
// Stage 1: a certified Δ ≠ 0 point; stage 2: bounded grid retry when the
// stage-1 point violates a denominator exclusion or the universe.
[[nodiscard]] auto find_rational_value_witness(
        const Expr& ea, const Expr& eb,
        const domain::DomainInfo& da, const domain::DomainInfo& db,
        const std::function<bool(const Valuation&)>& universe,
        const std::map<std::string, unsigned>& symbol_regions,
        const polynomial::CoefficientMap& delta,
        const std::set<std::string>& grid_symbols,
        equality::ResourceBudget& budget)
    -> std::optional<Valuation>;
}  // namespace algebra::detail::rational
