// ── Definitions for <algebra/simplify_flatten.hpp> (compiled once, not per TU)────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/simplify/simplify_flatten.hpp>

#include <memory>
#include <vector>

namespace algebra::detail::simplify {

// Give a flattened term the opposite sign, keeping exactly one sign at the top
// of it: `-c` for a Number, the operand for an already-negated term, a single
// `Neg` otherwise (see <algebra/simplify/simplify_flatten.hpp>).
void negate_term(Term& t) {
    using E = Expr;
    if (t.expr->op == E::Op::Number) {
        t.expr = E::number(-t.expr->num());
        return;
    }
    if (t.expr->op == E::Op::Neg) {
        t.expr = std::move(t.expr->lhs);
        return;
    }
    t.expr = E::neg(std::move(t.expr));
}

// Flatten `node` and flip every term it produces: -(a + b - c) → -a, -b, +c.
// Recursing (instead of flipping only the two children of the top Add/Sub) is
// what keeps a nested sum from surviving as one opaque term.
void flatten_negated(UExpr node, std::vector<Term>& out) {
    std::vector<Term> inner;
    flatten_add(std::move(node), inner);
    for (auto& t : inner) negate_term(t);
    for (auto& t : inner) out.push_back(std::move(t));
}

auto build_sum(std::vector<Term> terms) -> UExpr {
    using E = Expr;
    if (terms.empty()) return E::number(NumValue{std::int64_t{0}});
    auto acc = std::move(terms.front().expr);
    for (std::size_t i = 1; i < terms.size(); ++i)
        acc = E::add(std::move(acc), std::move(terms[i].expr));
    return acc;
}

void flatten_add(UExpr node, std::vector<Term>& out) {
    using E = Expr;
    if (node->op == E::Op::Add) {
        flatten_add(std::move(node->lhs), out);
        flatten_add(std::move(node->rhs), out);
    } else if (node->op == E::Op::Sub) {
        flatten_add(std::move(node->lhs), out);
        flatten_negated(std::move(node->rhs), out);
    } else if (node->op == E::Op::Neg) {
        flatten_negated(std::move(node->lhs), out);
    } else {
        out.push_back({std::move(node)});
    }
}
}  // namespace algebra::detail::simplify
