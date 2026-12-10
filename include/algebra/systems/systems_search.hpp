#pragma once
// ── Diophantine systems — search (Phase 7, internal) ──────────────────────────
// DFS over the derived boxes, most-constrained variable first.
//   • candidate reduction: an equation atom whose unbound variables are
//     exactly {v} is reduced to its univariate roots (linear / quadratic /
//     rational-root theorem — the existing per-degree solvers) intersected
//     with the box, so a whole sweep collapses to a handful of candidates;
//   • pruning: every pure-conjunct atom that becomes evaluable rejects a
//     candidate immediately;
//   • leaf: the complete valuation is verified against the ORIGINAL
//     condition (independent substitution + evaluation) before recording —
//     the search's own arithmetic is never trusted as proof.
#include <algebra/solve/solve.hpp>
#include <algebra/systems/systems.hpp>

#include <algorithm>
#include <functional>
#include <iterator>   // std::back_inserter (MSVC does not get it for free)
#include <limits>
#include <map>
#include <optional>
#include <set>
#include <vector>

namespace algebra {
namespace detail {
namespace systems {

// ── Fixpoint over the whole plan ──────────────────────────────────────────────
// Derive boxes from the atoms of PURE conjuncts only (atoms of a disjunct
// hold in only one branch — using them globally would be unsound).
// Before the per-atom fixpoint, static cross-atom rules from
// <algebra/systems_linear.hpp>:
//   (a) linear point boxes from the pure-linear subsystem (Gauss-Jordan);
//   (b) a non-pure conjunct pinning one variable via linear disjuncts.
// Returns the fixpoint boxes and whether a contradiction was derived.
[[nodiscard]] auto derive_boxes(const Plan& plan, const std::vector<std::string>& vars)
    -> std::pair<std::map<std::string, Box>, bool>;

// Reduce an equation atom to its candidate values for v (see above).
// nullopt = no reduction possible (enumerate the whole box); an empty
// vector = no candidate works (prune the branch).
[[nodiscard]] auto reduce_candidates(const Atom& a, const std::string& v,
                                     const Assignment& val, const Box& box)
    -> std::optional<std::vector<std::int64_t>>;

// Evaluate one atom under a valuation; nullopt when a variable is unbound.
[[nodiscard]] auto atom_holds(const Atom& a, const Assignment& val)
    -> std::optional<bool>;

// The DFS driver.
struct Search {
    const Plan& plan;
    SearchLimits limits;
    std::vector<std::string> order;                  // most-constrained first
    const UCond& original;      // verification target
    std::map<std::string, Box>& boxes;
    std::vector<Assignment>& solutions;
    std::vector<const Atom*> prune;                  // pure-conjunct atoms
    std::int64_t states = 0;
    bool budget_stop = false;

    [[nodiscard]] auto stopped() -> bool {
        if (budget_stop) return true;
        if (states > limits.max_search_states
            || static_cast<int>(solutions.size()) >= limits.max_solutions) {
            budget_stop = true;
            return true;
        }
        return false;
    }

    [[nodiscard]] auto others_bound(const Atom& a, const std::string& v,
                                    const Assignment& val) -> bool {
        for (auto& w : a.vars)
            if (w != v && val.find(w) == val.end()) return false;
        return true;
    }

    auto dfs(int idx, Assignment& val) -> void {
        if (stopped()) return;
        if (idx == static_cast<int>(order.size())) {
            // Complete valuation: verify against the ORIGINAL condition.
            if (auto r = evaluate_condition(*original, val))
                if (*r) solutions.push_back(val);
            return;
        }
        ++states;
        if (stopped()) return;
        const std::string& v = order[idx];
        const Box& box = boxes.at(v);

        // Candidate reduction from equation atoms now univariate in v.
        std::vector<std::int64_t> cands;
        bool reduced = false;
        for (auto* a : prune) {
            if (std::find(a->vars.begin(), a->vars.end(), v) == a->vars.end()) continue;
            if (!others_bound(*a, v, val)) continue;
            if (!a->is_equation()) continue;
            if (auto rc = reduce_candidates(*a, v, val, box)) {
                if (rc->empty()) return;
                if (reduced) {
                    std::vector<std::int64_t> inter;
                    std::set_intersection(cands.begin(), cands.end(),
                                          rc->begin(), rc->end(),
                                          std::back_inserter(inter));
                    cands = std::move(inter);
                    if (cands.empty()) return;
                } else {
                    cands = std::move(*rc);
                    reduced = true;
                }
            }
        }

        auto visit = [&](std::int64_t c) {
            if (stopped()) return;
            Assignment val2 = val;
            val2[v] = c;
            for (auto* a : prune) {
                if (std::find(a->vars.begin(), a->vars.end(), v) == a->vars.end()) continue;
                if (!others_bound(*a, v, val2)) continue;
                if (auto h = atom_holds(*a, val2))
                    if (!*h) return;
            }
            val = std::move(val2);
            dfs(idx + 1, val);
            val.erase(v);
        };

        if (reduced) {
            for (auto c : cands) {
                if (stopped()) return;
                visit(c);
            }
            return;
        }
        for (std::int64_t c = *box.lo; c <= *box.hi; ++c) {
            if (stopped()) return;
            visit(c);
        }
    }
};

}  // namespace systems
}  // namespace detail
} // namespace algebra
