// ── Definitions for <algebra/rational_witness.hpp> (compiled once, not per TU)────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/rational/rational_witness.hpp>

#include <cstddef>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace algebra::detail::rational {

auto complete_valuation(
        Valuation v, const std::set<std::string>& syms,
        const std::map<std::string, unsigned>& symbol_regions) -> Valuation {
    for (const auto& s : syms) {
        if (v.contains(s)) continue;
        const unsigned reg =
            symbol_regions.contains(s) ? symbol_regions.at(s) : 7u;
        if (reg & 2u) v[s] = Rational{0};
        else if (reg & 4u) v[s] = Rational{1};
        else v[s] = Rational{-1};
    }
    return v;
}

auto common_domain_nonempty(
        const domain::DomainInfo& da, const domain::DomainInfo& db,
        const std::function<bool(const Valuation&)>& universe,
        const std::map<std::string, unsigned>& symbol_regions,
        equality::ResourceBudget& budget,
        std::size_t max_symbols )
    -> bool {
    std::set<std::string> syms;
    for (const auto& g : da.guards) collect_symbols(*g.arg, syms);
    for (const auto& g : db.guards) collect_symbols(*g.arg, syms);
    if (syms.empty()) return universe(Valuation{});
    if (syms.size() > max_symbols) return false;

    const auto all_guards = [&](const Valuation& v) -> bool {
        for (const auto& g : da.guards)
            if (!g.satisfied_at(v)) return false;
        for (const auto& g : db.guards)
            if (!g.satisfied_at(v)) return false;
        return true;
    };

    std::vector<std::string> order;
    std::vector<std::vector<Rational>> values;
    for (const auto& s : syms) {
        const unsigned reg =
            symbol_regions.contains(s) ? symbol_regions.at(s) : 7u;
        std::vector<Rational> pool;
        for (const Rational t : {Rational{0}, Rational{1}, Rational{-1},
                                 Rational{2}, Rational{-2}}) {
            const unsigned r =
                t < Rational{0} ? 1u : (t == Rational{0} ? 2u : 4u);
            if ((reg & r) != 0u) pool.push_back(t);
        }
        if (pool.empty()) return false;   // region admits no candidate
        order.push_back(s);
        values.push_back(std::move(pool));
    }

    Valuation v;
    std::vector<std::size_t> idx(order.size(), 0);
    for (;;) {
        if (!budget.admit_candidate(equality::SearchArea::CommonDomain)) break;
        for (std::size_t i = 0; i < order.size(); ++i) v[order[i]] = values[i][idx[i]];
        if (universe(v) && all_guards(v)) return true;
        bool done = true;
        for (int i = static_cast<int>(order.size()) - 1; i >= 0; --i) {
            if (++idx[i] < values[i].size()) { done = false; break; }
            idx[i] = 0;
        }
        if (done) break;
    }
    return false;
}

auto find_grid_value_witness(
        const Expr& ea, const Expr& eb,
        const domain::DomainInfo& da, const domain::DomainInfo& db,
        const std::function<bool(const Valuation&)>& universe,
        const std::map<std::string, unsigned>& symbol_regions,
        const std::set<std::string>& grid_symbols,
        equality::ResourceBudget& budget)
    -> std::optional<Valuation> {
    const auto admissible_at = [&](const Valuation& v) -> bool {
        if (da.empty_domain || db.empty_domain) return false;
        if (!universe(v)) return false;
        for (const auto& g : da.guards)
            if (!g.satisfied_at(v)) return false;
        for (const auto& g : db.guards)
            if (!g.satisfied_at(v)) return false;
        auto va = domain::try_eval(ea, v), vb = domain::try_eval(eb, v);
        return va && vb && *va != *vb;
    };

    if (grid_symbols.size() > 3) return std::nullopt;
    if (grid_symbols.empty()) return std::nullopt;

    std::vector<std::string> order;
    std::vector<std::vector<Rational>> values;
    for (const auto& s : grid_symbols) {   // set: sorted order
        const unsigned reg =
            symbol_regions.contains(s) ? symbol_regions.at(s) : 7u;
        std::vector<Rational> pool;
        for (const Rational t : {Rational{0}, Rational{1}, Rational{-1},
                                 Rational{2}, Rational{-2}}) {
            const unsigned r =
                t < Rational{0} ? 1u : (t == Rational{0} ? 2u : 4u);
            if ((reg & r) != 0u) pool.push_back(t);
        }
        if (pool.empty()) return std::nullopt;
        order.push_back(s);
        values.push_back(std::move(pool));
    }

    Valuation v;
    std::vector<std::size_t> idx(order.size(), 0);
    for (;;) {
        if (!budget.admit_candidate(equality::SearchArea::ValueWitness)) break;
        for (std::size_t i = 0; i < order.size(); ++i) v[order[i]] = values[i][idx[i]];
        if (admissible_at(v)) return v;
        bool done = true;
        for (int i = static_cast<int>(order.size()) - 1; i >= 0; --i) {
            if (++idx[i] < values[i].size()) { done = false; break; }
            idx[i] = 0;
        }
        if (done) break;
    }
    return std::nullopt;
}

auto find_rational_value_witness(
        const Expr& ea, const Expr& eb,
        const domain::DomainInfo& da, const domain::DomainInfo& db,
        const std::function<bool(const Valuation&)>& universe,
        const std::map<std::string, unsigned>& symbol_regions,
        const polynomial::CoefficientMap& delta,
        const std::set<std::string>& grid_symbols,
        equality::ResourceBudget& budget)
    -> std::optional<Valuation> {
    // Stage 1: a certified Δ ≠ 0 point (respects the context sign regions).
    if (auto w = polynomial::find_polynomial_witness(delta, polynomial::CoefficientMap{}, symbol_regions)) {
        Valuation v = complete_valuation(*w, grid_symbols, symbol_regions);
        const auto admissible_at = [&](const Valuation& vv) -> bool {
            if (da.empty_domain || db.empty_domain) return false;
            if (!universe(vv)) return false;
            for (const auto& g : da.guards)
                if (!g.satisfied_at(vv)) return false;
            for (const auto& g : db.guards)
                if (!g.satisfied_at(vv)) return false;
            auto va = domain::try_eval(ea, vv), vb = domain::try_eval(eb, vv);
            return va && vb && *va != *vb;
        };
        if (admissible_at(v)) return v;
    }

    // Stage 2: bounded grid retry — the stage-1 point may violate a
    // denominator exclusion (e.g. x = 0 for 1/x) or a rich assumption.
    return find_grid_value_witness(ea, eb, da, db, universe,
                                   symbol_regions, grid_symbols, budget);
}
}  // namespace algebra::detail::rational
