#pragma once
// ── Integer (Diophantine) systems — Phase 7 ────────────────────────────────────
// Solve a conjunction of polynomial conditions over the integers:
//
//   auto c = parse_condition("x^2 + 2 y^3 == 3681 && x > 0 && y > 0");
//   auto r = solve_systems(std::move(c), {"x", "y"});
//   // r.status == Solved, r.solutions == {{x=15, y=12}, {x=41, y=10}, {x=57, y=6}}
//
// Pipeline (details in the internal headers below):
//   1. normalize  NNF + atom classification + support validation
//   2. bounds     box derivation to a fixpoint (univariate Cauchy bound,
//                dominant-monomial bounds)
//   3. linear     cross-atom rules: Gauss-Jordan point boxes for pure
//                linear subsystems; disjunctions pinning one variable
//   4. search     DFS over the derived boxes; every recorded solution is
//                 independently verified against the ORIGINAL condition
//
// Honesty contract (same philosophy as the equality engine's UnknownReason):
//   Solved         every variable has a finite derived box and the search
//                 covered it completely — the solution list is complete.
//   NoSolutions    complete search (or a derived contradiction) found none.
//   Indeterminate  the search could not be made complete; `reason` says why:
//                   UnboundedVariable     a variable in the variable list has
//                                         no finite box (search would be
//                                         infinite — never claimed complete)
//                   UnsupportedExpression an atom is outside the Diophantine
//                                         grammar (function call, division by
//                                         a variable, Real leaf)
//                   ResourceLimit         a budget bound stopped the search;
//                                         `solutions` holds what was found so
//                                         far, marked incomplete
//
// Split per concern (each header ≤ 200 lines):
//   systems.hpp               this file: public types + entry point
//   systems_normalize.hpp     NNF → conjuncts/atoms, validation
//   systems_bounds.hpp        boxes, monomial ranges, per-atom rules
//   systems_linear.hpp        cross-atom rules: linear points, disjunct pins
//   systems_search.hpp        fixpoint driver + DFS + candidate reduction

#include <algebra/condition.hpp>
#include <algebra/expr.hpp>
#include <algebra/manipulation.hpp>   // replace() (verification)

#include <algorithm>
#include <cstdint>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace algebra {

// ── Public types ──────────────────────────────────────────────────────────────

// Value domain of the unknowns. Integers is Phase 7; the others are reserved
// (solving over the rationals / reals needs root isolation — out of scope).
enum class NumberDomain { Integers };

enum class SystemStatus { Solved, NoSolutions, Indeterminate };

// Stable cause codes for Indeterminate results. Tests and UIs branch on the
// code, not on diagnostic substrings (Phase 6A pattern).
enum class SystemReason {
    None,                   // status != Indeterminate
    UnboundedVariable,      // no finite box for some listed variable
    UnsupportedExpression,  // atom outside the Diophantine grammar
    ResourceLimit           // budget stopped the search before completion
};

[[nodiscard]] inline auto to_string(SystemStatus s) -> std::string_view {
    switch (s) {
        case SystemStatus::Solved:        return "Solved";
        case SystemStatus::NoSolutions:   return "NoSolutions";
        case SystemStatus::Indeterminate: return "Indeterminate";
    }
    return "??";
}
[[nodiscard]] inline auto to_string(SystemReason r) -> std::string_view {
    switch (r) {
        case SystemReason::None:                  return "None";
        case SystemReason::UnboundedVariable:     return "UnboundedVariable";
        case SystemReason::UnsupportedExpression:  return "UnsupportedExpression";
        case SystemReason::ResourceLimit:          return "ResourceLimit";
    }
    return "??";
}

// Budgets for the search. Bounding a tier never weakens soundness: hitting a
// budget can only turn a complete verdict into Indeterminate, never a wrong
// solution (every recorded solution is independently verified).
struct SearchLimits {
    int max_search_states = 100000;   // DFS node visits
    int max_solutions = 1000;         // recorded-solution cap
};

// A solution: variable -> integer value (all listed variables bound).
using Assignment = std::map<std::string, std::int64_t>;

// A finite/infinite integer interval [lo, hi]; nullopt end = ±∞.
struct Box {
    std::optional<std::int64_t> lo, hi;

