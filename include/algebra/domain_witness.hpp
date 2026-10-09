#pragma once
// ── Domain witnesses ───────────────────────────────────────────────────────────
// Sound, deliberately incomplete witness search for domain-mismatch (NotEqual)
// proofs: try explicit rational valuations (base grid + linear roots of the
// violated guard). A returned valuation is verified exactly, so it is a proof;
// absence is only Unknown.

#include <algebra/domain.hpp>
#include <algebra/resource_budget.hpp>

#include <algorithm>
#include <cstddef>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace algebra::detail::domain {

[[nodiscard]] inline auto find_domain_witness(
        const DomainInfo& off,          // side claimed undefined at the witness
        const DomainInfo& on,           // side that must be defined there
        const std::function<bool(const Valuation&)>& universe,
        equality::ResourceBudget& budget,
        std::size_t max_symbols = 3)
    -> std::optional<Valuation> {
    if (off.is_total() || on.unresolved || on.empty_domain) return std::nullopt;

    // Symbols involved.
    std::set<std::string> syms;
    std::function<void(const Expr&)> collect =
        [&](const Expr& e) {
        using E = Expr;
        switch (e.op) {
            case E::Op::Variable: syms.insert(e.name); break;
            case E::Op::Neg:      collect(*e.lhs); break;
            case E::Op::Add: case E::Op::Sub: case E::Op::Mul: case E::Op::Div:
            case E::Op::Pow:      collect(*e.lhs); collect(*e.rhs); break;
            case E::Op::Apply:
                for (const auto& a : e.args) collect(*a);
                break;
            case E::Op::Number: break;
        }
    };
    for (const auto& g : off.guards) collect(*g.arg);
    for (const auto& g : on.guards)  collect(*g.arg);
    if (syms.size() > max_symbols) return std::nullopt;

    // Candidate values: base grid + roots of off's linear guards.
    std::map<std::string, std::set<Rational>> pool;
    for (const auto& s : syms)
        pool[s] = {Rational{0}, Rational{1}, Rational{-1}, Rational{2}, Rational{-2}};
    for (const auto& g : off.guards) {
        if (auto lf = linear_form(*g.arg);
            lf && !lf->sym.empty() && lf->a != Rational{0})
            pool[lf->sym].insert(-lf->b / lf->a);
    }

    std::vector<std::string> order;
    std::vector<std::vector<Rational>> values;
    for (auto& [s, p] : pool) {
        order.push_back(s);
        values.emplace_back(p.begin(), p.end());
    }

    Valuation v;
    std::vector<std::size_t> idx(order.size(), 0);
    for (;;) {
        // Shared per-request candidate budget (Phase 6A, §10.3): a refusal
        // ends the search as incompleteness, never as a claim.
        if (!budget.admit_candidate(equality::SearchArea::DomainWitness)) break;
        for (std::size_t i = 0; i < order.size(); ++i) v[order[i]] = values[i][idx[i]];

        if (universe(v)) {
            // "Undefined" must be PROVED: a guard counts only when its
            // argument evaluates exactly and violates the guard. An inexact
            // argument (e.g. cos(x) at x=1) leaves the guard unproven, which
            // is not undefinedness.
            const bool off_undefined =
                off.empty_domain || std::any_of(off.guards.begin(), off.guards.end(),
                                                [&](const auto& g) { return g.decisively_violated_at(v); });
            const bool on_defined =
                std::all_of(on.guards.begin(), on.guards.end(),
                            [&](const auto& g) { return g.satisfied_at(v); });
            if (off_undefined && on_defined) return v;
        }

        bool done = true;
        for (int i = static_cast<int>(order.size()) - 1; i >= 0; --i) {
            if (++idx[i] < values[i].size()) { done = false; break; }
            idx[i] = 0;
        }
        if (done) break;
    }
    return std::nullopt;
}

}  // namespace algebra::detail::domain
