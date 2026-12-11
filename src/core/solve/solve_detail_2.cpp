// ── Definitions for <algebra/solve_detail.hpp> (compiled once, not per TU)────────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include "core/solve/solve_detail.hpp"
// Pulled after the target header: its bodies need it and the header
// itself cannot include it without a cycle back onto solve_detail.hpp.
#include <algebra/simplify/simplify.hpp>

#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace algebra::detail::solve {

auto walk_add_tree(const Expr& node, Var target,
                   std::vector<TermInfo>& out) -> bool {
    using E = Expr;
    if (node.op == E::Op::Add) {
        if (!walk_add_tree(*node.lhs, target, out)) return false;
        if (!walk_add_tree(*node.rhs, target, out)) return false;
        return true;
    }
    auto info = classify_term(node, target);
    if (!info) return false;
    out.push_back(std::move(*info));
    return true;
}

auto polynomial_coefficients(UExpr expr,
                             Var target)
    -> std::optional<std::vector<UExpr>> {
    auto simplified = algebra::simplify(std::move(expr));

    std::vector<TermInfo> terms;
    if (simplified->op == Expr::Op::Number) {
        terms.push_back({simplified->clone(), 0});
    } else {
        if (!walk_add_tree(*simplified, target, terms))
            return std::nullopt;   // not a univariate polynomial in `var`
    }

    if (terms.empty()) {
        std::vector<UExpr> result;
        result.push_back(Expr::number_int(0));
        return result;
    }

    std::int64_t max_deg = 0;
    for (auto& t : terms) max_deg = std::max(max_deg, t.degree);

    // The one place solve's degree ceiling is stated. Without it the vector
    // below is sized by an exponent the caller never agreed to pay for — and
    // before TermInfo::degree was int64, a wrapped degree indexed it out of
    // range. Refusing is honest: solve reports "not polynomial".
    if (max_deg > kMaxSolveDegree)
        return std::nullopt;   // over the coefficient-vector ceiling

    std::vector<UExpr> coeffs;
    coeffs.reserve(static_cast<std::size_t>(max_deg) + 1);
    for (std::int64_t i = 0; i <= max_deg; ++i)
        coeffs.push_back(Expr::number_int(0));
    for (auto& t : terms) {
        // classify_term only accepts degrees in [0, kMaxSolveDegree] (checked
        // above), so this index is in range.
        const auto idx = static_cast<std::size_t>(t.degree);
        coeffs[idx] = algebra::simplify(Expr::add(std::move(coeffs[idx]), std::move(t.coeff)));
    }

    // Trim leading zeros
    while (coeffs.size() > 1 && expr_is_zero(coeffs.back()))
        coeffs.pop_back();
    return coeffs;
}

auto classify_linear_term(const Expr& term,
                          const std::vector<Var>& targets)
    -> std::optional<LinearTerm> {
    using E = Expr;

    // Which slot of the system a Variable leaf fills; kNoSlot when it is none of
    // them. IDENTITY compare — no name decoding on this path.
    auto slot_of = [&targets](const Expr& leaf) -> std::size_t {
        for (std::size_t i = 0; i < targets.size(); ++i)
            if (targets[i].matches(leaf.sym_id())) return i;
        return LinearTerm::kNoSlot;
    };

    // Constant: Number leaf
    if (term.op == E::Op::Number)
        return LinearTerm{term.clone(), LinearTerm::kNoSlot};

    // Variable: bare variable belonging to the system (or a foreign one, which
    // the caller treats as part of the constant term — unchanged behaviour).
    if (term.op == E::Op::Variable) {
        const std::size_t slot = slot_of(term);
        return LinearTerm{slot == LinearTerm::kNoSlot ? term.clone() : E::number_int(1), slot};
    }

    // Neg wrapper
    if (term.op == E::Op::Neg) {
        auto sub = classify_linear_term(*term.lhs, targets);
        if (!sub) return std::nullopt;
        return LinearTerm{E::neg(std::move(sub->coeff)), sub->slot};
    }

    // Mul: a * v or v * a
    if (term.op == E::Op::Mul) {
        if (term.lhs->op == E::Op::Variable) {
            const std::size_t slot = slot_of(*term.lhs);
            if (slot != LinearTerm::kNoSlot)
                return LinearTerm{term.rhs->clone(), slot};
        }
        if (term.rhs->op == E::Op::Variable) {
            const std::size_t slot = slot_of(*term.rhs);
            if (slot != LinearTerm::kNoSlot)
                return LinearTerm{term.lhs->clone(), slot};
        }
    }

    return LinearTerm{term.clone(), LinearTerm::kNoSlot};
}

auto walk_linear_add_tree(const Expr& node,
                          const std::vector<Var>& targets,
                          std::vector<LinearTerm>& out) -> bool {
    using E = Expr;
    if (node.op == E::Op::Add) {
        if (!walk_linear_add_tree(*node.lhs, targets, out)) return false;
        if (!walk_linear_add_tree(*node.rhs, targets, out)) return false;
        return true;
    }
    auto info = classify_linear_term(node, targets);
    if (!info) return false;
    out.push_back(std::move(*info));
    return true;
}

auto extract_linear_eq(const Expr& expr,
                       const std::vector<Var>& targets)
    -> LinearEq {
    using E = Expr;
    LinearEq eq;
    eq.coeffs.resize(targets.size());   // null slots = zero coefficient
    eq.constant = nullptr;

    std::function<void(const Expr&, bool)> collect = [&](const Expr& node, bool negated) {
        if (node.op == E::Op::Add) {
            collect(*node.lhs, negated);
            collect(*node.rhs, negated);
            return;
        }
        if (node.op == E::Op::Sub) {
            collect(*node.lhs, negated);
            collect(*node.rhs, !negated);
            return;
        }
        auto info = classify_linear_term(node, targets);
        if (!info) return;
        auto term = negated ? E::neg(std::move(info->coeff)) : std::move(info->coeff);
        if (info->slot == LinearTerm::kNoSlot) {
            if (!eq.constant)
                eq.constant = std::move(term);
            else
                eq.constant = E::add(std::move(eq.constant), std::move(term));
        } else {
            // The slot exists by construction: kNoSlot took the branch above and the
            // rest of the slots came from the same list.
            UExpr& slot = eq.coeffs[info->slot];
            if (slot)
                slot = E::add(std::move(slot), std::move(term));
            else
                slot = std::move(term);
        }
    };

    collect(expr, false);
    if (!eq.constant) eq.constant = E::number_int(0);
    eq.constant = algebra::simplify(std::move(eq.constant));
    for (auto& c : eq.coeffs) {
        if (c) c = algebra::simplify(std::move(c));
    }
    return eq;
}
}  // namespace algebra::detail::solve
