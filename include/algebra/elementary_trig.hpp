#pragma once
// ── Equality engine — trig identity rules (§4d, Phase 5, internal) ──────────
// Unconditional trig rewrites used by context_rules_pass
// (elementary_rules.hpp). Unlike the abs/log/sqrt context rules, these need
// no sign proof: each is an identity valid on the original tree's domain —
// the guards (cos(u) ≠ 0, b ≠ 0) are already carried by the original tree
// and are discharged by the tier's domain step, never by the rule:
//
//   1 + (sin(u)/cos(u))²  → 1/cos(u)²       [Pythagorean: sin² + cos² = 1]
//   a/(1/c)               → a·c             [reciprocal division]
//   2·sin(u)·cos(u)       → sin(2u)          [double angle]
//   (a/b)·b^k            → a·b^(k-1)        [cancellation, k an int ≥ 1]
//
// Each rewrite strictly shrinks the tree (removes a Div/Add/Pow node), so the
// bounded fixed point of elementary_normalize terminates. `log` (optional)
// collects one named entry per firing rule so a proof trace can replay the
// exact rewrite sequence (Phase 6C).
#include <algebra/expr.hpp>
#include <algebra/matching.hpp>

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace algebra::detail::trig {

// Flatten nested Mul nodes into a leaf-factor list.
inline auto collect_factors(const Expr& n, std::vector<const Expr*>& out) -> void {
    if (n.op == Expr::Op::Mul && n.lhs && n.rhs) {
        collect_factors(*n.lhs, out);
        collect_factors(*n.rhs, out);
    } else {
        out.push_back(&n);
    }
}

// Rebuild a (left-nested) Mul from a factor list; empty list → 1.
inline auto build_mul(std::vector<std::unique_ptr<Expr>> factors) -> std::unique_ptr<Expr> {
    using E = Expr;
    if (factors.empty()) return E::number(NumValue{std::int64_t{1}});
    auto acc = std::move(factors.front());
    for (size_t i = 1; i < factors.size(); ++i)
        acc = E::mul(std::move(acc), std::move(factors[i]));
    return acc;
}

// 1 + (sin(u)/cos(u))² → 1/cos(u)²   [Pythagorean; both operand orders]
inline auto pythagorean_add(std::unique_ptr<Expr>& n,
                            std::vector<std::string>* log) -> bool {
    using E = Expr;
    if (n->op != E::Op::Add || !n->lhs || !n->rhs) return false;
    const auto is_one = [](const E& e) {
        return e.op == E::Op::Number && e.num == NumValue{std::int64_t{1}};
    };
    const E* pow2 = nullptr;
    if (is_one(*n->lhs) && n->rhs->op == E::Op::Pow) pow2 = n->rhs.get();
    else if (is_one(*n->rhs) && n->lhs->op == E::Op::Pow) pow2 = n->lhs.get();
    if (!pow2 || !pow2->lhs || !pow2->rhs || pow2->rhs->op != E::Op::Number
        || pow2->rhs->num != NumValue{std::int64_t{2}}) return false;
    const E& base = *pow2->lhs;
    if (base.op != E::Op::Div || !base.lhs || !base.rhs) return false;
    if (base.lhs->op != E::Op::Apply || base.lhs->name != "sin"
        || base.lhs->args.size() != 1) return false;
    if (base.rhs->op != E::Op::Apply || base.rhs->name != "cos"
        || base.rhs->args.size() != 1) return false;
    if (!structurally_equal(*base.lhs->args[0], *base.rhs->args[0])) return false;
    if (log)
        log->push_back("1 + (sin(" + base.lhs->args[0]->print() + ")/cos("
                       + base.lhs->args[0]->print()
                       + "))^2 -> 1/cos(" + base.lhs->args[0]->print()
                       + ")^2 [Pythagorean]");
    std::vector<std::unique_ptr<E>> a;
    a.push_back(base.rhs->args[0]->clone());
    n = E::div(E::number(NumValue{std::int64_t{1}}),
               E::pow(E::apply("cos", std::move(a)),
                      E::number(NumValue{std::int64_t{2}})));
    return true;
}

// a/(1/c) → a·c   [reciprocal division]
inline auto reciprocal_div(std::unique_ptr<Expr>& n,
                           std::vector<std::string>* log) -> bool {
    using E = Expr;
    if (n->op != E::Op::Div || !n->lhs || !n->rhs) return false;
    if (n->rhs->op != E::Op::Div || !n->rhs->lhs || !n->rhs->rhs) return false;
    if (n->rhs->lhs->op != E::Op::Number
        || n->rhs->lhs->num != NumValue{std::int64_t{1}}) return false;
    const std::string a = n->lhs->print();
    const std::string c = n->rhs->rhs->print();
    if (log) log->push_back(a + " / (1/" + c + ") -> " + a + " * " + c
                       + " [reciprocal division]");
    n = E::mul(std::move(n->lhs), std::move(n->rhs->rhs));
    return true;
}

// 2·sin(u)·cos(u) → sin(2u)   [double angle; factor order irrelevant]
inline auto double_angle(std::unique_ptr<Expr>& n,
                         std::vector<std::string>* log) -> bool {
    using E = Expr;
    if (n->op != E::Op::Mul) return false;
    std::vector<const E*> factors;
    collect_factors(*n, factors);
    const E* two = nullptr;
    const E* u = nullptr;
    const E* v = nullptr;
    for (const E* f : factors) {
        if (f->op == E::Op::Number) {
            if (f->num == NumValue{std::int64_t{1}}) continue;
            if (f->num == NumValue{std::int64_t{2}} && !two) { two = f; continue; }
            return false;
        }
        if (f->op == E::Op::Apply && f->args.size() == 1) {
            if (f->name == "sin" && !u) { u = f->args[0].get(); continue; }
            if (f->name == "cos" && !v) { v = f->args[0].get(); continue; }
        }
        return false;
    }
    if (!two || !u || !v || !structurally_equal(*u, *v)) return false;
    if (log)
        log->push_back("2*sin(" + u->print() + ")*cos(" + v->print()
                       + ") -> sin(2*" + u->print() + ") [double angle]");
    std::vector<std::unique_ptr<E>> a;
    a.push_back(E::mul(E::number(NumValue{std::int64_t{2}}), u->clone()));
    n = E::apply("sin", std::move(a));
    return true;
}

// (a/b)·b^k → a·b^(k-1)   [cancellation; k an int ≥ 1; one Div factor only]
inline auto cancel(std::unique_ptr<Expr>& n, std::vector<std::string>* log) -> bool {
    using E = Expr;
    if (n->op != E::Op::Mul) return false;
    std::vector<const E*> factors;
    collect_factors(*n, factors);
    const E* divf = nullptr;
    for (const E* f : factors) {
        if (f->op == E::Op::Div && f->lhs && f->rhs
            && !(f->rhs->op == E::Op::Number && f->rhs->num == NumValue{std::int64_t{1}})) {
            if (divf) return false;  // more than one Div factor — out of scope
            divf = f;
        }
    }
    if (!divf) return false;
    const E* matched = nullptr;
    std::int64_t k = 0;
    for (const E* f : factors) {
        if (f == divf) continue;
        if (structurally_equal(*f, *divf->rhs)) { matched = f; k = 1; break; }
        if (f->op == E::Op::Pow && f->lhs && f->rhs
            && structurally_equal(*f->lhs, *divf->rhs)
            && f->rhs->op == E::Op::Number) {
            if (const auto ke = f->rhs->num.as_int(); ke && *ke >= 1) {
                matched = f;
                k = *ke;
                break;
            }
        }
    }
    if (!matched) return false;
    if (log)
        log->push_back("(a/b)*b^k -> a*b^(k-1) [cancellation]: "
                       + divf->lhs->print() + "/" + divf->rhs->print() + " * "
                       + matched->print());
    std::vector<std::unique_ptr<E>> out;
    for (const E* f : factors) {
        if (f == divf) {
            if (!(divf->lhs->op == E::Op::Number
                 && divf->lhs->num == NumValue{std::int64_t{1}}))
                out.push_back(divf->lhs->clone());
            continue;
        }
        if (f == matched) {
            if (k >= 2)
                out.push_back(E::pow(divf->rhs->clone(),
                                     E::number(NumValue{k - 1})));
            continue;
        }
        out.push_back(f->clone());
    }
    n = build_mul(std::move(out));
    return true;
}

}  // namespace algebra::detail::trig
