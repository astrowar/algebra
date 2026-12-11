// ── Definitions for <algebra/systems_search.hpp> (compiled once, not per TU)──────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
// Include the parent first: <systems.hpp> pulls this child header in at
// the bottom of its own body, so a direct child include would mark it seen
// before its declarations exist.
#include "core/polynomial/polynomial_detail.hpp"
#include <algebra/systems/systems.hpp>
#include <algebra/condition/condition.hpp>
#include "core/condition/condition_detail.hpp"
#include <algebra/solve/solve_solvers.hpp>
#include <algebra/systems/systems_linear.hpp>
#include <algebra/systems/systems_bounds.hpp>
#include <algebra/systems/systems_search.hpp>

#include <algorithm>
#include <functional>
#include <limits>
#include <map>
#include <optional>
#include <set>
#include <vector>

namespace algebra::detail::systems {

auto derive_boxes(const Plan& plan, const std::vector<std::string>& vars)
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
            box_refine(boxes.at(dc->first), lo, hi);
            if (box_is_empty(boxes.at(dc->first))) return {boxes, true};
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
                    auto r = atom_is_equation(a)
                        ? refine_from_equation(a, v, boxes)
                        : refine_from_inequality(a, v, boxes);
                    if (r.infeasible) { infeasible = true; break; }
                    if (!r.derived) continue;
                    auto& b = boxes.at(v);
                    box_refine(b, r.box.lo, r.box.hi);
                    if (box_is_empty(b)) { infeasible = true; break; }
                }
                if (infeasible) break;
            }
            if (infeasible) break;
        }
        if (!infeasible)
            for (const auto& [v, b] : boxes)
                if (!box_eq(b, before.at(v))) { changed = true; break; }
    }
    return {boxes, infeasible};
}

auto reduce_candidates(const Atom& a, const std::string& v,
                       const Assignment& val, const Box& box)
    -> std::optional<std::vector<std::int64_t>> {
    auto m = atom_polynomial(a);
    if (!m) return std::nullopt;
    const SymbolId vid = find_symbol(v);   // alvo como identidade; avaluacao segue por nome
    polynomial::CoefficientMap cur = *m;
    for (auto& w : a.vars) {
        if (w == v) continue;
        auto wit = val.find(w);
        if (wit == val.end()) return std::nullopt;
        auto s = polynomial::substitute(cur, find_symbol(w), Rational{wit->second});
        if (!s) return std::nullopt;
        cur = std::move(*s);
    }
    int deg = 0;
    for (const auto& [mon, c] : cur) {
        (void)c;
        if (mon.empty()) continue;
        if (mon.size() != 1) return std::nullopt;
        if (mon.begin()->first != vid) return std::nullopt;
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
        coeffs[mon.empty() ? 0 : static_cast<int>(mon.at(vid))] = c;
    std::vector<NumValue> nv;
    nv.reserve(coeffs.size());
    for (auto& c : coeffs) nv.push_back(c);
    SolveResult sr;
    if (deg == 1)
        sr = detail::solve::solve_linear(Expr::number(nv[1]), Expr::number(nv[0]));
    else if (deg == 2)
        sr = detail::solve::solve_quadratic(Expr::number(nv[2]), Expr::number(nv[1]), Expr::number(nv[0]));
    else {
        std::vector<UExpr> poly_coeffs;          // not the Rational `coeffs` above
        poly_coeffs.reserve(nv.size());
        for (auto& c : nv) poly_coeffs.push_back(Expr::number(c));
        sr = detail::solve::solve_higher(std::move(poly_coeffs));
    }
    std::set<std::int64_t> cands;
    for (std::size_t rj = 0; rj < solve_root_count(sr); ++rj) {   // pointer+len interface
        auto n = solve_root_at(sr, rj)->evaluate();
        if (auto ri = n.as_int())
            if (box_contains(box, *ri)) cands.insert(*ri);
    }
    return std::vector<std::int64_t>(cands.begin(), cands.end());
}

auto atom_holds(const Atom& a, const Assignment& val)
    -> std::optional<bool> {
    for (auto& v : a.vars)
        if (val.find(v) == val.end()) return std::nullopt;
    Condition tmp;
    tmp.op = a.cmp;
    tmp.lhs = a.lhs->clone();
    tmp.rhs = a.rhs->clone();
    return condition::eval_atom(tmp, val);
}
}  // namespace algebra::detail::systems
