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
#include <algebra/solve.hpp>
#include <algebra/systems.hpp>

#include <algorithm>
#include <functional>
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
[[nodiscard]] inline auto derive_boxes(const Plan& plan, const std::vector<std::string>& vars)
    -> std::pair<std::map<std::string, Box>, bool> {
    std::map<std::string, Box> boxes;
    for (auto& v : vars) boxes.emplace(v, Box{});
    for (auto& cj : plan.conjuncts)
        for (auto& d : cj.disjuncts)
            if (d.empty()) return {boxes, true};    // explicit False conjunct
    std::vector<LinRow> rows;
    for (auto& cj : plan.conjuncts)
        if (cj.pure())
            for (auto& a : cj.disjuncts[0])
                if (auto row = linear_row(a, vars)) rows.push_back(*row);
    if (!rows.empty()) {
        auto lin = solve_linear_rows(rows, vars);
        if (lin.infeasible) return {boxes, true};
        for (auto& [v, q] : lin.points) {
            if (q.denominator() != 1) return {boxes, true};   // non-integer point
            boxes[v] = Box{std::optional<std::int64_t>{q.numerator()},
                           std::optional<std::int64_t>{q.numerator()}};
        }
    }
    for (auto& cj : plan.conjuncts) {
        if (cj.pure()) continue;
        if (auto dc = disjunct_candidates(cj, vars)) {
            if (dc->second.empty()) return {boxes, true};
            auto lo = *dc->second.begin();
            auto hi = *dc->second.rbegin();
            boxes.at(dc->first).refine(lo, hi);
            if (boxes.at(dc->first).empty()) return {boxes, true};
        }
    }
    bool infeasible = false;
    bool changed = true;
    int passes = 0;
    const int max_passes = 4 * static_cast<int>(vars.size()) + 4;
    while (changed && passes < max_passes && !infeasible) {
        changed = false;
        ++passes;
        auto before = boxes;
        for (auto& cj : plan.conjuncts) {
            if (!cj.pure()) continue;
            for (auto& a : cj.disjuncts[0]) {
                for (auto& v : a.vars) {
                    auto r = a.is_equation()
                        ? refine_from_equation(a, v, boxes)
                        : refine_from_inequality(a, v, boxes);
                    if (r.infeasible) { infeasible = true; break; }
                    if (!r.derived) continue;
                    auto& b = boxes.at(v);
                    b.refine(r.box.lo, r.box.hi);
                    if (b.empty()) { infeasible = true; break; }
                }
                if (infeasible) break;
            }
            if (infeasible) break;
        }
        if (!infeasible)
            for (const auto& [v, b] : boxes)
                if (b != before.at(v)) { changed = true; break; }
    }
    return {boxes, infeasible};
}

// Reduce an equation atom to its candidate values for v (see above).
// nullopt = no reduction possible (enumerate the whole box); an empty
// vector = no candidate works (prune the branch).
[[nodiscard]] inline auto reduce_candidates(const Atom& a, const std::string& v,
                                            const Assignment& val, const Box& box)
    -> std::optional<std::vector<std::int64_t>> {
    auto m = a.polynomial();
    if (!m) return std::nullopt;
    polynomial::CoefficientMap cur = *m;
    for (auto& w : a.vars) {
        if (w == v) continue;
        auto wit = val.find(w);
        if (wit == val.end()) return std::nullopt;
        auto s = polynomial::substitute(cur, w, Rational{wit->second});
        if (!s) return std::nullopt;
        cur = std::move(*s);
    }
    int deg = 0;
    for (const auto& [mon, c] : cur) {
        (void)c;
        if (mon.empty()) continue;
        if (mon.size() != 1) return std::nullopt;
        if (mon.begin()->first != v) return std::nullopt;
        deg = std::max(deg, static_cast<int>(mon.begin()->second));
    }
    if (deg == 0) {
        bool zero = true;
        for (const auto& [mon, c] : cur)
            if (mon.empty() && c != Rational{0}) zero = false;
        if (zero) return std::nullopt;              // identity: every v works
        return std::vector<std::int64_t>{};        // contradiction: none work
    }
    std::vector<Rational> coeffs(deg + 1, Rational{0});
    for (const auto& [mon, c] : cur)
        coeffs[mon.empty() ? 0 : static_cast<int>(mon.at(v))] = c;
    std::vector<NumValue> nv;
    nv.reserve(coeffs.size());
    for (auto& c : coeffs) nv.push_back(c);
    SolveResult sr;
    try {
        if (deg == 1)
            sr = detail::solve::solve_linear(Expr::number(nv[1]), Expr::number(nv[0]));
        else if (deg == 2)
            sr = detail::solve::solve_quadratic(Expr::number(nv[2]), Expr::number(nv[1]), Expr::number(nv[0]));
        else {
            std::vector<std::unique_ptr<Expr>> coeffs;
            coeffs.reserve(nv.size());
            for (auto& c : nv) coeffs.push_back(Expr::number(c));
            sr = detail::solve::solve_higher(std::move(coeffs));
        }
    } catch (const std::exception&) {
        return std::nullopt;
    }
    std::set<std::int64_t> cands;
    for (auto& s : sr.roots) {
        if (s.rfind("no ", 0) == 0) continue;
        std::unique_ptr<Expr> e;
        try { e = parse(s); } catch (const std::exception&) { continue; }
        auto n = e->evaluate();
        if (auto ri = n.as_int())
            if (box.contains(*ri)) cands.insert(*ri);
    }
    return std::vector<std::int64_t>(cands.begin(), cands.end());
}

// Evaluate one atom under a valuation; nullopt when a variable is unbound.
[[nodiscard]] inline auto atom_holds(const Atom& a, const Assignment& val)
    -> std::optional<bool> {
    for (auto& v : a.vars)
        if (val.find(v) == val.end()) return std::nullopt;
    Condition tmp;
    tmp.op = a.cmp;
    tmp.lhs = a.lhs->clone();
    tmp.rhs = a.rhs->clone();
    return condition::eval_atom(tmp, val);
}

// The DFS driver.
struct Search {
    const Plan& plan;
    SearchLimits limits;
    std::vector<std::string> order;                  // most-constrained first
    const std::unique_ptr<Condition>& original;      // verification target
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
