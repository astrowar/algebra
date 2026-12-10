// ── Definitions for <algebra/simplify_combine.hpp> (compiled once, not per TU) ───────────────
// The header keeps the types, the constants and the declarations; the bodies
// below are verbatim, only the leading inline keyword was dropped.
#include <algebra/simplify/simplify_combine.hpp>
#include <algebra/simplify/simplify_flatten.hpp>

#include <algorithm>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace algebra::detail::simplify {

UExpr combine_add_terms(UExpr node) {
    using E = Expr;
    std::vector<Term> terms;
    flatten_add(std::move(node), terms);

    // Extract shape (term without its numeric coefficient) — the one traversal
    // (split_term) already stripped every numeric factor and every Neg into the
    // coefficient, so the shape is just the remaining non-numeric parts (the
    // R27/R29 invariant: a nested Neg never survives into the shape).
    auto shape_of = [](const E& t) -> UExpr {
        auto sp = split_term(t);
        if (sp.rest.empty())
            return E::number(NumValue{std::int64_t{1}});
        UExpr result = sp.rest.front()->clone();
        for (std::size_t i = 1; i < sp.rest.size(); ++i)
            result = E::mul(std::move(result), sp.rest[i]->clone());
        return result;
    };

    // Group by key: accumulate coefficients.
    struct Entry { NumValue coeff{}; UExpr shape; };
    std::vector<Entry> entries;
    std::map<std::string, int> index;
    NumValue constant{};

    for (auto& t : terms) {
        auto key = term_key(*t.expr);
        auto coeff = term_coeff(*t.expr);

        if (key.empty()) {
            constant = constant + coeff;
        } else {
            auto it = index.find(key);
            if (it != index.end()) {
                entries[it->second].coeff = entries[it->second].coeff + coeff;
            } else {
                index[key] = static_cast<int>(entries.size());
                entries.push_back({coeff, shape_of(*t.expr)});
            }
        }
    }

    // Build result terms.
    std::vector<Term> result;
    if (constant != NumValue{std::int64_t{0}})
        result.push_back({E::number(constant)});

    for (auto& e : entries) {
        if (e.coeff == NumValue{std::int64_t{0}}) continue;
        if (e.coeff == NumValue{std::int64_t{1}}) {
            result.push_back({std::move(e.shape)});
        } else if (e.coeff == NumValue{std::int64_t{-1}}) {
            result.push_back({E::neg(std::move(e.shape))});
        } else {
            result.push_back({E::mul(E::number(e.coeff), std::move(e.shape))});
        }
    }

    if (result.empty()) return E::number(NumValue{std::int64_t{0}});

    // Degrees up front: the sort comparator ran degree_of per comparison
    // (O(n log n) tree walks); each degree is computed once here instead.
    std::vector<std::int64_t> degs;
    degs.reserve(result.size());
    for (const auto& t : result) degs.push_back(degree_of(*t.expr));
    std::vector<std::size_t> order(result.size());
    for (std::size_t i = 0; i < order.size(); ++i) order[i] = i;
    std::stable_sort(order.begin(), order.end(),
                     [&](std::size_t a, std::size_t b) { return degs[a] > degs[b]; });
    std::vector<Term> sorted;
    sorted.reserve(result.size());
    for (auto i : order) sorted.push_back(std::move(result[i]));

    return build_sum(std::move(sorted));
}

std::pair<UExpr, bool> merge_fractions(UExpr node) {
    using E = Expr;
    if (node->op != E::Op::Add) return {std::move(node), false};
    std::vector<Term> terms;
    flatten_add(std::move(node), terms);

    struct Acc { UExpr denom; UExpr numer; };
    std::vector<Acc> groups;
    std::map<std::string, int> index;
    std::vector<UExpr> out;
    bool changed = false;
    for (auto& t : terms) {
        // -(a/d) merges with a/d just like a/d with numerator -a.
        if (t.expr->op == E::Op::Neg && t.expr->lhs->op == E::Op::Div)
            t.expr = E::div(E::neg(std::move(t.expr->lhs->lhs)),
                              std::move(t.expr->lhs->rhs));
        if (t.expr->op == E::Op::Div) {
            auto dk = skey(*t.expr->rhs);
            auto it = index.find(dk);
            if (it == index.end()) {
                index[dk] = static_cast<int>(groups.size());
                groups.push_back({std::move(t.expr->rhs), std::move(t.expr->lhs)});
            } else {
                groups[it->second].numer =
                    E::add(std::move(groups[it->second].numer),
                           std::move(t.expr->lhs));
                changed = true;
            }
            continue;
        }
        out.push_back(std::move(t.expr));
    }
    for (auto& g : groups)
        out.push_back(E::div(std::move(g.numer), std::move(g.denom)));
    if (out.size() == 1)
        return {std::move(out.front()), changed};
    UExpr acc = std::move(out.front());
    for (std::size_t i = 1; i < out.size(); ++i)
        acc = E::add(std::move(acc), std::move(out[i]));
    return {std::move(acc), changed};
}
}  // namespace algebra::detail::simplify
