// ── Definitions for <algebra/formal/formal.hpp> ───────────────────────────────
// Standalone bounded rewrites (TODO_FUNCOES_CAS §1). Pure bottom-up passes in
// the style of trig_reduce / trig_expand: no domain machinery, no claim of
// completeness — a controlled, formal transformation.
#include <algebra/formal/formal.hpp>

#include <algebra/canonicalize/canonicalize_detail.hpp>
#include <algebra/matching/matching.hpp>
#include <algebra/manipulation/expand.hpp>
#include <algebra/simplify/simplify_low.hpp>

#include <functional>
#include <memory>
#include <vector>
#include <algebra/funclib/funclib.hpp>

namespace algebra {
namespace fl = algebra::funclib;


namespace {

using E = Expr;

auto apply1(std::string_view name, UExpr a) -> UExpr {
    std::vector<UExpr> v;
    v.push_back(std::move(a));
    return E::apply(name, std::move(v));
}

// f is Apply(name, [arg])? Captures the single argument in `arg` when given.
auto is_apply(const Expr& f, std::string_view name, const Expr** arg = nullptr)
    -> bool {
    if (f.op != E::Op::Apply || f.args().size() != 1) return false;
    if (f.name() != name) return false;
    if (arg) *arg = f.args()[0].get();
    return true;
}

}  // namespace

// ── PowerExpand ─────────────────────────────────────────────────────────────
auto PowerExpand(UExpr e) -> UExpr {
    std::function<void(UExpr&)> rec = [&](UExpr& n) {
        if (n->lhs) rec(n->lhs);
        if (n->rhs) rec(n->rhs);
        for (auto& a : n->args()) rec(a);
        if (!n) return;
        if (n->op == E::Op::Pow && n->lhs && n->rhs) {
            // (a^b)^c -> a^(b·c)
            if (n->lhs->op == E::Op::Pow && n->lhs->lhs && n->lhs->rhs) {
                auto base = std::move(n->lhs->lhs);
                n = E::pow(std::move(base), E::mul(std::move(n->lhs->rhs), std::move(n->rhs)));
                return;
            }
            // (a·b)^c -> a^c · b^c  (c a inteiro)
            if (n->rhs->op == E::Op::Number && n->lhs->op == E::Op::Mul &&
                n->lhs->lhs && n->lhs->rhs) {
                const NumValue cv = n->rhs->num();   // value, read before any move
                auto a = std::move(n->lhs->lhs);
                auto b = std::move(n->lhs->rhs);
                auto c = std::move(n->rhs);
                n = E::mul(E::pow(std::move(a), E::number(cv)), E::pow(std::move(b), std::move(c)));
                return;
            }
        }
        // log(a^b) -> b · log(a)
        if (is_apply(*n, fl::name_of(fl::Kind::Log))) {
            auto& x = *n->args()[0];
            if (x.op == E::Op::Pow && x.lhs && x.rhs) {
                auto b = std::move(n->args()[0]->rhs);
                auto base = std::move(n->args()[0]->lhs);
                n = E::mul(std::move(b), apply1(fl::name_of(fl::Kind::Log), std::move(base)));
                return;
            }
        }
    };
    rec(e);
    return e;
}

// ── TrigToExp / ExpToTrig ────────────────────────────────────────────────────
namespace {

auto expi_of(const Expr* u) -> UExpr {
    return apply1(fl::name_of(fl::Kind::Exp), E::mul(E::variable("i"), u->clone()));
}

// Recognise exp(±i·u): returns u and the sign (+1 for +i·u, -1 for -i·u).
auto exp_ieu(const Expr& f, const Expr** u, int* sign) -> bool {
    const Expr* a = nullptr;
    if (!is_apply(f, fl::name_of(fl::Kind::Exp), &a)) return false;
    const Expr* m = a;
    if (m->op == E::Op::Neg && m->lhs) { *sign = -1; m = m->lhs.get(); }
    else *sign = +1;
    if (m->op != E::Op::Mul || !m->lhs || !m->rhs) return false;
    const Expr* ii = (m->lhs->op == E::Op::Variable && m->lhs->name() == "i")
                        ? m->lhs.get()
                        : (m->rhs->op == E::Op::Variable && m->rhs->name() == "i" ? m->rhs.get()
                                                                               : nullptr);
    if (!ii) return false;
    *u = (ii == m->lhs.get()) ? m->rhs.get() : m->lhs.get();
    return true;
}

auto is_2i(const Expr& d) -> bool {
    if (d.op != E::Op::Mul || !d.lhs || !d.rhs) return false;
    auto is_i = [](const Expr* x) { return x && x->op == E::Op::Variable && x->name() == "i"; };
    auto is_2 = [](const Expr* x) {
        return x && x->op == E::Op::Number && x->num() == NumValue{std::int64_t{2}};
    };
    return (is_2(d.lhs.get()) && is_i(d.rhs.get())) || (is_2(d.rhs.get()) && is_i(d.lhs.get()));
}

}  // namespace

auto TrigToExp(UExpr e) -> UExpr {
    auto expi = [](const Expr* u) -> UExpr { return expi_of(u); };
    auto expminusi = [](const Expr* u) -> UExpr {
        return apply1(fl::name_of(fl::Kind::Exp), E::neg(E::mul(E::variable("i"), u->clone())));
    };
    std::function<void(UExpr&)> rec = [&](UExpr& n) {
        if (n->lhs) rec(n->lhs);
        if (n->rhs) rec(n->rhs);
        for (auto& a : n->args()) rec(a);
        if (!n) return;
        const Expr* u = nullptr;
        if (is_apply(*n, fl::name_of(fl::Kind::Sin), &u)) {
            n = E::div(E::sub(expi(u), expminusi(u)),
                       E::mul(E::number(NumValue{std::int64_t{2}}), E::variable("i")));
            return;
        }
        if (is_apply(*n, fl::name_of(fl::Kind::Cos), &u)) {
            n = E::div(E::add(expi(u), expminusi(u)), E::number(NumValue{std::int64_t{2}}));
            return;
        }
        if (is_apply(*n, fl::name_of(fl::Kind::Sinh), &u)) {
            n = E::div(E::sub(apply1(fl::name_of(fl::Kind::Exp), u->clone()), apply1(fl::name_of(fl::Kind::Exp), E::neg(u->clone()))),
                       E::number(NumValue{std::int64_t{2}}));
            return;
        }
        if (is_apply(*n, fl::name_of(fl::Kind::Cosh), &u)) {
            n = E::div(E::add(apply1(fl::name_of(fl::Kind::Exp), u->clone()), apply1(fl::name_of(fl::Kind::Exp), E::neg(u->clone()))),
                       E::number(NumValue{std::int64_t{2}}));
            return;
        }
    };
    rec(e);
    return e;
}

auto ExpToTrig(UExpr e) -> UExpr {
    std::function<void(UExpr&)> rec = [&](UExpr& n) {
        if (n->lhs) rec(n->lhs);
        if (n->rhs) rec(n->rhs);
        for (auto& a : n->args()) rec(a);
        if (!n || n->op != E::Op::Div || !n->lhs || !n->rhs) return;
        const Expr* num = n->lhs.get();
        if (num->op != E::Op::Add && num->op != E::Op::Sub) return;
        const Expr* u1 = nullptr;
        const Expr* u2 = nullptr;
        int s1 = 0, s2 = 0;
        if (!exp_ieu(*num->lhs, &u1, &s1) || !exp_ieu(*num->rhs, &u2, &s2)) return;
        if (s1 != +1 || s2 != -1) return;                 // need exp(iu) and exp(-iu)
        if (!structurally_equal(*u1, *u2)) return;
        auto mk = [&](std::string_view name) -> UExpr {
            std::vector<UExpr> v;
            v.push_back(u1->clone());
            return E::apply(name, std::move(v));
        };
        if (num->op == E::Op::Add) {
            if (n->rhs->op == E::Op::Number && n->rhs->num() == NumValue{std::int64_t{2}})
                n = mk(fl::name_of(fl::Kind::Cos));
        } else {
            if (is_2i(*n->rhs)) n = mk(fl::name_of(fl::Kind::Sin));
        }
    };
    rec(e);
    return e;
}

// ── ExpandAll ───────────────────────────────────────────────────────────────
auto ExpandAll(UExpr e) -> UExpr {
    // expand() to a bounded fixpoint: each pass re-expands the whole tree, so a
    // sub-expression that only becomes expandable after an earlier distribution
    // is still caught. Stop when the canonical form stops changing.
    constexpr int kSteps = 64;
    auto form_key = [](const Expr& x) { return detail::canonicalize::sort_key(x); };
    for (int i = 0; i < kSteps; ++i) {
        auto before = form_key(*e);
        auto next = expand(std::move(e));
        auto after = form_key(*next);
        e = std::move(next);
        if (after == before) break;
    }
    return simplify_low(std::move(e));
}

}  // namespace algebra
