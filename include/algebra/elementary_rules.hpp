#pragma once
// ── Equality engine — context-aware normalization (§4d, Phase 5, internal) ──
// context_rules_pass (sign-justified abs/log/sqrt/tan rules) and
// elementary_normalize (bounded fixed point: simplify + context rules).
// Split out of elementary.hpp.
#include <algebra/canonicalize.hpp>
#include <algebra/domain_coerce.hpp>
#include <algebra/elementary_trig.hpp>
#include <algebra/equality_types.hpp>
#include <algebra/elementary_sign.hpp>
#include <algebra/expr.hpp>
#include <algebra/resource_budget.hpp>
#include <algebra/simplify.hpp>

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace algebra::detail::elementary {
// ── Context-aware normalization ──────────────────────────────────────────────

// One bottom-up pass of the context rules. Every rule is valid under the
// proved sign facts:
//
//   Pow(sqrt(u), 2) → u              if u ≥ 0 is proved
//   abs(u)          → u              if u ≥ 0 is proved;  → -u if u ≤ 0
//   log(u·v)        → log(u) + log(v)   if u > 0 and v > 0 are proved
//   sqrt(u·v)       → sqrt(u)·sqrt(v)   if u > 0 and v > 0 are proved
//   sqrt(a/b)       → sqrt(a)/sqrt(b)   if a ≥ 0 proved and b > 0 proved
//                    (covers sqrt(1/u) → 1/sqrt(u); sqrt(1) folds in the
//                    follow-up context-free simplify)
//   log(a/b)        → log(a) - log(b)   if a > 0 and b > 0 are proved
//   tan(u)          → sin(u)/cos(u)     definitional (unconditional; the
//                                       cos(u) ≠ 0 guard is carried by the
//                                       original tree's domain)
//   1 + (sin u/cos u)² → 1/cos u², a/(1/c) → a·c,
//   2·sin u·cos u → sin 2u, (a/b)·b^k → a·b^(k-1)
//                                       unconditional trig identities
//                                       (elementary_trig.hpp)
//
// The log/sqrt-of-product and log/sqrt-of-quotient rules apply to the
// binary Mul/Div forms only (deeper forms are handled by repeated passes
// after the outermost split). Each rewrite replaces the sqrt/log argument,
// so no rewritten node re-matches its own rule — passes terminate.
// `rule_log` (optional) collects a named entry for every rule that fires,
// so a proof trace can replay the exact rewrite sequence (Phase 6C).
inline auto context_rules_pass(std::unique_ptr<Expr> node, const EqualityContext& ctx,
                               std::vector<std::string>* rule_log = nullptr)
    -> std::unique_ptr<Expr> {
    using E = Expr;
    auto one = [](std::unique_ptr<E> a) {
        std::vector<std::unique_ptr<E>> v;
        v.push_back(std::move(a));
        return v;
    };
    auto log_rule = [rule_log](const std::string& entry) {
        if (rule_log) rule_log->push_back(std::move(entry));
    };

    std::function<void(std::unique_ptr<E>&)> rec = [&](std::unique_ptr<E>& n) {
        if (n->lhs) rec(n->lhs);
        if (n->rhs) rec(n->rhs);
        for (auto& a : n->args) rec(a);

        if (n->op == E::Op::Apply && n->args.size() == 1) {
            const auto& arg = *n->args[0];
            if (n->name == "tan") {
                log_rule("tan(" + arg.print() + ") -> sin(" + arg.print() + ")/cos("
                         + arg.print() + ") [definitional]");
                n = E::div(E::apply("sin", one(arg.clone())),
                           E::apply("cos", one(arg.clone())));
                return;
            }
            if (auto argq = domain::to_exact(arg)) {
                if (n->name == "abs") {
                    if (prove_nonnegative(**argq, ctx)) {
                        log_rule("abs(" + arg.print() + ") -> " + arg.print()
                                 + " [side: " + arg.print() + " >= 0 proved]");
                        n = arg.clone();
                        return;
                    }
                    if (prove_nonpositive(**argq, ctx)) {
                        log_rule("abs(" + arg.print() + ") -> -(" + arg.print() + ")"
                                 + " [side: " + arg.print() + " <= 0 proved]");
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
                            log_rule(n->name + "(" + arg.lhs->print() + "*"
                                     + arg.rhs->print() + ") -> " + n->name + "("
                                     + arg.lhs->print() + ") "
                                     + (n->name == "log" ? std::string("+ ") : "* ")
                                     + n->name + "(" + arg.rhs->print()
                                     + ") [side: " + arg.lhs->print() + " > 0, "
                                     + arg.rhs->print() + " > 0 proved]");
                            auto fl = E::apply(n->name, one(arg.lhs->clone()));
                            auto fr = E::apply(n->name, one(arg.rhs->clone()));
                            n = (n->name == "log") ? E::add(std::move(fl), std::move(fr))
                                                   : E::mul(std::move(fl), std::move(fr));
                            return;
                        }
                    } else if (arg.op == E::Op::Div) {
                        auto aq = domain::to_exact(*arg.lhs);
                        auto bq = domain::to_exact(*arg.rhs);
                        // sqrt(a/b): a may be zero (sqrt(0/b) = 0); log(a/b):
                        // both factors must be strictly positive.
                        if (aq && bq
                            && (n->name == "log"
                                ? (prove_positive(**aq, ctx) && prove_positive(**bq, ctx))
                                : (prove_nonnegative(**aq, ctx)
                                   && prove_positive(**bq, ctx)))) {
                            log_rule(n->name + "(" + arg.lhs->print() + "/"
                                     + arg.rhs->print() + ") -> " + n->name + "("
                                     + arg.lhs->print() + ") "
                                     + (n->name == "log" ? std::string("- ") : "/ ")
                                     + n->name + "(" + arg.rhs->print()
                                     + ") [side: " + arg.lhs->print()
                                     + (n->name == "log" ? std::string(" > 0, ")
                                                         : " >= 0, ")
                                     + arg.rhs->print() + " > 0 proved]");
                            auto fl = E::apply(n->name, one(arg.lhs->clone()));
                            auto fr = E::apply(n->name, one(arg.rhs->clone()));
                            n = (n->name == "log") ? E::sub(std::move(fl), std::move(fr))
                                                   : E::div(std::move(fl), std::move(fr));
                            return;
                        }
                    } else if (arg.op == E::Op::Pow
                               && n->name == "sqrt"
                               && arg.rhs && arg.rhs->op == E::Op::Number
                               && arg.rhs->num == NumValue{std::int64_t{2}}) {
                        // sqrt(u^2) → u if u >= 0; → -u if u <= 0
                        auto uq = domain::to_exact(*arg.lhs);
                        if (uq && prove_nonnegative(**uq, ctx)) {
                            log_rule("sqrt(" + arg.lhs->print() + "^2) -> "
                                     + arg.lhs->print()
                                     + " [side: " + arg.lhs->print() + " >= 0 proved]");
                            n = arg.lhs->clone();
                            return;
                        }
                        if (uq && prove_nonpositive(**uq, ctx)) {
                            log_rule("sqrt(" + arg.lhs->print() + "^2) -> -("
                                     + arg.lhs->print() + ")"
                                     + " [side: " + arg.lhs->print() + " <= 0 proved]");
                            n = E::neg(arg.lhs->clone());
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
            if (uq && prove_nonnegative(**uq, ctx)) {
                log_rule("sqrt(" + n->lhs->args[0]->print() + ")^2 -> "
                         + n->lhs->args[0]->print()
                         + " [side: " + n->lhs->args[0]->print() + " >= 0 proved]");
                n = n->lhs->args[0]->clone();
            }
        }

        // Trig identity rules (unconditional — elementary_trig.hpp).
        if (n->op == E::Op::Div) {
            if (trig::reciprocal_div(n, rule_log)) return;
        } else if (n->op == E::Op::Add) {
            if (trig::pythagorean_add(n, rule_log)) return;
        } else if (n->op == E::Op::Mul) {
            bool progress = true;
            while (progress)
                progress = (trig::double_angle(n, rule_log)
                            || trig::cancel(n, rule_log));
            return;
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
        equality::ResourceBudget& budget,
        std::vector<std::string>* rule_log = nullptr) -> NormalizeResult {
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
        current = context_rules_pass(std::move(current), ctx, rule_log);
        if (!budget.admit_ast_nodes(node_count(*current))) break;
        if (canonicalize::sort_key(*current) == before)
            return NormalizeResult{std::move(current), true};
    }
    // Steps exhausted (or a zero-step budget) without a stable key.
    budget.note_stop(equality::BudgetStop::RewriteSteps);
    return NormalizeResult{std::move(current), false};
}
}  // namespace algebra::detail::elementary
