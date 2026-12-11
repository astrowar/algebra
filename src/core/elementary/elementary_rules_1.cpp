// ── Definitions for <algebra/elementary_rules.hpp> (compiled once, not per TU)────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/elementary/elementary_rules.hpp>
#include <algebra/elementary/elementary_sign.hpp>
#include <algebra/domain/domain_coerce.hpp>

#include <functional>
#include <memory>
#include <string>
#include <vector>
#include <algebra/funclib/funclib.hpp>

namespace algebra::detail::elementary {
namespace fl = algebra::funclib;


auto context_rules_pass(UExpr node, const EqualityContext& ctx,
                        std::vector<std::string>* rule_log )
    -> UExpr {
    using E = Expr;
    auto one = [](UExpr a) {
        std::vector<UExpr> v;
        v.push_back(std::move(a));
        return v;
    };
    // Lazy entry: the text PRINTS subexpressions, so building it is the expensive
    // part — and every caller used to pay that even when nobody was listening
    // (rule_log is null on the default path). RB-23's "zero cost when disabled"
    // has to cover ARGUMENTS too, not just the push_back.
    auto log_rule = [rule_log](auto&& make_entry) {
        if (rule_log) rule_log->push_back(make_entry());
    };

    std::function<void(UExpr&)> rec = [&](UExpr& n) {
        if (n->lhs) rec(n->lhs);
        if (n->rhs) rec(n->rhs);
        for (auto& a : n->args()) rec(a);

        if (n->op == E::Op::Apply && n->args().size() == 1) {
            const auto& arg = *n->args()[0];
            if (fl::kind_of(n->sym_id()) == fl::Kind::Tan) {
                log_rule([&] { return std::string("tan(") + arg.print() + ") -> sin(" + arg.print()
                         + ")/cos(" + arg.print() + ") [definitional]"; });
                n = E::div(E::apply(fl::name_of(fl::Kind::Sin), one(arg.clone())),
                           E::apply(fl::name_of(fl::Kind::Cos), one(arg.clone())));
                return;
            }
            if (auto argq = domain::to_exact(arg)) {
                if (fl::is_call(*n, fl::Kind::Abs)) {
                    if (prove_nonnegative(**argq, ctx)) {
                        log_rule([&] { return std::string("abs(") + arg.print() + ") -> " + arg.print()
                                 + " [side: " + arg.print() + " >= 0 proved]"; });
                        n = arg.clone();
                        return;
                    }
                    if (prove_nonpositive(**argq, ctx)) {
                        log_rule([&] { return std::string("abs(") + arg.print() + ") -> -(" + arg.print() + ")"
                                 + " [side: " + arg.print() + " <= 0 proved]"; });
                        n = E::neg(arg.clone());
                        return;
                    }
                } else if (fl::kind_of(n->sym_id()) == fl::Kind::Log || fl::kind_of(n->sym_id()) == fl::Kind::Sqrt) {
                    if (arg.op == E::Op::Mul) {
                        auto lq = domain::to_exact(*arg.lhs);
                        auto rq = domain::to_exact(*arg.rhs);
                        if (lq && rq
                            && prove_positive(**lq, ctx)
                            && prove_positive(**rq, ctx)) {
                            log_rule([&] { return std::string(n->name()) + "(" + arg.lhs->print() + "*"
                                     + arg.rhs->print() + ") -> " + std::string(n->name()) + "(" 
                                     + arg.lhs->print() + ") "
                                     + (fl::kind_of(n->sym_id()) == fl::Kind::Log ? std::string("+ ") : "* ")
                                     + std::string(n->name()) + "(" + arg.rhs->print()
                                     + ") [side: " + arg.lhs->print() + " > 0, "
                                     + arg.rhs->print() + " > 0 proved]"; });
                            auto fl = E::apply(n->name(), one(arg.lhs->clone()));
                            auto fr = E::apply(n->name(), one(arg.rhs->clone()));
                            n = (fl::kind_of(n->sym_id()) == fl::Kind::Log) ? E::add(std::move(fl), std::move(fr))
                                                   : E::mul(std::move(fl), std::move(fr));
                            return;
                        }
                    } else if (arg.op == E::Op::Div) {
                        auto aq = domain::to_exact(*arg.lhs);
                        auto bq = domain::to_exact(*arg.rhs);
                        // sqrt(a/b): a may be zero (sqrt(0/b) = 0); log(a/b):
                        // both factors must be strictly positive.
                        if (aq && bq
                            && (fl::kind_of(n->sym_id()) == fl::Kind::Log
                                ? (prove_positive(**aq, ctx) && prove_positive(**bq, ctx))
                                : (prove_nonnegative(**aq, ctx)
                                   && prove_positive(**bq, ctx)))) {
                            log_rule([&] { return std::string(n->name()) + "(" + arg.lhs->print() + "/"
                                     + arg.rhs->print() + ") -> " + std::string(n->name()) + "(" 
                                     + arg.lhs->print() + ") "
                                     + (fl::kind_of(n->sym_id()) == fl::Kind::Log ? std::string("- ") : "/ ")
                                     + std::string(n->name()) + "(" + arg.rhs->print()
                                     + ") [side: " + arg.lhs->print()
                                     + (fl::kind_of(n->sym_id()) == fl::Kind::Log ? std::string(" > 0, ")
                                                         : " >= 0, ")
                                     + arg.rhs->print() + " > 0 proved]"; });
                            auto fl = E::apply(n->name(), one(arg.lhs->clone()));
                            auto fr = E::apply(n->name(), one(arg.rhs->clone()));
                            n = (fl::kind_of(n->sym_id()) == fl::Kind::Log) ? E::sub(std::move(fl), std::move(fr))
                                                   : E::div(std::move(fl), std::move(fr));
                            return;
                        }
                    } else if (arg.op == E::Op::Pow && fl::kind_of(n->sym_id()) == fl::Kind::Log
                               && arg.rhs && arg.rhs->op == E::Op::Number) {
                        // log(u^k) → k·log(u)   (u > 0 proved; k an int ≥ 1)
                        auto uq = domain::to_exact(*arg.lhs);
                        if (uq && prove_positive(**uq, ctx)) {
                            auto ki = arg.rhs->num().as_int();
                            if (ki && *ki >= 1) {
                                log_rule([&] { return std::string("log(") + arg.lhs->print() + "^"
                                         + std::to_string(*ki) + ") -> "
                                         + std::to_string(*ki) + "*log("
                                         + arg.lhs->print() + ")"
                                         + " [side: " + arg.lhs->print()
                                         + " > 0 proved]"; });
                                std::vector<UExpr> la;
                                la.push_back(arg.lhs->clone());
                                n = E::mul(E::number(NumValue{*ki}),
                                           E::apply(fl::name_of(fl::Kind::Log), std::move(la)));
                                return;
                            }
                        }
                    } else if (arg.op == E::Op::Pow
                               && fl::kind_of(n->sym_id()) == fl::Kind::Sqrt
                               && arg.rhs && arg.rhs->op == E::Op::Number
                               && arg.rhs->num() == NumValue{std::int64_t{2}}) {
                        // sqrt(u^2) → u if u >= 0; → -u if u <= 0
                        auto uq = domain::to_exact(*arg.lhs);
                        if (uq && prove_nonnegative(**uq, ctx)) {
                            log_rule([&] { return std::string("sqrt(") + arg.lhs->print() + "^2) -> "
                                     + arg.lhs->print()
                                     + " [side: " + arg.lhs->print() + " >= 0 proved]"; });
                            n = arg.lhs->clone();
                            return;
                        }
                        if (uq && prove_nonpositive(**uq, ctx)) {
                            log_rule([&] { return std::string("sqrt(") + arg.lhs->print() + "^2) -> -("
                                     + arg.lhs->print() + ")"
                                     + " [side: " + arg.lhs->print() + " <= 0 proved]"; });
                            n = E::neg(arg.lhs->clone());
                            return;
                        }
                    } else if (arg.op == E::Op::Add && fl::kind_of(n->sym_id()) == fl::Kind::Sqrt) {
                        // Perfect-square trinomial u² ± 2uv + v² (v numeric,
                        // any term order): sqrt → u + v (→ -(u + v)) when
                        // the sign of u + v is proved.
                        std::vector<const Expr*> terms;
                        std::function<void(const Expr&)> flat =
                            [&](const Expr& t) {
                                if (t.op == E::Op::Add) {
                                    flat(*t.lhs);
                                    flat(*t.rhs);
                                } else {
                                    terms.push_back(&t);
                                }
                            };
                        flat(arg);
                        if (terms.size() == 3) {
                            const Expr* u2 = nullptr;
                            for (auto t : terms)
                                if (t->op == E::Op::Pow && t->rhs->op == E::Op::Number
                                    && t->rhs->num() == NumValue{std::int64_t{2}}
                                    && t->lhs->op != E::Op::Number)
                                    u2 = t;
                            if (u2) {
                                const Expr& u = *u2->lhs;
                                for (auto t : terms) {
                                    if (t == u2) continue;
                                    // Cross term ±2·v·u (v numeric).
                                    const Expr* core = t;
                                    if (core->op == E::Op::Neg && core->lhs)
                                        core = core->lhs.get();
                                    const Expr* cv   = nullptr;
                                    const Expr* rest = nullptr;
                                    if (core->op == E::Op::Mul) {
                                        if (core->lhs->op == E::Op::Number) {
                                            cv   = core->lhs.get();
                                            rest = core->rhs.get();
                                        } else if (core->rhs->op == E::Op::Number) {
                                            cv   = core->rhs.get();
                                            rest = core->lhs.get();
                                        }
                                    }
                                    if (!cv || !structurally_equal(*rest, u))
                                        continue;
                                    auto vi = (cv->num() / NumValue{std::int64_t{2}}).as_int();
                                    if (!vi) continue;  // v must be integral
                                    const Expr* sq = nullptr;
                                    for (auto t2 : terms)
                                        if (t2 != u2 && t2 != t) sq = t2;
                                    if (!sq) continue;
                                    auto sqv = domain::try_eval(*sq, {});
                                    if (!sqv || *sqv != NumValue{*vi} * NumValue{*vi})
                                        continue;
                                    UExpr vt = *vi >= 0 ? E::number(NumValue{*vi})
                                                        : E::neg(E::number(NumValue{-*vi}));
                                    UExpr target = E::add(u.clone(), std::move(vt));
                                    if (prove_nonnegative(*target, ctx)) {
                                        log_rule([&] { return std::string("sqrt(") + arg.print() + ") -> "
                                                 + target->print()
                                                 + " [side: " + target->print()
                                                 + " >= 0 proved]"; });
                                        n = std::move(target);
                                        return;
                                    }
                                    if (prove_nonpositive(*target, ctx)) {
                                        log_rule([&] { return std::string("sqrt(") + arg.print() + ") -> -("
                                                 + target->print() + ")"
                                                 + " [side: " + target->print()
                                                 + " <= 0 proved]"; });
                                        n = E::neg(std::move(target));
                                        return;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        } else if (n->op == E::Op::Pow
                   && n->rhs && n->rhs->op == E::Op::Number
                   && n->rhs->num() == NumValue{std::int64_t{2}}
                   && n->lhs && n->lhs->op == E::Op::Apply
                   && fl::kind_of(n->lhs->sym_id()) == fl::Kind::Sqrt && n->lhs->args().size() == 1) {
            auto uq = domain::to_exact(*n->lhs->args()[0]);
            if (uq && prove_nonnegative(**uq, ctx)) {
                log_rule([&] { return std::string("sqrt(") + n->lhs->args()[0]->print() + ")^2 -> "
                         + n->lhs->args()[0]->print()
                         + " [side: " + n->lhs->args()[0]->print() + " >= 0 proved]"; });
                n = n->lhs->args()[0]->clone();
            }
        }

        // sqrt(u)·sqrt(u) → u when u ≥ 0 is proved. (The equal-argument form
        // only: unequal arguments keep the product so no sign information is
        // lost by rewriting.)
        if (n->op == E::Op::Mul
            && n->lhs->op == E::Op::Apply && fl::kind_of(n->lhs->sym_id()) == fl::Kind::Sqrt
            && n->lhs->args().size() == 1
            && n->rhs->op == E::Op::Apply && fl::kind_of(n->rhs->sym_id()) == fl::Kind::Sqrt
            && n->rhs->args().size() == 1
            && structurally_equal(*n->lhs->args()[0], *n->rhs->args()[0])) {
            if (auto uq = domain::to_exact(*n->lhs->args()[0])) {
                if (prove_nonnegative(**uq, ctx)) {
                    auto p = (*uq)->print();
                    log_rule([&] { return std::string("sqrt(") + p + ")*sqrt(" + p + ") -> " + p
                             + " [side: " + p + " >= 0 proved]"; });
                    n = std::move(*uq);
                    return;
                }
            }
        }

        // Trig identity rules (unconditional — elementary_trig.hpp).
        if (n->op == E::Op::Div) {
            if (trig::reciprocal_div(n, rule_log)) return;
        } else if (n->op == E::Op::Add) {
            if (trig::pythagorean_add(n, rule_log)) return;
            // log(a) − log(b) → log(a/b)   (a > 0 and b > 0 proved; the
            // Add form is what the context-free pass leaves behind).
            {
                std::vector<const Expr*> terms;
                std::function<void(const Expr&)> flat = [&](const Expr& t) {
                    if (t.op == E::Op::Add && t.lhs && t.rhs) {
                        flat(*t.lhs);
                        flat(*t.rhs);
                    } else {
                        terms.push_back(&t);
                    }
                };
                flat(*n);
                auto side = [](const Expr& t, bool& neg, const Expr** a) -> bool {
                    neg = false;
                    const Expr* p = &t;
                    if (p->op == E::Op::Neg && p->lhs) { neg = true; p = p->lhs.get(); }
                    if (p->op != E::Op::Apply || fl::kind_of(p->sym_id()) != fl::Kind::Log || p->args().size() != 1)
                        return false;
                    *a = p->args()[0].get();
                    return true;
                };
                if (terms.size() == 2) {
                    bool n1 = false, n2 = false;
                    const Expr* a1 = nullptr;
                    const Expr* a2 = nullptr;
                    if (side(*terms[0], n1, &a1) && side(*terms[1], n2, &a2)
                        && n1 != n2) {
                        const Expr* pos  = n1 ? a2 : a1;
                        const Expr* negd = n1 ? a1 : a2;
                        auto pq = domain::to_exact(*pos);
                        auto nq = domain::to_exact(*negd);
                        if (pq && nq && prove_positive(**pq, ctx)
                            && prove_positive(**nq, ctx)) {
                            log_rule([&] { return std::string("log(") + pos->print() + ") - log("
                                     + negd->print() + ") -> log(" + pos->print()
                                     + "/" + negd->print() + ")"
                                     + " [side: " + pos->print() + " > 0, "
                                     + negd->print() + " > 0 proved]"; });
                            std::vector<UExpr> a;
                            a.push_back(E::div(pos->clone(), negd->clone()));
                            n = E::apply(fl::name_of(fl::Kind::Log), std::move(a));
                            return;
                        }
                    }
                }
            }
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
