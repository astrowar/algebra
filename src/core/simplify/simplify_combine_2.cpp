// ── Definitions for <algebra/simplify_combine.hpp> (compiled once, not per TU) ───────────────
// The header keeps the types, the constants and the declarations; the bodies
// below are verbatim, only the leading inline keyword was dropped.
#include <algebra/simplify/simplify_combine.hpp>
#include <algebra/simplify/simplify_flatten.hpp>
#include <algebra/matching/matching.hpp>   // structurally_equal

#include <algorithm>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace algebra::detail::simplify {

namespace {

// Extract shape (term without its numeric coefficient) — the one traversal
// (split_term) already stripped every numeric factor and every Neg into the
// coefficient, so the shape is just the remaining non-numeric parts (the
// R27/R29 invariant: a nested Neg never survives into the shape). Pure function:
// it reads nothing but its argument, so it does not need to be a closure.
auto shape_of(const Expr& t) -> UExpr {
    auto sp = split_term(t);
    if (sp.rest.empty())
        return Expr::number(NumValue{std::int64_t{1}});
    UExpr result = sp.rest.front()->clone();
    for (std::size_t i = 1; i < sp.rest.size(); ++i)
        result = Expr::mul(std::move(result), sp.rest[i]->clone());
    return result;
}

}  // namespace

namespace {

// Multiset equality over tree pointers, compared structurally. Small sets (the
// factors of one term), so no hashing and no key string is involved.
auto same_parts(const std::vector<const Expr*>& a,
                const std::vector<const Expr*>& b) -> bool {
    if (a.size() != b.size()) return false;
    std::vector<bool> taken(b.size(), false);
    for (const Expr* p : a) {
        std::size_t found = b.size();
        for (std::size_t j = 0; j < b.size(); ++j)
            if (!taken[j] && structurally_equal(*b[j], *p)) { found = j; break; }
        if (found == b.size()) return false;
        taken[found] = true;
    }
    return true;
}

}  // namespace

UExpr combine_add_terms(UExpr node) {
    using E = Expr;
    std::vector<Term> terms;
    flatten_add(std::move(node), terms);

    // Extract shape (term without its numeric coefficient) — the one traversal
    // (split_term) already stripped every numeric factor and every Neg into the
    // coefficient, so the shape is just the remaining non-numeric parts (the
    // R27/R29 invariant: a nested Neg never survives into the shape).

    // Group like terms by STRUCTURE: one descent per term yields the coefficient and
    // the parts, and a term with no non-numeric part is the constant. The previous
    // version built a textual key per term (`term_key`) and grouped in a
    // map<string,int> — string work on the hottest path of the simplifier, answering
    // a question that is a tree comparison. Linear scan over the groups is fine here:
    // the number of distinct shapes in one sum is small.
    struct Entry { NumValue coeff{}; UExpr shape; std::vector<const Expr*> parts; };
    std::vector<Entry> entries;
    NumValue constant{};

    for (auto& t : terms) {
        auto sp = split_structure(*t.expr);
        if (sp.rest.empty()) {
            constant = constant + sp.coeff;
            continue;
        }
        // Like terms ⇔ the part MULTISETS agree. Order-insensitive on purpose: the
        // textual key used to sort the pieces, so x*y pooled with y*x; comparing them
        // positionally would silently stop combining those. Duplicates count too
        // (x*x vs x*y must not merge), hence the consume-one-match loop.
        std::size_t hit = entries.size();
        for (std::size_t i = 0; i < entries.size(); ++i)
            if (same_parts(entries[i].parts, sp.rest)) { hit = i; break; }
        if (hit == entries.size())
            entries.push_back({sp.coeff, shape_of(*t.expr), sp.rest});
        else
            entries[hit].coeff = entries[hit].coeff + sp.coeff;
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
    std::vector<Acc> groups;      // denominators compared structurally, no key map
    std::vector<UExpr> out;
    bool changed = false;
    for (auto& t : terms) {
        // -(a/d) merges with a/d just like a/d with numerator -a.
        if (t.expr->op == E::Op::Neg && t.expr->lhs->op == E::Op::Div)
            t.expr = E::div(E::neg(std::move(t.expr->lhs->lhs)),
                              std::move(t.expr->lhs->rhs));
        if (t.expr->op == E::Op::Div) {
            // Same denominator ⇔ structurally equal denominators. Compared before the
            // move: after `std::move` there is nothing left to compare against.
            std::size_t hit = groups.size();
            for (std::size_t i = 0; i < groups.size(); ++i)
                if (structurally_equal(*groups[i].denom, *t.expr->rhs)) { hit = i; break; }
            if (hit == groups.size()) {
                groups.push_back({std::move(t.expr->rhs), std::move(t.expr->lhs)});
            } else {
                groups[hit].numer =
                    E::add(std::move(groups[hit].numer), std::move(t.expr->lhs));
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
