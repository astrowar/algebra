// ── Definitions for <algebra/equality/resource_budget.hpp> ───────────────────────
// stop_note() moved out of the header: one TU instead of a copy in every tier
// that includes resource_budget.hpp (the inline form dragged string/to_string
// template machinery into each — TODO_PRIORITARIO.md P4 dedupe).
#include <algebra/equality/resource_budget.hpp>

#include <string>

namespace algebra::detail::equality {

auto ResourceBudget::stop_note() const -> std::string {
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

}  // namespace algebra::detail::equality