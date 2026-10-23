// ── Definitions for <algebra/simplify_combine.hpp> (compiled once, not per TU) ───────────────
// The header keeps the types, the constants and the declarations; the bodies
// below are verbatim, only the leading inline keyword was dropped.
#include <algebra/simplify/simplify_combine.hpp>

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

    // Extract shape (term without its numeric coefficient) — strips ALL
    // numeric factors from a nested Mul tree, and every Neg: `term_coeff`
    // counts each Neg as a -1 factor, so none of them may stay in the shape
    // (the R27 invariant; flatten_add can hand this a `Neg(Neg(c))`, and
    // stripping one level made the term come back as -c — R29).
    auto shape_of = [](const E& t) -> UExpr {
        const E* inner = &t;
        while (inner->op == E::Op::Neg)
            inner = inner->lhs.get();
        if (inner->op == E::Op::Mul) {
            std::vector<const E*> parts;
            mul_non_num_parts(*inner, parts);
            if (parts.empty())
                return E::number(NumValue{std::int64_t{1}});
            UExpr result = parts.front()->clone();
            for (std::size_t i = 1; i < parts.size(); ++i)
                result = E::mul(std::move(result), parts[i]->clone());
            return result;
        }
        return inner->clone();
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

    std::stable_sort(result.begin(), result.end(),
        [](const Term& a, const Term& b) {
            return degree_of(*a.expr) > degree_of(*b.expr);
        });

    return build_sum(std::move(result));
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
