// ── Definitions for <algebra/elementary_trig.hpp> (compiled once, not per TU)─────────
// The header keeps the types, the constants and the declarations; the
// bodies below are verbatim: only the leading inline keyword and the
// parameter defaults (the declaration owns them) were dropped.
#include <algebra/elementary/elementary_trig.hpp>
#include "core/expr/expr_shape.hpp"

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include <algebra/funclib/funclib.hpp>

namespace algebra::detail::trig {
namespace fl = algebra::funclib;


auto collect_factors(const Expr& n, std::vector<const Expr*>& out) -> void {
    if (n.op == Expr::Op::Mul && n.lhs && n.rhs) {
        collect_factors(*n.lhs, out);
        collect_factors(*n.rhs, out);
    } else {
        out.push_back(&n);
    }
}

auto build_mul(std::vector<UExpr> factors) -> UExpr {
    using E = Expr;
    if (factors.empty()) return E::number(NumValue{std::int64_t{1}});
    auto acc = std::move(factors.front());
    for (size_t i = 1; i < factors.size(); ++i)
        acc = E::mul(std::move(acc), std::move(factors[i]));
    return acc;
}

auto pythagorean_add(UExpr& n,
                     std::vector<std::string>* log) -> bool {
    using E = Expr;
    if (n->op != E::Op::Add || !n->lhs || !n->rhs) return false;
    const auto is_one = [](const E& e) {
        return e.op == E::Op::Number && e.num() == NumValue{std::int64_t{1}};
    };
    const E* pow2 = nullptr;
    if (is_one(*n->lhs) && n->rhs->op == E::Op::Pow) pow2 = n->rhs.get();
    else if (is_one(*n->rhs) && n->lhs->op == E::Op::Pow) pow2 = n->lhs.get();
    if (!pow2 || !pow2->lhs || !pow2->rhs || pow2->rhs->op != E::Op::Number
        || pow2->rhs->num() != NumValue{std::int64_t{2}}) return false;
    const E& base = *pow2->lhs;
    if (base.op != E::Op::Div || !base.lhs || !base.rhs) return false;
    if (base.lhs->op != E::Op::Apply || fl::kind_of(base.lhs->sym_id()) != fl::Kind::Sin
        || base.lhs->args().size() != 1) return false;
    if (base.rhs->op != E::Op::Apply || fl::kind_of(base.rhs->sym_id()) != fl::Kind::Cos
        || base.rhs->args().size() != 1) return false;
    if (!structurally_equal(*base.lhs->args()[0], *base.rhs->args()[0])) return false;
    if (log)
        log->push_back("1 + (sin(" + base.lhs->args()[0]->print() + ")/cos("
                       + base.lhs->args()[0]->print()
                       + "))^2 -> 1/cos(" + base.lhs->args()[0]->print()
                       + ")^2 [Pythagorean]");
    std::vector<UExpr> a;
    a.push_back(base.rhs->args()[0]->clone());
    n = E::div(E::number(NumValue{std::int64_t{1}}),
               E::pow(E::apply(fl::name_of(fl::Kind::Cos), std::move(a)),
                      E::number(NumValue{std::int64_t{2}})));
    return true;
}

auto reciprocal_div(UExpr& n,
                    std::vector<std::string>* log) -> bool {
    using E = Expr;
    if (n->op != E::Op::Div || !n->lhs || !n->rhs) return false;
    if (n->rhs->op != E::Op::Div || !n->rhs->lhs || !n->rhs->rhs) return false;
    if (n->rhs->lhs->op != E::Op::Number
        || n->rhs->lhs->num() != NumValue{std::int64_t{1}}) return false;
    const std::string a = n->lhs->print();
    const std::string c = n->rhs->rhs->print();
    if (log) log->push_back(a + " / (1/" + c + ") -> " + a + " * " + c
                       + " [reciprocal division]");
    n = E::mul(std::move(n->lhs), std::move(n->rhs->rhs));
    return true;
}

auto double_angle(UExpr& n,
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
            if (f->num() == NumValue{std::int64_t{1}}) continue;
            if (f->num() == NumValue{std::int64_t{2}} && !two) { two = f; continue; }
            return false;
        }
        if (f->op == E::Op::Apply && f->args().size() == 1) {
            if (fl::kind_of(f->sym_id()) == fl::Kind::Sin && !u) { u = f->args()[0].get(); continue; }
            if (fl::kind_of(f->sym_id()) == fl::Kind::Cos && !v) { v = f->args()[0].get(); continue; }
        }
        return false;
    }
    if (!two || !u || !v || !structurally_equal(*u, *v)) return false;
    if (log)
        log->push_back("2*sin(" + u->print() + ")*cos(" + v->print()
                       + ") -> sin(2*" + u->print() + ") [double angle]");
    std::vector<UExpr> a;
    a.push_back(E::mul(E::number(NumValue{std::int64_t{2}}), u->clone()));
    n = E::apply(fl::name_of(fl::Kind::Sin), std::move(a));
    return true;
}

