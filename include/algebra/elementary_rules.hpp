#pragma once
// ── Equality engine — context-aware normalization (§4d, Phase 5, internal) ──
// context_rules_pass (sign-justified abs/log/sqrt/tan rules) and
// elementary_normalize (bounded fixed point: simplify + context rules).
// Split out of elementary.hpp.
#include <algebra/canonicalize.hpp>
#include <algebra/domain_coerce.hpp>
#include <algebra/equality_types.hpp>
#include <algebra/elementary_sign.hpp>
#include <algebra/expr.hpp>
#include <algebra/resource_budget.hpp>
#include <algebra/simplify.hpp>

#include <functional>
#include <memory>

namespace algebra::detail::elementary {
// ── Context-aware normalization ──────────────────────────────────────────────

// One bottom-up pass of the context rules. Every rule is valid under the
// proved sign facts:
//
//   Pow(sqrt(u), 2) → u              if u ≥ 0 is proved
//   abs(u)          → u              if u ≥ 0 is proved;  → -u if u ≤ 0
//   log(u·v)        → log(u) + log(v)   if u > 0 and v > 0 are proved
//   sqrt(u·v)       → sqrt(u)·sqrt(v)   if u > 0 and v > 0 are proved
//   tan(u)          → sin(u)/cos(u)     definitional (unconditional; the
//                                       cos(u) ≠ 0 guard is carried by the
//                                       original tree's domain)
//
// The log/sqrt-of-product rules apply to the binary Mul form only (deeper
// products are handled by repeated passes after the outermost split).
inline auto context_rules_pass(std::unique_ptr<Expr> node, const EqualityContext& ctx)
    -> std::unique_ptr<Expr> {
    using E = Expr;
    auto one = [](std::unique_ptr<E> a) {
        std::vector<std::unique_ptr<E>> v;
        v.push_back(std::move(a));
        return v;
    };

    std::function<void(std::unique_ptr<E>&)> rec = [&](std::unique_ptr<E>& n) {
        if (n->lhs) rec(n->lhs);
        if (n->rhs) rec(n->rhs);
        for (auto& a : n->args) rec(a);

        if (n->op == E::Op::Apply && n->args.size() == 1) {
            const auto& arg = *n->args[0];
            if (n->name == "tan") {
                n = E::div(E::apply("sin", one(arg.clone())),
                           E::apply("cos", one(arg.clone())));
                return;
            }
            if (auto argq = domain::to_exact(arg)) {
                if (n->name == "abs") {
                    if (prove_nonnegative(**argq, ctx)) { n = arg.clone(); return; }
                    if (prove_nonpositive(**argq, ctx)) {
                        n = E::neg(arg.clone());
                        return;
                    }
                } else if (n->name == "log" || n->name == "sqrt") {
                    if (arg.op == E::Op::Mul) {
                        auto lq = domain::to_exact(*arg.lhs);
                        auto rq = domain::to_exact(*arg.rhs);
                        if (lq && rq
                            && prove_positive(**lq, ctx)
                            && prove_positive(**rq, ctx)) {
                            auto fl = E::apply(n->name, one(arg.lhs->clone()));
                            auto fr = E::apply(n->name, one(arg.rhs->clone()));
                            n = (n->name == "log") ? E::add(std::move(fl), std::move(fr))
                                                   : E::mul(std::move(fl), std::move(fr));
                            return;
                        }
                    }
                }
            }
        } else if (n->op == E::Op::Pow
                   && n->rhs && n->rhs->op == E::Op::Number
                   && n->rhs->num == NumValue{std::int64_t{2}}
                   && n->lhs && n->lhs->op == E::Op::Apply
                   && n->lhs->name == "sqrt" && n->lhs->args.size() == 1) {
            auto uq = domain::to_exact(*n->lhs->args[0]);
            if (uq && prove_nonnegative(**uq, ctx))
                n = n->lhs->args[0]->clone();
        }
    };

    rec(node);
    return node;
}

// Bounded fixed point: context-free simplify + context rules, repeated until
// the canonical sort key stops changing or the budgets are exhausted.
// `fixed_point` is false when a budget stopped the loop early — the result
// is then an INCOMPLETE reduction, not a normal form (the tier must not
// claim a complete one).
struct NormalizeResult {
    std::unique_ptr<Expr> tree;
    bool fixed_point = false;
};

[[nodiscard]] inline auto elementary_normalize(
        std::unique_ptr<Expr> e, const EqualityContext& ctx,
        equality::ResourceBudget& budget) -> NormalizeResult {
    using E = Expr;
    std::function<int(const E&)> node_count =
        [&](const E& n) -> int {
        int c = 1;
        if (n.lhs) c += node_count(*n.lhs);
        if (n.rhs) c += node_count(*n.rhs);
        for (const auto& a : n.args) c += node_count(*a);
        return c;
    };
    auto current = std::move(e);
    for (int step = 0; step < budget.max_rewrite_steps; ++step) {
        if (!budget.admit_rewrite_step()) break;
        const std::string before = canonicalize::sort_key(*current);
        current = algebra::simplify(std::move(current));
        current = context_rules_pass(std::move(current), ctx);
        if (!budget.admit_ast_nodes(node_count(*current))) break;
        if (canonicalize::sort_key(*current) == before)
            return NormalizeResult{std::move(current), true};
    }
    // Steps exhausted (or a zero-step budget) without a stable key.
    budget.note_stop(equality::BudgetStop::RewriteSteps);
    return NormalizeResult{std::move(current), false};
}
}  // namespace algebra::detail::elementary
