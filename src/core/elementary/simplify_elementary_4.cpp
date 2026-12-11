// ── Elementary simplification engine (Plano_Simplificacao_Elementar.md) ──────
#include <algebra/elementary/simplify_elementary.hpp>
#include <algebra/canonicalize/canonicalize.hpp>
#include "core/canonicalize/canonicalize_detail.hpp"
#include "core/domain/domain_analyze.hpp"
#include <algebra/domain/domain_coerce.hpp>
#include "core/elementary/elementary_factors.hpp"
#include <algebra/elementary/elementary_sign.hpp>
#include <algebra/matching/matching.hpp>
#include "core/elementary/simplify_elementary_detail.hpp"

#include <algorithm>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <unordered_set>
#include <vector>


namespace algebra {
using namespace detail::elementary::simplify;
auto simplify_elementary(const Expr& input,
                         const EqualityContext& context,
                         const SimplifyOptions& options) -> SimplificationResult {
    return simplify_elementary(input.clone(), context, options);
}

auto simplify_elementary(UExpr input,
                         const EqualityContext& context,
                         const SimplifyOptions& options) -> SimplificationResult {
    if (!input) {
        return SimplificationResult{nullptr, {}, SimplifyStop::FixedPoint, {}, {}};
    }

    // 1. Check Real leaves (CT-03 / SN-07 / SN-09)
    if (has_real_leaf(*input)) {
        return SimplificationResult{
            std::move(input), {}, SimplifyStop::UnsupportedSemantics, {}, {}
        };
    }

    // 2. Check context consistency (PL-04 / SD-16)
    if (!context.validate().empty()) {
        return SimplificationResult{
            std::move(input), {}, SimplifyStop::UnsupportedSemantics, {}, {}
        };
    }

    // 3. Step budget check (SB-01)
    if (options.max_steps <= 0) {
        ResourceUsage usage;
        usage.budget_stop = true;
        return SimplificationResult{
            std::move(input), {}, SimplifyStop::ResourceLimit, usage, {}
        };
    }

    // 4. Preflight depth check (SB-05)
    if (tree_depth(*input) > options.max_depth) {
        ResourceUsage usage;
        usage.budget_stop = true;
        return SimplificationResult{
            std::move(input), {}, SimplifyStop::ResourceLimit, usage, {}
        };
    }

    auto current = std::move(input);
    std::vector<DomainGuard> all_restrictions;
    std::vector<std::string> rule_log;
    ResourceUsage usage;

    std::unordered_set<std::string> visited_keys;

    auto best_tree = current->clone();
    Cost best_cost = compute_cost(*best_tree);

    SimplifyStop stop_reason = SimplifyStop::FixedPoint;

    for (int step = 0; step < options.max_steps; ++step) {
        usage.rewrite_steps = step + 1;
        int nodes = count_nodes(*current);
        usage.ast_nodes_peak = std::max<std::int64_t>(usage.ast_nodes_peak, nodes);

        // Check node budget (SB-04)
        if (nodes > options.max_nodes) {
            usage.budget_stop = true;
            stop_reason = SimplifyStop::ResourceLimit;
            break;
        }

        // Check depth
        if (tree_depth(*current) > options.max_depth) {
            usage.budget_stop = true;
            stop_reason = SimplifyStop::ResourceLimit;
            break;
        }

        std::string key = detail::canonicalize::sort_key(*current);
        if (visited_keys.count(key)) {
            stop_reason = SimplifyStop::CycleDetected;
            break;
        }
        visited_keys.insert(key);

        // Run audited local reduction first
        current = audited_local_reduce(std::move(current), all_restrictions, context, options);

        // Then run transform pass (factor simplifications, trig, etc.)
        bool changed = transform_pass(current, all_restrictions, context, options,
                                      options.record_trace ? &rule_log : nullptr);

        // Audited reduce again
        current = audited_local_reduce(std::move(current), all_restrictions, context, options);

        Cost c = compute_cost(*current);
        if (c < best_cost) {
            best_tree = current->clone();
            best_cost = c;
        }

        std::string new_key = detail::canonicalize::sort_key(*current);
        if (new_key == key && !changed) {
            stop_reason = SimplifyStop::FixedPoint;
            break;
        }
    }

    // If limit was reached at last step
    if (usage.rewrite_steps >= options.max_steps && stop_reason == SimplifyStop::FixedPoint) {
        usage.budget_stop = true;
        stop_reason = SimplifyStop::ResourceLimit;
    }

    // Use best confirmed candidate (SB-02)
    if (stop_reason == SimplifyStop::ResourceLimit) {
        current = std::move(best_tree);
    }

    // Deduplicate restrictions by IDENTITY (same_guard), not by rendered key:
    // the set of strings was a stand-in for "same kind + same canonical arg".
    std::vector<DomainGuard> dedup;
    for (auto& g : all_restrictions) {
        bool seen = false;
        for (const auto& d : dedup)
            if (same_guard(d, g)) { seen = true; break; }
        if (!seen) dedup.push_back(std::move(g));
    }

    return SimplificationResult{
        std::move(current),
        std::move(dedup),
        stop_reason,
        usage,
        std::move(rule_log)
    };
}

} // namespace algebra