auto cancel(UExpr& n, std::vector<std::string>* log) -> bool {
    using E = Expr;
    if (n->op != E::Op::Mul) return false;
    std::vector<const E*> factors;
    collect_factors(*n, factors);
    const E* divf = nullptr;
    for (const E* f : factors) {
        if (f->op == E::Op::Div && f->lhs && f->rhs
            && !(f->rhs->op == E::Op::Number && f->rhs->num() == NumValue{std::int64_t{1}})) {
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
            if (const auto ke = f->rhs->num().as_int(); ke && *ke >= 1) {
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
    std::vector<UExpr> out;
    for (const E* f : factors) {
        if (f == divf) {
            if (!(divf->lhs->op == E::Op::Number
                 && divf->lhs->num() == NumValue{std::int64_t{1}}))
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

namespace {

// 1 + tan(u)² (both term orders) → extract u.
auto one_plus_tan_sq(const Expr& n, const Expr** u) -> bool {
    using E = Expr;
    if (n.op != E::Op::Add || !n.lhs || !n.rhs) return false;
    auto is_one = [](const E& e) {
        return e.op == E::Op::Number && e.num() == NumValue{std::int64_t{1}};
    };
    const E* pow_side = nullptr;
    if (is_one(*n.lhs) && n.rhs->op == E::Op::Pow) pow_side = n.rhs.get();
    else if (is_one(*n.rhs) && n.lhs->op == E::Op::Pow) pow_side = n.lhs.get();
    if (!pow_side || !pow_side->lhs || !pow_side->rhs
        || pow_side->rhs->op != E::Op::Number
        || pow_side->rhs->num() != NumValue{std::int64_t{2}})
        return false;
    if (pow_side->lhs->op != E::Op::Apply || fl::kind_of(pow_side->lhs->sym_id()) != fl::Kind::Tan
        || pow_side->lhs->args().size() != 1)
        return false;
    *u = pow_side->lhs->args()[0].get();
    return true;
}

}  // namespace

auto half_double_angle(UExpr& n,
                      std::vector<std::string>* log) -> bool {
    using E = Expr;
    if (n->op != E::Op::Mul) return false;
    std::vector<const E*> factors;
    collect_factors(*n, factors);
    const E* u = nullptr;
    const E* v = nullptr;
    for (const E* f : factors) {
        if (f->op == E::Op::Number) return false;  // explicit coefficient: out of scope
        if (f->op == E::Op::Apply && f->args().size() == 1) {
            if (fl::kind_of(f->sym_id()) == fl::Kind::Sin && !u) { u = f->args()[0].get(); continue; }
            if (fl::kind_of(f->sym_id()) == fl::Kind::Cos && !v) { v = f->args()[0].get(); continue; }
        }
        return false;
    }
    if (!u || !v || !structurally_equal(*u, *v)) return false;
    if (log)
        log->push_back("sin(" + u->print() + ")*cos(" + v->print()
                       + ") -> sin(2*" + u->print() + ")/2 [double angle]");
    std::vector<UExpr> a;
    a.push_back(E::mul(E::number(NumValue{std::int64_t{2}}), u->clone()));
    n = E::div(E::apply(fl::name_of(fl::Kind::Sin), std::move(a)), E::number(NumValue{std::int64_t{2}}));
    return true;
}

auto tan_cos_cancel(UExpr& n,
                   std::vector<std::string>* log) -> bool {
    using E = Expr;
    if (n->op != E::Op::Mul) return false;
    std::vector<const E*> factors;
    collect_factors(*n, factors);
    // The pair match is commutativity-aware (arbitrary interleaved factors,
    // any order) and sees through a Neg wrap: the parser nests a
    // parenthesized sub-product under the sign (-(tan(u)·a)·cos(u): tan
    // lives inside the Neg group, cos is a plain factor). `owner` is the
    // top-level factor containing the Apply node; `negated` says whether it
    // sits behind a Neg.
    struct V { const E* node; const E* owner; bool negated; };
    std::vector<V> vis;
    for (const E* f : factors) {
        const E* g = f;
        bool neg = false;
        if (f->op == E::Op::Neg && f->lhs) { neg = true; g = f->lhs.get(); }
        if (g->op == E::Op::Apply && g->args().size() == 1) {
            vis.push_back(V{g, f, neg});
        } else if (g->op == E::Op::Mul && g->lhs && g->rhs) {
            std::vector<const E*> sub;
            collect_factors(*g, sub);
            for (const E* h : sub) vis.push_back(V{h, f, neg});
        }
    }
    const V* tv = nullptr;
    const V* cv = nullptr;
    for (const V& v : vis) {
        if (detail::expr::as_apply(*v.node, fl::name_of(fl::Kind::Tan))) { if (tv) return false; tv = &v; continue; }
        if (detail::expr::as_apply(*v.node, fl::name_of(fl::Kind::Cos))) { if (cv) return false; cv = &v; continue; }
    }
    if (!tv || !cv) return false;
    const E* tu = tv->node->args()[0].get();
    const E* cu = cv->node->args()[0].get();
    if (!structurally_equal(*tu, *cu)) return false;

    const std::string src = n->print();
    auto make_sin = [&] {
        std::vector<UExpr> a;
        a.push_back(tu->clone());
        return E::apply(fl::name_of(fl::Kind::Sin), std::move(a));
    };
    auto interior = [](const E& g) {
        std::vector<const E*> sub;
        collect_factors(g, sub);
        return sub;
    };
    // Sign bookkeeping for the two-owner case (two separate groups). If
    // both pair members sit in the SAME group, that group's own sign simply
    // stays in place (the pair itself is sign-neutral).
    const bool same_owner = (tv->owner == cv->owner);
    bool cos_remainder = false;
    if (!same_owner && cv->negated) {
        for (const E* h : interior(*cv->owner->lhs))
            if (h != cv->node) { cos_remainder = true; break; }
    }
    const bool tan_keep_neg = !same_owner && tv->negated && !cv->negated;
    const bool sign_moves   = !same_owner && !tv->negated && cv->negated
                              && !cos_remainder;
    const bool cos_keep_neg = !same_owner && cv->negated && !tv->negated
                              && cos_remainder;
    std::vector<UExpr> out;
    for (const E* f : factors) {
        const bool tan_side = (f == tv->owner);
        const bool cos_side = (f == cv->owner);
        if (!tan_side && !cos_side) { out.push_back(f->clone()); continue; }
        if (tan_side && cos_side) {
            // Pair inside one Neg-wrapped group: the group sign stays.
            if (!f->lhs) return false;
            std::vector<UExpr> inner;
            for (const E* h : interior(*f->lhs)) {
                if (h == tv->node) { inner.push_back(make_sin()); continue; }
                if (h == cv->node) continue;
                inner.push_back(h->clone());
            }
            out.push_back(E::neg(build_mul(std::move(inner))));
            continue;
        }
        if (tan_side) {
            std::vector<UExpr> inner;
            if (tv->negated) {
                for (const E* h : interior(*f->lhs)) {
                    if (h == tv->node) inner.push_back(make_sin());
                    else inner.push_back(h->clone());
                }
            } else {
                inner.push_back(make_sin());
            }
            UExpr g = build_mul(std::move(inner));
            out.push_back((tan_keep_neg || sign_moves)
                             ? E::neg(std::move(g))
                             : std::move(g));
            continue;
        }
        // cos side only: drop the cos factor, keep any group remainder.
        if (cv->negated) {
            std::vector<UExpr> rest;
            for (const E* h : interior(*f->lhs))
                if (h != cv->node) rest.push_back(h->clone());
            if (!rest.empty()) {
                UExpr g = build_mul(std::move(rest));
                out.push_back(cos_keep_neg ? E::neg(std::move(g))
                                          : std::move(g));
                continue;
            }
            // group has no remainder — the factor vanishes (its sign, if
            // any, already routed to the sin side above)
        }
        // a bare cos factor vanishes
    }
    n = build_mul(std::move(out));
    if (log)
        log->push_back(src + " -> " + n->print() + " [tan = sin/cos]");
    return true;
}

auto tan_double_angle(UExpr& n,
                      std::vector<std::string>* log) -> bool {
    using E = Expr;
    if (n->op != E::Op::Div || !n->lhs || !n->rhs) return false;
    std::vector<const E*> factors;
    collect_factors(*n->lhs, factors);
    bool has_two = false;
    const E* u = nullptr;
    for (const E* f : factors) {
        if (f->op == E::Op::Number) {
            if (f->num() == NumValue{std::int64_t{2}}) { has_two = true; continue; }
            return false;
        }
        if (const E* a = detail::expr::as_apply(*f, fl::name_of(fl::Kind::Tan))) {
            if (u) return false;
            u = a;
            continue;
        }
        return false;
    }
    if (!has_two || !u) return false;
    const E* v = nullptr;
    if (!one_plus_tan_sq(*n->rhs, &v)) return false;
    if (!structurally_equal(*u, *v)) return false;
    if (log)
        log->push_back("2*tan(" + u->print() + ")/(1+tan(" + u->print()
                       + ")^2) -> sin(2*" + u->print()
                       + ") [tan double angle]");
    std::vector<UExpr> a;
    a.push_back(E::mul(E::number(NumValue{std::int64_t{2}}), u->clone()));
    n = E::apply(fl::name_of(fl::Kind::Sin), std::move(a));
    return true;
}

auto tan_sec_div(UExpr& n,
                std::vector<std::string>* log) -> bool {
    using E = Expr;
    if (n->op != E::Op::Div || !n->lhs || !n->rhs) return false;
    const E* u = nullptr;
    if (!one_plus_tan_sq(*n->rhs, &u)) return false;
    if (log) {
        const std::string a = n->lhs->print();
        const std::string dst = "cos(" + u->print() + ")^2";
        log->push_back(n->print() + " -> " + (a == "1" ? dst : a + "*" + dst)
                       + " [Pythagorean: 1+tan^2 = 1/cos^2]");
    }
    std::vector<UExpr> ca;
    ca.push_back(u->clone());
    UExpr c2 = E::pow(E::apply(fl::name_of(fl::Kind::Cos), std::move(ca)),
                      E::number(NumValue{std::int64_t{2}}));
    if (n->lhs->op == E::Op::Number && n->lhs->num() == NumValue{std::int64_t{1}})
        n = std::move(c2);
    else
        n = E::mul(std::move(n->lhs), std::move(c2));
    return true;
}

auto pythagorean_diff(UExpr& n,
                      std::vector<std::string>* log) -> bool {
    using E = Expr;
    if (n->op != E::Op::Add) return false;
    std::vector<const E*> terms;
    std::function<void(const E&)> flat = [&](const E& t) {
        if (t.op == E::Op::Add && t.lhs && t.rhs) {
            flat(*t.lhs);
            flat(*t.rhs);
        } else {
            terms.push_back(&t);
        }
    };
    flat(*n);
    if (terms.size() != 2) return false;
    // Parse each term as (integer coeff)·{number, sin(u)², cos(u)²}.
    struct P { std::int64_t k; int which; const E* u; };  // which: 0 const, 1 sin², 2 cos²
    auto parse = [](const E& t, P& out) -> bool {
        std::int64_t k = 1;
        const E* p = &t;
        if (p->op == E::Op::Neg && p->lhs) { k = -1; p = p->lhs.get(); }
        if (p->op == E::Op::Mul) {
            if (p->lhs->op == E::Op::Number && p->rhs->op != E::Op::Number) {
                auto ci = p->lhs->num().as_int();
                if (!ci) return false;
                k *= *ci;
                p = p->rhs.get();
            } else if (p->rhs->op == E::Op::Number && p->lhs->op != E::Op::Number) {
                auto ci = p->rhs->num().as_int();
                if (!ci) return false;
                k *= *ci;
                p = p->lhs.get();
            } else {
                return false;
            }
        }
        if (p->op == E::Op::Number) {
            auto ci = p->num().as_int();
            if (!ci) return false;
            out = P{k * *ci, 0, nullptr};
            return true;
        }
        if (p->op == E::Op::Pow && p->rhs && p->rhs->op == E::Op::Number
            && p->rhs->num() == NumValue{std::int64_t{2}}
            && p->lhs && p->lhs->op == E::Op::Apply && p->lhs->args().size() == 1) {
            if (fl::kind_of(p->lhs->sym_id()) == fl::Kind::Sin) { out = P{k, 1, p->lhs->args()[0].get()}; return true; }
            if (fl::kind_of(p->lhs->sym_id()) == fl::Kind::Cos) { out = P{k, 2, p->lhs->args()[0].get()}; return true; }
        }
        return false;
    };
    P pa, pb;
    if (!parse(*terms[0], pa) || !parse(*terms[1], pb)) return false;
    std::int64_t ks = 0, kc = 0, k0 = 0;
    const E* u = nullptr;
    for (auto& t : {pa, pb}) {
        if (t.which == 0)       k0 += t.k;
        else if (t.which == 1) ks += t.k;
        else                   kc += t.k;
        if (t.which != 0) {
            if (!u) u = t.u;
            else if (!structurally_equal(*u, *t.u)) return false;
        }
    }
    if (!u) return false;
    auto sin_sq = [&] {
        std::vector<UExpr> a;
        a.push_back(u->clone());
        return E::pow(E::apply(fl::name_of(fl::Kind::Sin), std::move(a)), E::number(NumValue{std::int64_t{2}}));
    };
    auto cos_sq = [&] {
        std::vector<UExpr> a;
        a.push_back(u->clone());
        return E::pow(E::apply(fl::name_of(fl::Kind::Cos), std::move(a)), E::number(NumValue{std::int64_t{2}}));
    };
    auto cos_2u = [&] {
        std::vector<UExpr> a;
        a.push_back(E::mul(E::number(NumValue{std::int64_t{2}}), u->clone()));
        return E::apply(fl::name_of(fl::Kind::Cos), std::move(a));
    };
    UExpr res;
    if (ks == -1 && kc == 0 && k0 == 1)        res = cos_sq();
    else if (ks == 0 && kc == -1 && k0 == 1)   res = sin_sq();
    else if ((ks == -1 && kc == 1 && k0 == 0)
             || (ks == 0 && kc == 2 && k0 == -1)
             || (ks == -2 && kc == 0 && k0 == 1)) res = cos_2u();
    else if (ks == 1 && kc == -1 && k0 == 0)   res = E::neg(cos_2u());
    else return false;
    if (log)
        log->push_back(n->print() + " -> " + res->print() + " [Pythagorean difference]");
    n = std::move(res);
    return true;
}

auto sum_to_product(UExpr& n,
                   std::vector<std::string>* log) -> bool {
    using E = Expr;
    if (n->op != E::Op::Add || !n->lhs || !n->rhs) return false;
    if (n->lhs->op != E::Op::Apply || n->rhs->op != E::Op::Apply
        || !name_eq(n->lhs->name(), n->rhs->name())
        || (fl::kind_of(n->lhs->sym_id()) != fl::Kind::Sin && fl::kind_of(n->lhs->sym_id()) != fl::Kind::Cos))
        return false;
    if (n->lhs->args().size() != 1 || n->rhs->args().size() != 1) return false;
    // Each side: f(x ± y) — one part shared (same sign), one cross
    // (opposite signs).  Number parts are rejected.
    struct Part { const E* base; bool neg; };
    auto parts = [](const E& t, Part& p1, Part& p2) -> bool {
        const E& g = *t.args()[0];
        if (g.op != E::Op::Add || !g.lhs || !g.rhs) return false;
        auto prt = [](const E& x) -> Part {
            if (x.op == E::Op::Number) return Part{nullptr, false};
            if (x.op == E::Op::Neg && x.lhs) return Part{x.lhs.get(), true};
            return Part{&x, false};
        };
        p1 = prt(*g.lhs);
        p2 = prt(*g.rhs);
        return p1.base != nullptr && p2.base != nullptr;
    };
    Part a1, b1, a2, b2;
    if (!parts(*n->lhs, a1, b1) || !parts(*n->rhs, a2, b2)) return false;
    const Part* common = nullptr;
    const Part* cross  = nullptr;
    if (a1.neg == a2.neg && structurally_equal(*a1.base, *a2.base)
        && b1.neg != b2.neg && structurally_equal(*b1.base, *b2.base)) {
        common = &a1;
        cross  = &b1;
    } else if (b1.neg == b2.neg && structurally_equal(*b1.base, *b2.base)
               && a1.neg != a2.neg && structurally_equal(*a1.base, *a2.base)) {
        common = &b1;
        cross  = &a1;
    } else {
        return false;
    }
    const std::string fn{n->lhs->name()};
    if (log)
        log->push_back(n->print() + " -> 2*" + fn + "(" + common->base->print()
                       + ")*cos(" + cross->base->print()
                       + ") [sum-to-product]");
    std::vector<UExpr> f;
    f.push_back(common->base->clone());
    std::vector<UExpr> c;
    c.push_back(cross->base->clone());
    std::vector<UExpr> out;
    out.push_back(E::number(NumValue{std::int64_t{2}}));
    out.push_back(E::apply(fn, std::move(f)));
    out.push_back(E::apply(fl::name_of(fl::Kind::Cos), std::move(c)));
    n = build_mul(std::move(out));
    return true;
}
}  // namespace algebra::detail::trig
