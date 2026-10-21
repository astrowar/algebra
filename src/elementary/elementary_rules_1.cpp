// ── Definitions for <algebra/elementary_rules.hpp> (compiled once, not per TU)────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/elementary/elementary_rules.hpp>

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace algebra::detail::elementary {

auto context_rules_pass(UExpr node, const EqualityContext& ctx,
                        std::vector<std::string>* rule_log )
    -> UExpr {
    using E = Expr;
    auto one = [](UExpr a) {
        std::vector<UExpr> v;
        v.push_back(std::move(a));
        return v;
    };
    auto log_rule = [rule_log](const std::string& entry) {
        if (rule_log) rule_log->push_back(std::move(entry));
    };

    std::function<void(UExpr&)> rec = [&](UExpr& n) {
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
}  // namespace algebra::detail::elementary
