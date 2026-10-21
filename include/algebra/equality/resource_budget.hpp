#pragma once
// ── Equality engine — shared per-request resource budget (Phase 6A) ──────────
// One ResourceBudget per check_equality call. It carries the limits (copied
// from EqualityOptions::limits) plus the shared consumption counters
// (§10.3 aggregate accounting): every witness search — domain, common-
// domain, rational, and elementary — draws from the SAME candidate budget,
// so a user limit bounds the whole request, not each search.
//
// 6A scope: admission + observation. No proof algorithm changes; counters
// are O(1) ints, no trace storage. A refused admission ends a search as
// "no witness" (incompleteness), never as a mathematical claim.

#include <algebra/equality/equality_types.hpp>

#include <cstdint>
#include <string>

namespace algebra::detail::equality {

// Which bound stopped the most recent budget-controlled operation. The stop
// note names the limit and its consumption in an exhausted Unknown's
// diagnostic (6A: "a deliberately exhausted tier returns Unknown with a
// useful reason").
enum class BudgetStop {
    None,
    WitnessCandidates,  // shared valuation budget (max_search_states)
    RewriteSteps,       // elementary normalization cap (max_rewrite_steps)
    AstNodes            // elementary normalization size cap (max_ast_nodes)
};

// Which search a candidate valuation was charged to (per-tier counters in
// ResourceUsage).
enum class SearchArea { DomainWitness, CommonDomain, ValueWitness };

struct ResourceBudget {
    // Limits, copied from EqualityOptions::limits at request start.
    int max_search_states = 1000;
    int max_rewrite_steps = 1000;
    int max_ast_nodes = 10000;

    ResourceBudget() = default;
    explicit ResourceBudget(const ResourceLimits& l)
        : max_search_states(l.max_search_states),
          max_rewrite_steps(l.max_rewrite_steps),
          max_ast_nodes(l.max_ast_nodes) {}

    // ── witness candidate admission (shared across all searches) ──────────
    // True if a further candidate valuation may be tested; charges one.
    [[nodiscard]] auto admit_candidate(SearchArea area) -> bool {
        if (candidates >= max_search_states) {
            stop(BudgetStop::WitnessCandidates);
            return false;
        }
        ++candidates;
        switch (area) {
            case SearchArea::DomainWitness: ++domain_witness_candidates; break;
            case SearchArea::CommonDomain:  ++common_domain_candidates; break;
            case SearchArea::ValueWitness:  ++value_witness_candidates; break;
        }
        return true;
    }

    // ── elementary normalization accounting ────────────────────────────────
    [[nodiscard]] auto admit_rewrite_step() -> bool {
        if (rewrite_steps >= max_rewrite_steps) {
            stop(BudgetStop::RewriteSteps);
            return false;
        }
        ++rewrite_steps;
        return true;
    }
    // Records the peak AST size; false (and a stop) when the cap is passed.
    [[nodiscard]] auto admit_ast_nodes(int n) -> bool {
        if (n > ast_nodes_peak) ast_nodes_peak = n;
        if (n > max_ast_nodes) {
            stop(BudgetStop::AstNodes);
            return false;
        }
        return true;
    }

    // Records an exhaustion the admits cannot see (e.g. a normalization that
    // spent all its steps without reaching a stable key).
    auto note_stop(BudgetStop k) -> void {
        if (stop_kind == BudgetStop::None) stop_kind = k;
    }

    [[nodiscard]] auto candidates_count() const -> std::int64_t { return candidates; }
    [[nodiscard]] auto stopped() const -> bool { return stop_kind != BudgetStop::None; }
    [[nodiscard]] auto stop_note() const -> std::string {
        switch (stop_kind) {
            case BudgetStop::WitnessCandidates:
                return "witness_candidates " + std::to_string(candidates) + "/"
                       + std::to_string(max_search_states);
            case BudgetStop::RewriteSteps:
                return "rewrite_steps " + std::to_string(rewrite_steps) + "/"
                       + std::to_string(max_rewrite_steps);
            case BudgetStop::AstNodes:
                return "ast_nodes " + std::to_string(ast_nodes_peak) + "/"
                       + std::to_string(max_ast_nodes);
            case BudgetStop::None: break;
        }
        return {};
    }

    // Report into EqualityResult (totals + per-search breakdown).
    [[nodiscard]] auto usage() const -> ResourceUsage {
        ResourceUsage u;
        u.witness_candidates = candidates;
        u.rewrite_steps = rewrite_steps;
        u.ast_nodes_peak = ast_nodes_peak;
        u.domain_witness_candidates = domain_witness_candidates;
        u.common_domain_candidates = common_domain_candidates;
        u.value_witness_candidates = value_witness_candidates;
        u.budget_stop = stopped();
        return u;
    }

private:
    auto stop(BudgetStop k) -> void {
        if (stop_kind == BudgetStop::None) stop_kind = k;
    }

    std::int64_t candidates = 0;
    std::int64_t rewrite_steps = 0;
    std::int64_t ast_nodes_peak = 0;
    BudgetStop stop_kind = BudgetStop::None;
    std::int64_t domain_witness_candidates = 0;
    std::int64_t common_domain_candidates = 0;
    std::int64_t value_witness_candidates = 0;
};

}  // namespace algebra::detail::equality
