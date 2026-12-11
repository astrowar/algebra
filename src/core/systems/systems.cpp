// ── Definitions for <algebra/systems.hpp> (compiled once, not per TU)─────────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/systems/systems.hpp>
#include <algebra/systems/systems_bounds.hpp>   // box_* / range_* (dado + funções livres)
#include <algebra/systems/systems_search.hpp>
#include <algebra/core/sort.hpp>

#include <algorithm>
#include <cstdint>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace algebra {
namespace {

// Erased comparators for the shared sort body (core/sort.hpp): a function
// pointer plus a void* context replaces the capturing lambda, so the sort
// algorithm itself is instantiated once per element type, not per call site.
bool order_less_by_box(const std::string& a, const std::string& b, void* ctx) {
    const auto* boxes = static_cast<const std::map<std::string, Box>*>(ctx);
    auto sa = detail::systems::box_size(boxes->at(a)).value_or(std::numeric_limits<std::int64_t>::max());
    auto sb = detail::systems::box_size(boxes->at(b)).value_or(std::numeric_limits<std::int64_t>::max());
    if (sa != sb) return sa < sb;
    return a < b;
}

bool solution_order_less(const Assignment& a, const Assignment& b, void* ctx) {
    const auto* vars = static_cast<const std::vector<std::string>*>(ctx);
    for (const auto& v : *vars)
        if (a.at(v) != b.at(v)) return a.at(v) < b.at(v);
    return false;
}

} // namespace


auto to_string(SystemStatus s) -> std::string_view {
    switch (s) {
        case SystemStatus::Solved:        return "Solved";
        case SystemStatus::NoSolutions:   return "NoSolutions";
        case SystemStatus::Indeterminate: return "Indeterminate";
    }
    return "??";
}

auto to_string(SystemReason r) -> std::string_view {
    switch (r) {
        case SystemReason::None:                  return "None";
        case SystemReason::UnboundedVariable:     return "UnboundedVariable";
        case SystemReason::UnsupportedExpression:  return "UnsupportedExpression";
        case SystemReason::ResourceLimit:          return "ResourceLimit";
    }
    return "??";
}

auto solve_systems(UCond cond,
                   std::vector<std::string> vars,
                   NumberDomain domain,
                   SearchLimits limits) -> SystemResult {
    (void)domain;   // Phase 7: Integers is the only implemented domain
    if (vars.empty()) {
        SystemResult r;
        r.status = SystemStatus::Indeterminate;
        r.reason = SystemReason::UnsupportedExpression;
        r.blocked_detail = "solve_systems: empty variable list";
        return r;
    }
    auto original = cond->clone();   // independent verification target
    auto plan = detail::systems::build_plan(std::move(cond), vars);

    SystemResult r;
    if (!plan.ok()) {
        r.status = SystemStatus::Indeterminate;
        r.reason = plan.blocked;
        r.blocked_detail = plan.blocked_detail;
        return r;
    }

    // Box derivation to a fixpoint; a derived contradiction means no solution.
    auto [boxes, infeasible] = detail::systems::derive_boxes(plan, vars);
    r.boxes = boxes;
    if (infeasible) {
        r.status = SystemStatus::NoSolutions;
        return r;
    }
    // Completeness needs a finite box for EVERY listed variable.
    for (auto& v : vars)
        if (!detail::systems::box_finite(boxes.at(v))) {
            r.status = SystemStatus::Indeterminate;
            r.reason = SystemReason::UnboundedVariable;
            return r;
        }

    // Most-constrained-first variable order (smaller box, then name).
    // Erased-comparator shared sort body (core/sort.hpp): the context carries
    // the boxes instead of a capturing lambda, so no per-call-site
    // instantiation of the sort algorithm.
    std::vector<std::string> order = vars;
    detail::sort_fn(&order_less_by_box, &boxes,
                    order.data(), order.data() + order.size());

    detail::systems::Search s{plan, limits, order, original, r.boxes, r.solutions, {}, 0, false};
    // Pruning atoms: every atom of every PURE conjunct.
    for (auto& cj : plan.conjuncts)
        if (cj.pure())
            for (auto& a : cj.disjuncts[0]) s.prune.push_back(&a);
    Assignment empty;
    s.dfs(0, empty);

    r.search_states = s.states;
    r.budget_stop = s.budget_stop;
    // Deterministic, unique solution list, ordered by the query's variable order.
    detail::sort_fn(&solution_order_less, &vars,
                    r.solutions.data(), r.solutions.data() + r.solutions.size());
    r.solutions.erase(std::unique(r.solutions.begin(), r.solutions.end()),
                      r.solutions.end());
    if (s.budget_stop) {
        r.status = SystemStatus::Indeterminate;
        r.reason = SystemReason::ResourceLimit;
        return r;
    }
    r.status = r.solutions.empty() ? SystemStatus::NoSolutions : SystemStatus::Solved;
    return r;
}
}  // namespace algebra