    [[nodiscard]] auto finite() const -> bool { return lo.has_value() && hi.has_value(); }
    [[nodiscard]] auto empty() const -> bool { return lo && hi && *lo > *hi; }
    [[nodiscard]] auto size() const -> std::optional<std::int64_t> {
        if (!finite()) return std::nullopt;
        return *hi - *lo + 1;
    }
    // Intersect with a candidate refinement (no-op when the candidate is looser).
    void refine(std::optional<std::int64_t> nlo, std::optional<std::int64_t> nhi) {
        if (nlo && (!lo || *nlo > *lo)) lo = nlo;
        if (nhi && (!hi || *nhi < *hi)) hi = nhi;
    }
    [[nodiscard]] auto contains(std::int64_t v) const -> bool {
        if (lo && v < *lo) return false;
        if (hi && v > *hi) return false;
        return true;
    }
    [[nodiscard]] auto print() const -> std::string {
        std::ostringstream os;
        if (lo) os << '[' << *lo; else os << "-inf";
        os << ", ";
        if (hi) os << *hi << ']'; else os << "+inf";
        return os.str();
    }
    [[nodiscard]] friend auto operator==(const Box& a, const Box& b) -> bool {
        return a.lo == b.lo && a.hi == b.hi;
    }
};

struct SystemResult {
    SystemStatus status = SystemStatus::Indeterminate;
    SystemReason reason = SystemReason::None;
    // Verified solutions, sorted (variable order of the query) and unique.
    std::vector<Assignment> solutions;
    // Derived boxes per listed variable (diagnostics; infinite when the
    // fixpoint could not bound the variable).
    std::map<std::string, Box> boxes;
    std::int64_t search_states = 0;
    bool budget_stop = false;
    // Human-readable cause for the blocked plan (Indeterminate +
    // UnsupportedExpression): which atom was outside the grammar, why.
    std::string blocked_detail;
    [[nodiscard]] auto print_summary() const -> std::string {
        std::ostringstream os;
        os << to_string(status);
        if (reason != SystemReason::None)
            os << " (" << to_string(reason) << ")";
        if (!blocked_detail.empty()) os << ": " << blocked_detail;
        os << " — " << solutions.size() << " solution(s), "
           << search_states << " search states";
        if (budget_stop) os << " [budget stopped the search]";
        os << "\n";
        for (auto& a : solutions) {
            os << "  {";
            bool first = true;
            for (auto& [v, c] : a) {
                if (!first) os << ", ";
                first = false;
                os << v << " = " << c;
            }
            os << "}\n";
        }
        return os.str();
    }
};

// ── Entry point ───────────────────────────────────────────────────────────────

// Solve the condition over the given variable list in the integer domain.
// Throws std::runtime_error for programming-level errors (a free variable of
// the condition that is not in `vars`); mathematical incompleteness is
// reported in the result, never thrown.
[[nodiscard]] inline auto solve_systems(std::unique_ptr<Condition> cond,
                                        std::vector<std::string> vars,
                                        NumberDomain domain = NumberDomain::Integers,
                                        SearchLimits limits = {}) -> SystemResult;

} // namespace algebra

#include <algebra/systems_normalize.hpp>
#include <algebra/systems_bounds.hpp>
#include <algebra/systems_linear.hpp>
#include <algebra/systems_search.hpp>

// ── Entry-point implementation ────────────────────────────────────────────────

namespace algebra {

[[nodiscard]] inline auto solve_systems(std::unique_ptr<Condition> cond,
                                        std::vector<std::string> vars,
                                        NumberDomain domain,
                                        SearchLimits limits) -> SystemResult {
    (void)domain;   // Phase 7: Integers is the only implemented domain
    if (vars.empty())
        throw std::runtime_error{"solve_systems: empty variable list"};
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
        if (!boxes.at(v).finite()) {
            r.status = SystemStatus::Indeterminate;
            r.reason = SystemReason::UnboundedVariable;
            return r;
        }

    // Most-constrained-first variable order (smaller box, then name).
    std::vector<std::string> order = vars;
    std::sort(order.begin(), order.end(), [&](const auto& a, const auto& b) {
        auto sa = boxes.at(a).size().value_or(std::numeric_limits<std::int64_t>::max());
        auto sb = boxes.at(b).size().value_or(std::numeric_limits<std::int64_t>::max());
        if (sa != sb) return sa < sb;
        return a < b;
    });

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
    std::sort(r.solutions.begin(), r.solutions.end(), [&](const auto& a, const auto& b) {
        for (auto& v : vars)
            if (a.at(v) != b.at(v)) return a.at(v) < b.at(v);
        return false;
    });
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

} // namespace algebra
