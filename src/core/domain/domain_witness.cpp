// ── Definitions for <algebra/domain_witness.hpp> (compiled once, not per TU)──────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/domain/domain_witness.hpp>
#include "core/domain/domain_detail.hpp"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace algebra::detail::domain {

auto find_domain_witness(
        const DomainInfo& off,          // side claimed undefined at the witness
        const DomainInfo& on,           // side that must be defined there
        const std::function<bool(const Valuation&)>& universe,
        equality::ResourceBudget& budget,
        std::size_t max_symbols )
    -> std::optional<Valuation> {
    if (off.is_total() || on.unresolved || on.empty_domain) return std::nullopt;

    // Symbols involved.
    std::set<SymbolId> syms;
    std::function<void(const Expr&)> collect =
        [&](const Expr& e) {
        using E = Expr;
        switch (e.op) {
            case E::Op::Variable: syms.insert(e.sym_id()); break;   // identidade, nao nome
            case E::Op::Neg:      collect(*e.lhs); break;
            case E::Op::Add: case E::Op::Sub: case E::Op::Mul: case E::Op::Div:
            case E::Op::Pow:      collect(*e.lhs); collect(*e.rhs); break;
            case E::Op::Apply:
                for (const auto& a : e.args()) collect(*a);
                break;
            case E::Op::Number: break;
        }
    };
    for (const auto& g : off.guards) collect(*g.arg);
    for (const auto& g : on.guards)  collect(*g.arg);
    if (syms.size() > max_symbols) return std::nullopt;

    // Candidate values: base grid + roots of off's linear guards.
    std::map<SymbolId, std::set<Rational>> pool;   // chave = identidade do simbolo
    for (const auto& s : syms)
        pool[s] = {Rational{0}, Rational{1}, Rational{-1}, Rational{2}, Rational{-2}};
    for (const auto& g : off.guards) {
        if (auto lf = linear_form(*g.arg);
            lf && !lf->sym.empty() && lf->a != Rational{0})
            pool[intern_name(lf->sym)].insert(-lf->b / lf->a);   // borda: nome -> id
    }

    std::vector<SymbolId> order;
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
